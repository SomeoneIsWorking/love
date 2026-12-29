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

#ifndef LOVE_VIDEO_RECORDER_H
#define LOVE_VIDEO_RECORDER_H

// LOVE
#include "common/Object.h"
#include "filesystem/FileData.h"
#include "image/ImageData.h"
#include "sound/SoundData.h"

// STL
#include <memory>
#include <string>

namespace love
{
namespace video
{

/**
 * Keeps the last seconds of a running game in memory, cheaply enough to stay on:
 * small pictures as JPEG, made on a thread of its own, and the sound under them.
 * What is held can be played back and saved as an ordinary AVI file.
 **/
class Recorder : public love::Object
{
public:

	static love::Type type;

	struct Settings
	{
		double seconds = 15.0;
		int rate = 15; // pictures a second
		int quality = 60; // 1 to 100
		int maxBytes = 4 * 1024 * 1024;
		int sampleRate = 0; // 0 records no sound
		int channels = 2;
	};

	Recorder(const Settings &settings);
	virtual ~Recorder();

	// Whether a picture is due at a time in seconds of a clock that only goes on.
	bool isDue(double time) const;

	// An rgba8 picture; false when the one before is still being made.
	bool addImage(love::image::ImageData *image, double time);

	// 16 bit samples of the rate and channels in the settings, as they are played.
	void addSound(love::sound::SoundData *sound);

	void clear();

	// Holds what is kept now, for the functions below. False when there is nothing.
	bool hold();

	double getDuration() const;

	// The picture shown at a time from the start, as a JPEG file; null without one.
	love::filesystem::FileData *getImage(double time) const;

	// Null without sound.
	love::sound::SoundData *getSound() const;

	// Writes an AVI file at a path of the system.
	void save(const std::string &path) const;

private:

	struct State;
	std::unique_ptr<State> state;

}; // Recorder

} // video
} // love

#endif // LOVE_VIDEO_RECORDER_H
