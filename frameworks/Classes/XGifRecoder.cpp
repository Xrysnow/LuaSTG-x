#include "XGifRecoder.h"
#include "../LSTG/Renderer.h"
#include "../external/BurstLinker/src/src/BurstLinker.h"
#include <cmath>
#include <sstream>

using namespace lstg;

namespace
{
	// GIF stores each delay in hundredths of a second.
	constexpr int32_t maxInterval = UINT16_MAX * 10;

	bool validPixel(float value)
	{
		return value >= 0 && value <= UINT16_MAX && std::trunc(value) == value;
	}
}

GifRecoder::GifRecoder() = default;

GifRecoder::~GifRecoder()
{
}

cc::IntrusivePtr<GifRecoder> GifRecoder::create(const cc::Rect& rect, bool transparent, int32_t defaultInterval,
	int32_t quantizerType, int32_t ditherType)
{
	if (!validPixel(rect.origin.x) || !validPixel(rect.origin.y) ||
		!validPixel(rect.size.width) || !validPixel(rect.size.height) ||
		((rect.size.width == 0 || rect.size.height == 0) && !rect.equals(cc::Rect::ZERO)) ||
		defaultInterval > maxInterval ||
		quantizerType < 0 || quantizerType > static_cast<int32_t>(blk::QuantizerType::NeuQuant) ||
		ditherType < 0 || ditherType > static_cast<int32_t>(blk::DitherType::FloydSteinberg))
		return nullptr;

	cc::IntrusivePtr ret{new (std::nothrow) GifRecoder()};
	if (ret)
	{
		ret->area = rect;
		ret->trans = transparent;
		if (defaultInterval > 0)
			ret->defaultItv = defaultInterval;
		ret->quantizer = quantizerType;
		ret->dither = ditherType;
		return ret;
	}
	return nullptr;
}

bool GifRecoder::capture(int32_t interval)
{
	auto* source = LRR.getFrameBuffer();
	if (!source || interval > maxInterval)
		return false;

	const auto* texture = source->getSprite()->getTexture();
	const int width = texture->getPixelsWide();
	const int height = texture->getPixelsHigh();
	// Image::initWithRawData computes the RGBA8 byte count in a signed int.
	if (width <= 0 || height <= 0 || width > INT32_MAX / 4 / height ||
		area.getMaxX() > width || area.getMaxY() > height)
		return false;
	if (area.size.width == 0)
	{
		if (width > UINT16_MAX || height > UINT16_MAX)
			return false;
		if (!captures.empty())
		{
			const auto* first = captures.front().target->getSprite()->getTexture();
			if (width != first->getPixelsWide() || height != first->getPixelsHigh())
				return false;
		}
	}
	auto fb = LRR.copyFrameBuffer(trans);
	if (!fb)
		return false;
	captures.push_back({std::move(fb), interval > 0 ? interval : defaultItv});
	return true;
}

bool GifRecoder::save(const std::string& path)
{
	if (captures.empty() || path.empty() || path.find('\0') != std::string::npos)
		return false;

	const auto* first = captures.front().target->getSprite()->getTexture();
	const int x = static_cast<int>(area.origin.x);
	const int y = static_cast<int>(area.origin.y);
	const int width = area.size.width > 0 ? static_cast<int>(area.size.width) : first->getPixelsWide();
	const int height = area.size.height > 0 ? static_cast<int>(area.size.height) : first->getPixelsHigh();
	std::stringstream out;
	blk::BurstLinker burstLinker;
	if (!burstLinker.init(out, static_cast<uint16_t>(width), static_cast<uint16_t>(height), 0, 0))
		return false;

	std::vector<uint32_t> pixels(size_t(width) * height);
	for (const auto& frame : captures)
	{
		cc::IntrusivePtr<cc::Image> img;
		// copyFrameBuffer draws the source upside down for subsequent texture sampling.
		frame.target->newImage([&](cc::IntrusivePtr<cc::Image> im) { img = std::move(im); }, true);
		if (!img || img->getPixelFormat() != cc::backend::PixelFormat::RGBA8 ||
			img->getWidth() < x + width || img->getHeight() < y + height ||
			img->getDataLen() != int64_t(img->getWidth()) * img->getHeight() * 4)
			return false;
		if (trans && img->hasPremultipliedAlpha())
			img->reversePremultipliedAlpha();

		// BurstLinker consumes one 0xAABBGGRR value per pixel, including for cropped rows.
		for (int row = 0; row < height; ++row)
		{
			const auto* src = img->getData() + (size_t(row + y) * img->getWidth() + x) * 4;
			auto* dst = pixels.data() + size_t(row) * width;
			for (int col = 0; col < width; ++col, src += 4)
				dst[col] = src[0] | (uint32_t(src[1]) << 8) | (uint32_t(src[2]) << 16) | (uint32_t(src[3]) << 24);
		}
		if (!burstLinker.connect(pixels, frame.interval, static_cast<blk::QuantizerType>(quantizer),
			static_cast<blk::DitherType>(dither), trans ? 1 : 0, 0, 0) || !out)
			return false;
	}
	burstLinker.release();
	return out && cc::FileUtils::getInstance()->writeStringToFile(std::move(out).str(), path);
}

void GifRecoder::clear()
{
	captures.clear();
}
