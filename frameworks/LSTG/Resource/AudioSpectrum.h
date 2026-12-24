#pragma once
#include "../../Math/XFFT.h"
#include <array>
#include <cstdint>
#include <new>
#include <vector>

namespace lstg::detail
{
	// Keep the last complete spectrum at a stable address for ResAudio::getFFT().
	class AudioSpectrum
	{
		static constexpr size_t sampleCount = 512;
		std::array<float, sampleCount> samples;
		std::array<float, sampleCount> window;
		std::vector<char> workset;
		std::vector<float> output;
		std::array<float, sampleCount / 2> magnitudes{};

		bool prepare()
		{
			if (!workset.empty())
				return true;
			const auto bytes = xmath::fft::getNeededWorksetSize(sampleCount);
			if (bytes == size_t(-1) || !xmath::fft::tryGetWindow(sampleCount, window.data(), window.size()))
				return false;
			try
			{
				output.resize(sampleCount * 2);
				workset.resize(bytes);
			}
			catch (const std::bad_alloc&)
			{
				return false;
			}
			return true;
		}

	public:
		size_t size() const { return magnitudes.size(); }
		float* data() { return magnitudes.data(); }
		size_t bufferBytes() const { return workset.size() + output.size() * sizeof(float); }

		bool update(const uint8_t* buffer, size_t bytes, int frameBytes, int channels)
		{
			if (!buffer || channels <= 0 || frameBytes <= 0 || frameBytes % channels != 0 ||
				bytes / frameBytes < sampleCount)
				return false;
			const int sampleBytes = frameBytes / channels;
			if ((sampleBytes != 1 && sampleBytes != 2) || !prepare())
				return false;

			// As before, use only the first channel of each interleaved PCM frame.
			const int scale = 1 << (sampleBytes * 8 - 1);
			for (size_t i = 0; i < sampleCount; ++i)
			{
				const auto* frame = buffer + i * frameBytes;
				int value = frame[0];
				if (sampleBytes == 2)
					value |= frame[1] << 8;
				if (value >= scale)
					value -= scale * 2;
				samples[i] = float(value) / scale * window[i];
			}
			return xmath::fft::tryFFT(sampleCount, workset.data(), workset.size(), samples.data(),
				samples.size(), output.data(), output.size(), magnitudes.data(), magnitudes.size());
		}
	};
}
