#include "XFFT.h"
#include "meow_fft.h"
#include "XConstant.h"
#include <climits>
#include <cstdint>
#include <new>
#include <utility>

#define CHECK_N if (!window || N == 0 || N > SIZE_MAX / sizeof(float)) return; else if (N == 1) { window[0] = 1.f; return; }

constexpr float HammingParam = 25.0 / 46;
static float BlackmanParam[] = { 0.42, 0.50, 0.08 };
static float NuttallParam[] = { 0.3635819, 0.4891775, 0.1365995, 0.0106411 };
static float BlackmanHarrisParam[] = { 0.35875, 0.48829, 0.14128, 0.01168 };
static float FlattopParam[] = { 0.21557895, 0.41663158, 0.277263158, 0.083578947, 0.006947368 };

void xmath::fft::getTriangularWindow(size_t N, float* window)
{
	CHECK_N;
	size_t i = 0;
	for (; i <= (N - 1) / 2; ++i)
		window[i] = float(2 * i + 1) / N;
	for (; i < N; ++i)
		window[i] = 2 - float(2 * i + 1) / N;
}

void xmath::fft::getBartlettWindow(size_t N, float* window)
{
	CHECK_N;
	size_t i = 0;
	const auto N1 = N - 1;
	for (; i <= (N - 1) / 2; ++i)
		window[i] = float(2 * i) / N1;
	for (; i < N; ++i)
		window[i] = 2 - float(2 * i) / N1;
}

void xmath::fft::getParzenWindow(size_t N, float* window)
{
	CHECK_N;
	const auto halfN = float(N) / 2;
	const auto p = float(N - 1) / N / 2;
	for (size_t i = 0; i < N; ++i)
	{
		const auto n = i - float(N - 1) / 2;
		const auto t = std::abs(n) / halfN;
		if (t <= p)
			window[i] = 1 - 6 * t*t*(1 - t);
		else
			window[i] = 2 * (1 - t)*(1 - t)*(1 - t);
	}
}

static bool fillCosine(size_t N, float* window, size_t Nparam, const float* param)
{
	if (!param || !Nparam || Nparam > SIZE_MAX / sizeof(float))
		return false;
	for (size_t j = 0; j < Nparam; ++j)
		if (!std::isfinite(param[j]))
			return false;
	const auto N1 = N - 1;
	for (size_t i = 0; i < N; ++i)
	{
		window[i] = param[0];
		for (size_t j = 1; j < Nparam; ++j)
			window[i] += param[j] * std::cos((float(xmath::pix2)*i / N1 - float(xmath::pi))*j);
	}
	return true;
}

static bool fillHamming(size_t N, float* window, float alpha)
{
	if (!std::isfinite(alpha))
		return false;
	const auto N1 = N - 1;
	for (size_t i = 0; i < N; ++i)
		window[i] = alpha - (1 - alpha)*std::cos(float(xmath::pix2)*i / N1);
	return true;
}

static bool fillGaussian(size_t N, float* window, float p, float sigma)
{
	if (!std::isfinite(p) || !std::isfinite(sigma) || p <= 0 || sigma <= 0)
		return false;
	const auto mid = float(N - 1) / 2;
	for (size_t i = 0; i < N; ++i)
		window[i] = std::exp(-0.5f * std::pow(std::abs((i - mid) / sigma), p * 2));
	return true;
}

void xmath::fft::getGeneralCosineWindow(size_t N, float* window, size_t Nparam, float* param)
{
	CHECK_N;
	fillCosine(N, window, Nparam, param);
}

void xmath::fft::getGeneralHammingWindow(size_t N, float* window, float alpha)
{
	CHECK_N;
	fillHamming(N, window, alpha);
}

void xmath::fft::getGeneralGaussianWindow(size_t N, float* window, float p, float sigma)
{
	CHECK_N;
	fillGaussian(N, window, p, sigma);
}

void xmath::fft::getHannWindow(size_t N, float* window)
{
	getGeneralHammingWindow(N, window, 0.5f);
}

void xmath::fft::getHammingWindow(size_t N, float* window)
{
	getGeneralHammingWindow(N, window, HammingParam);
}

void xmath::fft::getBlackmanWindow(size_t N, float* window)
{
	getGeneralCosineWindow(N, window, 3, BlackmanParam);
}

void xmath::fft::getNuttallWindow(size_t N, float* window)
{
	getGeneralCosineWindow(N, window, 4, NuttallParam);
}

void xmath::fft::getBlackmanHarrisWindow(size_t N, float* window)
{
	getGeneralCosineWindow(N, window, 4, BlackmanHarrisParam);
}

void xmath::fft::getFlattopWindow(size_t N, float* window)
{
	getGeneralCosineWindow(N, window, 5, FlattopParam);
}

void xmath::fft::getGaussianWindow(size_t N, float* window, float sigma)
{
	getGeneralGaussianWindow(N, window, 1.f, sigma);
}

void xmath::fft::getWindow(size_t N, float* window, WindowType type, size_t Nparam, float* param)
{
	tryGetWindow(N, window, N, type, Nparam, param);
}

bool xmath::fft::tryGetWindow(size_t N, float* window, size_t windowCount, WindowType type,
	size_t Nparam, const float* param)
{
	if (type < WindowType::Triangular || type >= WindowType::WindowTypeNum ||
		N > windowCount || N > SIZE_MAX / sizeof(float) || (N && !window))
		return false;
	if (N == 0)
		return true;
	if (N == 1)
	{
		window[0] = 1.f;
		return true;
	}
	switch (type) {
	case WindowType::GeneralCosine: return fillCosine(N, window, Nparam, param);
	case WindowType::GeneralHamming: return param && Nparam == 1 && fillHamming(N, window, param[0]);
	case WindowType::GeneralGaussian: return param && Nparam == 2 && fillGaussian(N, window, param[0], param[1]);
	case WindowType::Gaussian: return param && Nparam == 1 && fillGaussian(N, window, 1.f, param[0]);
	default: break;
	}
	if (Nparam != 0)
		return false;
	switch (type) {
	case WindowType::Triangular: getTriangularWindow(N, window); break;
	case WindowType::Bartlett: getBartlettWindow(N, window); break;
	case WindowType::Parzen: getParzenWindow(N, window); break;
	case WindowType::Hann: getHannWindow(N, window); break;
	case WindowType::Hamming: getHammingWindow(N, window); break;
	case WindowType::Blackman: getBlackmanWindow(N, window); break;
	case WindowType::Nuttall: getNuttallWindow(N, window); break;
	case WindowType::BlackmanHarris: getBlackmanHarrisWindow(N, window); break;
	case WindowType::Flattop: getFlattopWindow(N, window); break;
	default: return false;
	}
	return true;
}

size_t xmath::fft::getNeededWorksetSize(size_t N)
{
	if (N > INT_MAX || N > SIZE_MAX / (2 * sizeof(float)))
		return size_t(-1);
	return meow_fft_generate_workset_real(static_cast<int>(N), nullptr);
}

void xmath::fft::fft(size_t N, void* workset, float* in, float* outComplex)
{
	fft(N, workset, in, outComplex, nullptr);
}

void xmath::fft::fft(size_t N, void* workset, float* in, float* outComplex, float* outNorm)
{
	tryFFT(N, workset, SIZE_MAX, in, N, outComplex, SIZE_MAX, outNorm, outNorm ? N / 2 : 0);
}

static bool validFFTBuffers(size_t N, const float* in, size_t inputCount,
	const float* outComplex, size_t complexCount, const float* outNorm, size_t normCount)
{
	return in && outComplex && inputCount >= N && complexCount / 2 >= N &&
		(outNorm ? normCount >= N / 2 : normCount == 0);
}

static bool executeFFT(size_t N, const Meow_FFT_Workset_Real* plan,
	const float* in, float* outComplex, float* outNorm)
{
	auto* out = reinterpret_cast<Meow_FFT_Complex*>(outComplex);
	if (!meow_fft_try_real(plan, in, out))
		return false;
	if (outNorm)
	{
		outNorm[0] = std::abs(out[0].r) / N;
		for (size_t i = 1; i < N / 2; ++i)
		{
			const float r = out[i].r;
			const float j = out[i].j;
			outNorm[i] = sqrt(r * r + j * j) / N;
		}
	}
	return true;
}

bool xmath::fft::RealFFTPlan::prepare(size_t N)
{
	if (workset && length == N)
		return true;
	const auto required = getNeededWorksetSize(N);
	if (required == size_t(-1))
		return false;
	std::unique_ptr<unsigned char[]> storage(new (std::nothrow) unsigned char[required]);
	auto* plan = reinterpret_cast<Meow_FFT_Workset_Real*>(storage.get());
	if (!plan || meow_fft_generate_workset_real(static_cast<int>(N), plan) != required)
		return false;
	workset = std::move(storage);
	length = N;
	bytes = required;
	return true;
}

bool xmath::fft::RealFFTPlan::execute(const float* in, size_t inputCount,
	float* outComplex, size_t complexCount, float* outNorm, size_t normCount) const
{
	if (!workset || !validFFTBuffers(length, in, inputCount, outComplex, complexCount, outNorm, normCount))
		return false;
	return executeFFT(length, reinterpret_cast<const Meow_FFT_Workset_Real*>(workset.get()),
		in, outComplex, outNorm);
}

bool xmath::fft::tryFFT(size_t N, void* workset, size_t worksetBytes, const float* in, size_t inputCount,
	float* outComplex, size_t complexCount, float* outNorm, size_t normCount)
{
	if (!workset || reinterpret_cast<uintptr_t>(workset) % alignof(void*) != 0 ||
		!validFFTBuffers(N, in, inputCount, outComplex, complexCount, outNorm, normCount))
		return false;
	const auto bytes = getNeededWorksetSize(N);
	if (bytes == size_t(-1) || bytes > worksetBytes)
		return false;
	auto* plan = static_cast<Meow_FFT_Workset_Real*>(workset);
	if (meow_fft_generate_workset_real(static_cast<int>(N), plan) != bytes)
		return false;
	return executeFFT(N, plan, in, outComplex, outNorm);
}
