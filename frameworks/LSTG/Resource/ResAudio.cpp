#include "ResAudio.h"
#include "LogSystem.h"
#include "AppFrame.h"
#include "ResourceMgr.h"
#include "Util/Utility.h"
#include "XAudioIO.h"
#include "audio/AudioStreamAdapter.h"
#include "cocos/audio/AudioDecoder.h"
#include "cocos/audio/AudioEngine.h"
#include <algorithm>

using namespace std;
using namespace lstg;

void ResAudio::play()
{
	if (!source)
		return;
	if (!isPlaying())
	{
		source->play();
	}
	else
	{
		source->setTime(0);
	}
}

void ResAudio::play(float vol, float pan)
{
	if (!source)
		return;
	source->setVolume(vol);
	source->setPosition({ pan,0,0 });
	play();
}

void ResAudio::resume()
{
	if (source)
		play();
}

void ResAudio::pause()
{
	if (source)
		source->pause();
}

void ResAudio::stop()
{
	if(source)
		source->stop();
}

bool ResAudio::isPlaying()
{
	return source ? source->isPlaying() : false;
}

bool ResAudio::isStopped()
{
	return source ? source->isFinished() : true;
}

size_t ResAudio::getFFTSize() const
{
	return spectrum.size();
}

float* ResAudio::getFFT()
{
	const auto bytes = fillBufferCopy();
	if (bytes)
		spectrum.update(bufferCopy.data(), bytes, source->getBytesPerFrame(), source->getChannelCount());
	return spectrum.data();
}

std::unordered_map<std::string, std::string> ResAudio::getInfo() const
{
	auto ret = Resource::getInfo();
	if (source)
	{
		if (source->isLooping())
		{
			ret["loop_start"] = to_string(source->getLoopingStart());
			ret["loop_end"] = to_string(source->getLoopingEnd());
		}
		ret["sample_rate"] = to_string(int((double)source->getTotalFrames() / source->getTotalTime()));
		ret["channel"] = to_string(source->getChannelCount());
		ret["frames"] = to_string(source->getTotalFrames());
		ret["time"] = to_string(source->getTotalTime());
	}
	else
		ret["no_source"] = "";
	return ret;
}

size_t ResAudio::getMemorySize()
{
	size_t total = sizeof(ResAudio) + resName.size() + resPath.size() + path.size();
	total += spectrum.bufferBytes();
	if (source && source->getReferenceCount() == 1)
		total += sizeof(cc::AudioSource) + sizeof(cc::AudioDecoder) + cc::AudioDecoder::DEFAULT_BUFFER_SIZE;
	return total;
}

size_t ResAudio::fillBufferCopy()
{
	if (!isPlaying() || !source)
		return 0;
	size_t offset = 0;
	const auto off = source->getBufferOffset();
	const auto curr = source->tell();
	if (curr > off)
		offset = (curr - off) * source->getBytesPerFrame();
	// offset should be limited
	offset = std::min(offset, decoderBufferSize - bufferCopySize);
	return source->copyBuffer((char*)bufferCopy.data(), bufferCopy.size(), offset);
}

bool ResAudio::init(FileBytes bytes)
{
	auto input = ResourceMgr::openFileSnapshot(bytes);
	if (!input)
		return false;
	stream = std::move(input.value);
	if (!cc::AudioEngine::isValid())
		return true;
	auto s = cc::AudioStreamAdapter::create(stream);
	if (!s)
		return false;
	auto d = cc::AudioDecoder::createFromReopenableStream(s.value.get(), decoderBufferSize,
		cc::AudioDecoder::getDecoderTypeFromPath(path), makeAudioFileReopener(std::move(bytes)));
	if (!d)
	{
		XINFO("failed to create Decoder");
		return false;
	}
	source = cc::AudioSource::createFromDecoder(d);
	if (!source)
	{
		XINFO("failed to create Source");
		return false;
	}
	return true;
}

ResAudio::ResAudio(const std::string& name, ResourceType type, const std::string& _path):
	Resource(type, name)
{
	path = _path;
	resPath = _path;
}

ResAudio::~ResAudio()
{
	// stop immediately to avoid glitch
	if (source)
		source->stop();
}

ResSound::ResSound(const std::string& name, const std::string& path)
	:ResAudio(name, ResourceType::SoundEffect, path)
{
}

ResSound::~ResSound()
{
}

cc::IntrusivePtr<ResSound> ResSound::create(const std::string& name, const std::string& path)
{
	auto bytes = LRES.getFileData(path);
	if (!bytes)
		return nullptr;
	cc::IntrusivePtr ret{new (nothrow) ResSound(name, path)};
	if (ret && ret->init(std::move(bytes)))
	{
		return Resource::finishConstruction(std::move(ret));
	}
	return nullptr;
}

bool ResMusic::initWithSnapshot(FileBytes bytes, double loopA, double loopB)
{
	if (!init(std::move(bytes)))
		return false;
	if (source)
	{
		source->setLooping(true);
		source->setLoopingPoint(loopA, loopB);		
	}
	return true;
}

ResMusic::ResMusic(const std::string& name, const std::string& path)
	:ResAudio(name, ResourceType::Music, path)
{
}

ResMusic::~ResMusic()
{
}

cc::IntrusivePtr<ResMusic> ResMusic::create(const std::string& name, const std::string& path, double loopStart, double loopEnd)
{
	auto bytes = LRES.getFileData(path);
	if (!bytes)
		return nullptr;
	cc::IntrusivePtr ret{new (nothrow) ResMusic(name, path)};
	if (ret && ret->initWithSnapshot(std::move(bytes), loopStart, loopEnd))
	{
		return Resource::finishConstruction(std::move(ret));
	}
	return nullptr;
}
