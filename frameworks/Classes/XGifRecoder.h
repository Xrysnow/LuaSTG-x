#pragma once
#include "cocos.h"

namespace lstg
{
	class GifRecoder : public cc::Ref
	{
		struct Frame
		{
			cc::IntrusivePtr<cc::RenderTexture> target;
			int32_t interval;
		};
		cc::Rect area;
		bool trans = true;
		std::vector<Frame> captures;
		int32_t defaultItv = 1000;
		int32_t quantizer = 0;
		int32_t dither = 0;

		GifRecoder();
		~GifRecoder() override;
	public:
		// Integer pixels from the top-left of the output image. ZERO selects the full frame.
		// Delays are in milliseconds. A nonpositive default selects 1000 ms.
		static cc::IntrusivePtr<GifRecoder> create(
			const cc::Rect& rect = cc::Rect::ZERO,
			bool transparent = true, int32_t defaultInterval = -1,
			int32_t quantizerType = 0, int32_t ditherType = 0
		);
		bool capture(int32_t interval = -1);
		// Call after the recorded draws have been submitted for synchronous readback.
		bool save(const std::string& path);
		void clear();
	};
}
