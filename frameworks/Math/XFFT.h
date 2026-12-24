#pragma once
#include <array>
#include <cmath>
#include <memory>

namespace xmath
{
	namespace fft
	{
		enum class WindowType
		{
			Triangular,
			Bartlett,
			Parzen,
			GeneralCosine,
			GeneralHamming,
			GeneralGaussian,
			Hann,
			Hamming,
			Blackman,
			Nuttall,
			BlackmanHarris,
			Flattop,
			Gaussian,
			WindowTypeNum
		};

		void getTriangularWindow(size_t N, float* window);
		void getBartlettWindow(size_t N, float* window);
		void getParzenWindow(size_t N, float* window);

		/** Coefficients use the centered cosine phase [-pi, pi] (typically all positive). */
		void getGeneralCosineWindow(size_t N, float* window, size_t Nparam, float* param);
		void getGeneralHammingWindow(size_t N, float* window, float alpha);
		void getGeneralGaussianWindow(size_t N, float* window, float p, float sigma);

		void getHannWindow(size_t N, float* window);
		void getHammingWindow(size_t N, float* window);

		void getBlackmanWindow(size_t N, float* window);
		void getNuttallWindow(size_t N, float* window);
		void getBlackmanHarrisWindow(size_t N, float* window);
		void getFlattopWindow(size_t N, float* window);

		void getGaussianWindow(size_t N, float* window, float sigma);

		void getWindow(size_t N, float* window, WindowType type = WindowType::Hann,
			size_t Nparam = 0, float* param = nullptr);
		/** Writes N floats. Invalid types, parameters or capacity leave the output unchanged.
		 * For a known type, N == 0 is a no-op and N == 1 writes unity without parameters. */
		bool tryGetWindow(size_t N, float* window, size_t windowCount, WindowType type = WindowType::Hann,
			size_t Nparam = 0, const float* param = nullptr);

		/** Real FFT requires even N >= 4. Returns size_t(-1) on invalid length or size overflow. */
		size_t getNeededWorksetSize(size_t N);
		/** Owns a fixed-address workset with internal pointers. Reuse one plan per stream.
		 * Preparing the same length is a no-op. Failure leaves any previous plan usable. */
		class RealFFTPlan
		{
		public:
			RealFFTPlan() = default;
			RealFFTPlan(const RealFFTPlan&) = delete;
			RealFFTPlan& operator=(const RealFFTPlan&) = delete;

			[[nodiscard]] bool prepare(size_t N);
			size_t worksetBytes() const { return bytes; }
			// Same buffer requirements and output layout as tryFFT, using the prepared length.
			[[nodiscard]] bool execute(const float* in, size_t inputCount, float* outComplex,
				size_t complexCount, float* outNorm = nullptr, size_t normCount = 0) const;

		private:
			std::unique_ptr<unsigned char[]> workset;
			size_t length = 0;
			size_t bytes = 0;
		};

		/** Non-overlapping buffers. Workset size in bytes, all other counts in floats.
		 * Reinitializes caller-owned storage on each call.
		 * Requires N inputs, 2*N complex output slots and optionally N/2 magnitudes.
		 * Returns false before writing outputs on invalid arguments or workset failure. */
		bool tryFFT(size_t N, void* workset, size_t worksetBytes, const float* in, size_t inputCount,
			float* outComplex, size_t complexCount, float* outNorm = nullptr, size_t normCount = 0);
		// Legacy callers supply the full capacities above and a workset from getNeededWorksetSize.
		/** in[N], outComplex[N*2] */
		void fft(size_t N, void* workset, float* in, float* outComplex);
		/** in[N], outComplex[N*2], outNorm[N/2]; outNorm[k] = abs(X[k])/N for k < N/2.
		 * Nyquist is excluded from outNorm and stored in outComplex[1]. */
		void fft(size_t N, void* workset, float* in, float* outComplex, float* outNorm);
	}
}
