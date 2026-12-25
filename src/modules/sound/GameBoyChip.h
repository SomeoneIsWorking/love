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

#ifndef LOVE_SOUND_GAME_BOY_CHIP_H
#define LOVE_SOUND_GAME_BOY_CHIP_H

// LOVE
#include "common/Object.h"
#include "common/int.h"
#include "SoundData.h"

namespace love
{
namespace sound
{

/**
 * The sound chip of the first Game Boy: register writes in, samples out, one
 * console frame at a time. Each sample is the mean of the channels over its
 * clocks, with the console's own high-pass after it. The two sides are mixed
 * to one, as the console's speaker does.
 **/
class GameBoyChip : public love::Object
{
public:

	static love::Type type;

	static const int SAMPLE_RATE = 32768;

	enum Channel
	{
		CHANNEL_SQUARE1,
		CHANNEL_SQUARE2,
		CHANNEL_WAVE,
		CHANNEL_NOISE,
		CHANNEL_MAX_ENUM
	};

	GameBoyChip();
	virtual ~GameBoyChip() {}

	// Writes NRx0 to NRx4 of a channel, as index 0 to 4.
	void write(Channel channel, int index, uint8 value);

	// Writes one of the sixteen bytes of the wave channel's own memory.
	void writeWave(int offset, uint8 value);

	// Writes NR51, which channels go to which side.
	void setPan(uint8 value);

	// Runs for one frame of the console. The caller owns what is returned.
	SoundData *advance();

	// Whether the last frame was silent throughout.
	bool isQuiet() const { return quiet; }

private:

	struct Voice
	{
		bool enabled = false;
		bool dac = false;
		int timer = 8;
		int frequency = 0;
		int position = 0;
		int volume = 0;
		int length = 0;
		int fullLength = 64;
		bool lengthEnabled = false;
		int envelopeInitial = 0;
		bool envelopeRising = false;
		int envelopePeriod = 0;
		int envelopeTimer = 0;
		int sweepPeriod = 0;
		bool sweepFalling = false;
		int sweepShift = 0;
		int sweepTimer = 0;
		int sweepShadow = 0;
		bool sweepOn = false;
		int duty = 0;
		int level = 0;
		uint32 lfsr = 0;
		int divisor = 8;
		int noiseShift = 0;
		bool narrow = false;
	};

	int period(int channel) const;
	int output(int channel) const;
	int run(int channel, int clocks);
	int sweptFrequency();
	void trigger(int channel);
	void tickLength(Voice &voice);
	void tickSweep();
	void tickEnvelope(Voice &voice);
	void tickSequencer();

	Voice voices[CHANNEL_MAX_ENUM];
	uint8 wave[32] = {};

	// Halves: 0 is neither side, 2 is both.
	int shares[CHANNEL_MAX_ENUM] = {2, 2, 2, 2};

	int sequencerClocks = 0;
	int sequencerStep = 0;
	int sampleClocks = 0;
	int sampleSum = 0;
	double charge = 0.0;
	double chargeKept;
	bool quiet = true;

}; // GameBoyChip

} // sound
} // love

#endif // LOVE_SOUND_GAME_BOY_CHIP_H
