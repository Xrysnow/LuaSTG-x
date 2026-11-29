#pragma once
#include <atomic>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace lstg
{
	class ThreadPool
	{
		using _lock = std::unique_lock<std::mutex>;
	public:
		ThreadPool(size_t threads)
			: ThreadPool()
		{
			resize(threads);
		}

		size_t size() const { return _numWorker; }
		bool empty() const { return _numWorker == 0; }
		size_t task_count() const { return _numTaskLeft; }
		bool task_empty() const { return _numTaskLeft == 0; }
		size_t queue_size() {
			_lock lk(_queueMutex);
			return _taskQueue.size();
		}
		bool queue_empty() { return queue_size() == 0; }

		size_t active_worker_count() {
			_lock lk(_queueMutex);
			return _numTaskLeft - _taskQueue.size();
		}

		void resize(size_t size)
		{
			_lock resizeLock(_resizeMutex);
			_lock lk(_queueMutex);
			if (size < _numWorker)
			{
				_waitCondition.wait(lk, [this] { return _numTaskLeft == 0; });
				// Workers with indices at or above the new limit will exit.
				_numWorker = size;
				lk.unlock();
				join_workers(size);
				return;
			}

			while (_workers.size() < size)
			{
				const auto index = _workers.size();
				_workers.emplace_back([this, index] { thread_func(index); });
				++_numWorker;
			}
		}

		void add_task(const std::function<void()> &task) {
			{
				_lock lk(_queueMutex);
				if (_numWorker > 0)
				{
					_taskQueue.emplace(task);
					++_numTaskLeft;
					_taskCondition.notify_one();
					return;
				}
			}
			task();
		}

		template<class F, class... Args>
		auto add_task_future(F&& f, Args&&... args)
			-> std::future<std::invoke_result_t<F, Args...>>
		{
			using return_type = std::invoke_result_t<F, Args...>;
			auto task = std::make_shared<std::packaged_task<return_type()>>(
				std::bind(std::forward<F>(f), std::forward<Args>(args)...)
			);
			std::future<return_type> fu = task->get_future();
			add_task([task]() { (*task)(); });
			return fu;
		}

		void wait() {
			_lock lk(_queueMutex);
			_waitCondition.wait(lk, [this] { return _numTaskLeft == 0; });
		}

		~ThreadPool()
		{
			{
				_lock lk(_queueMutex);
				_numWorker = 0;
			}
			join_workers(0);
		}

	private:
		ThreadPool() = default;

		void thread_func(size_t index)
		{
			while (true) {
				std::function<void()> task;
				{
					_lock lk(_queueMutex);
					_taskCondition.wait(lk, [this, index] {
						return index >= _numWorker || !_taskQueue.empty();
					});
					if (index >= _numWorker)
						return;
					task = std::move(_taskQueue.front());
					_taskQueue.pop();
				}

				if (task)
					task();
				{
					_lock lk(_queueMutex);
					if (--_numTaskLeft == 0)
						_waitCondition.notify_all();
				}
			}
		}

		void join_workers(size_t first)
		{
			_taskCondition.notify_all();
			for (size_t i = first; i < _workers.size(); ++i)
				_workers[i].join();
			_workers.resize(first);
		}

		std::vector<std::thread> _workers;
		std::queue<std::function<void()>> _taskQueue;

		std::mutex _resizeMutex;
		std::mutex _queueMutex;
		std::condition_variable _taskCondition;
		std::condition_variable _waitCondition;
		std::atomic_size_t _numWorker{ 0 };
		std::atomic_size_t _numTaskLeft{ 0 };
	};
}
