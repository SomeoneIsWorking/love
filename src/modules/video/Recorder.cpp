/**
 * Copyright (c) 2006-2026 LOVE Development Team
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

// Compiled as C++20, which Lucent's headers need.

#include "Recorder.h"

// LOVE
#include "common/Exception.h"

// Lucent
#include "libraries/lucent/clip_recorder.h"

// STL
#include <cstring>
#include <filesystem>

namespace love
{
namespace video
{

love::Type Recorder::type("Recorder", &Object::type);

struct Recorder::State
{
	State(const Settings &settings, const lucent::clip::RecorderOptions &options)
		: settings(settings)
		, recorder(options)
	{
	}

	Settings settings;
	lucent::clip::Recorder recorder;
	lucent::clip::Clip held;
};

Recorder::Recorder(const Settings &settings)
{
	if (!(settings.seconds > 0.0 && settings.seconds <= 600.0))
		throw love::Exception("A recording lasts more than 0 and at most 600 seconds.");
	if (settings.rate < 1 || settings.rate > 120)
		throw love::Exception("A recording has 1 to 120 pictures a second.");
	if (settings.quality < 1 || settings.quality > 100)
		throw love::Exception("The quality of a recording is 1 to 100.");
	if (settings.maxBytes < 1)
		throw love::Exception("A recording needs room.");
	if (settings.sampleRate < 0 || settings.sampleRate > 192000 || settings.channels < 1 || settings.channels > 2)
		throw love::Exception("Invalid sound format for a recording.");

	lucent::clip::RecorderOptions options;
	options.seconds = settings.seconds;
	options.rate = settings.rate;
	options.quality = settings.quality;
	options.max_bytes = (size_t) settings.maxBytes;
	options.audio_rate = settings.sampleRate;
	options.audio_channels = settings.channels;
	state = std::make_unique<State>(settings, options);
}

Recorder::~Recorder()
{
}

bool Recorder::isDue(double time) const
{
	return state->recorder.due(time);
}

bool Recorder::addImage(love::image::ImageData *image, double time)
{
	if (image->getFormat() != PIXELFORMAT_RGBA8_UNORM)
		throw love::Exception("A recording takes rgba8 pictures.");

	lucent::jpeg::Pixels pixels;
	pixels.bytes = { (const uint8 *) image->getData(), image->getSize() };
	pixels.width = image->getWidth();
	pixels.height = image->getHeight();
	return state->recorder.add_picture(pixels, time);
}

void Recorder::addSound(love::sound::SoundData *sound)
{
	const Settings &settings = state->settings;
	if (sound->getBitDepth() != 16 || sound->getSampleRate() != settings.sampleRate || sound->getChannelCount() != settings.channels)
		throw love::Exception("The sound's format is not the recording's: 16 bits, %d Hz, %d channels.", settings.sampleRate, settings.channels);

	state->recorder.add_audio({ (const int16 *) sound->getData(), sound->getSize() / sizeof(int16) });
}

void Recorder::clear()
{
	state->recorder.clear();
	state->held = {};
}

bool Recorder::hold()
{
	state->held = state->recorder.clip();
	return !state->held.frames.empty();
}

double Recorder::getDuration() const
{
	return state->held.seconds;
}

love::filesystem::FileData *Recorder::getImage(double time) const
{
	const lucent::clip::Frame *frame = state->held.frame_at(time);
	if (frame == nullptr)
		return nullptr;

	auto data = new love::filesystem::FileData(frame->jpeg.size(), "frame.jpg");
	memcpy(data->getData(), frame->jpeg.data(), frame->jpeg.size());
	return data;
}

love::sound::SoundData *Recorder::getSound() const
{
	const lucent::clip::Clip &clip = state->held;
	if (clip.audio.empty())
		return nullptr;

	return new love::sound::SoundData(clip.audio.data(), (int) (clip.audio.size() / clip.audio_channels), clip.audio_rate, 16, clip.audio_channels);
}

void Recorder::save(const std::string &path) const
{
	std::string error;
	// LOVE's strings are UTF-8 on every system.
	std::filesystem::path file(std::u8string(path.begin(), path.end()));
	if (!lucent::clip::write_avi(state->held, state->settings.rate, file, error))
		throw love::Exception("Could not save the recording: %s", error.c_str());
}

} // video
} // love
