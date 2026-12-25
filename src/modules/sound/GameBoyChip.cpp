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

#include "GameBoyChip.h"
#include "common/Exception.h"

// STD
#include <algorithm>
#include <cmath>

namespace love
{
namespace sound
{

love::Type GameBoyChip::type("GameBoyChip", &Object::type);

static const int FRAME_CLOCKS = 456 * 154;
static const int SAMPLE_CLOCKS = 4194304 / GameBoyChip::SAMPLE_RATE;

// Length, sweep and envelope are clocked by a 512 Hz sequencer.
static const int SEQUENCER_CLOCKS = 4194304 / 512;

static const int FREQUENCIES = 2048;
static const int MAX_VOLUME = 15;

// Three channels at their loudest fit.
static const double MAX_SAMPLE = 32760.0;
static const double MIX_GAIN = MAX_SAMPLE / (MAX_VOLUME * 3);

// What the console's capacitor keeps of its charge in one clock.
static const double CHARGE_KEPT = 0.999958;

static const int NOISE_DIVISORS[8] = {8, 16, 32, 48, 64, 80, 96, 112};
static const uint8 DUTY_PATTERNS[4][8] =
{
	{0, 0, 0, 0, 0, 0, 0, 1},
	{1, 0, 0, 0, 0, 0, 0, 1},
	{1, 0, 0, 0, 0, 1, 1, 1},
	{0, 1, 1, 1, 1, 1, 1, 0},
};

GameBoyChip::GameBoyChip()
	: chargeKept(std::pow(CHARGE_KEPT, SAMPLE_CLOCKS))
{
	voices[CHANNEL_WAVE].fullLength = 256;
}

void GameBoyChip::write(Channel channel, int index, uint8 value)
{
	Voice &v = voices[channel];

	switch (index)
	{
	case 0:
		if (channel == CHANNEL_SQUARE1)
		{
			v.sweepPeriod = (value >> 4) & 7;
			v.sweepFalling = (value & 8) != 0;
			v.sweepShift = value & 7;
		}
		else if (channel == CHANNEL_WAVE)
		{
			v.dac = (value & 0x80) != 0;
			v.enabled = v.enabled && v.dac;
		}
		break;
	case 1:
		if (channel == CHANNEL_WAVE)
			v.length = 256 - value;
		else
			v.length = 64 - (value & 0x3F);
		v.duty = value >> 6;
		break;
	case 2:
		if (channel == CHANNEL_WAVE)
			v.level = (value >> 5) & 3;
		else
		{
			v.envelopeInitial = value >> 4;
			v.envelopeRising = (value & 8) != 0;
			v.envelopePeriod = value & 7;
			v.dac = value >= 8;
			v.enabled = v.enabled && v.dac;
		}
		break;
	case 3:
		if (channel == CHANNEL_NOISE)
		{
			v.noiseShift = value >> 4;
			v.narrow = (value & 8) != 0;
			v.divisor = NOISE_DIVISORS[value & 7];
		}
		else
			v.frequency = (v.frequency & 0x700) | value;
		break;
	case 4:
		if (channel != CHANNEL_NOISE)
			v.frequency = (v.frequency & 0xFF) | ((value & 7) << 8);
		v.lengthEnabled = (value & 0x40) != 0;
		if (value & 0x80)
			trigger(channel);
		break;
	default:
		throw love::Exception("A channel's registers are 0 to 4, not %d.", index);
	}
}

void GameBoyChip::writeWave(int offset, uint8 value)
{
	if (offset < 0 || offset > 15)
		throw love::Exception("Wave memory has the bytes 0 to 15, not %d.", offset);

	wave[offset * 2] = value >> 4;
	wave[offset * 2 + 1] = value & 15;
}

void GameBoyChip::setPan(uint8 value)
{
	for (int i = 0; i < CHANNEL_MAX_ENUM; i++)
		shares[i] = ((value >> i) & 1) + ((value >> (i + 4)) & 1);
}

// The clocks from one step of the duty, the wave or the noise to the next.
int GameBoyChip::period(int channel) const
{
	const Voice &v = voices[channel];
	if (channel == CHANNEL_NOISE)
		return v.divisor << v.noiseShift;
	return (FREQUENCIES - v.frequency) * (channel == CHANNEL_WAVE ? 2 : 4);
}

int GameBoyChip::output(int channel) const
{
	const Voice &v = voices[channel];
	if (channel == CHANNEL_WAVE)
		return v.level == 0 ? 0 : wave[v.position] >> (v.level - 1);
	if (channel == CHANNEL_NOISE)
		return (v.lfsr & 1) * v.volume;
	return DUTY_PATTERNS[v.duty][v.position] * v.volume;
}

// The frequency the sweep goes to next. One past the top silences the channel.
int GameBoyChip::sweptFrequency()
{
	Voice &v = voices[CHANNEL_SQUARE1];
	int by = v.sweepShadow >> v.sweepShift;
	int to = v.sweepShadow + (v.sweepFalling ? -by : by);
	if (to >= FREQUENCIES)
		v.enabled = false;
	return to;
}

void GameBoyChip::trigger(int channel)
{
	Voice &v = voices[channel];
	v.enabled = v.dac;
	if (v.length == 0)
		v.length = v.fullLength;
	v.timer = period(channel);
	v.volume = v.envelopeInitial;
	v.envelopeTimer = v.envelopePeriod;

	if (channel == CHANNEL_WAVE)
		v.position = 0;
	else if (channel == CHANNEL_NOISE)
		v.lfsr = 0;
	else if (channel == CHANNEL_SQUARE1)
	{
		v.sweepShadow = v.frequency;
		v.sweepTimer = v.sweepPeriod > 0 ? v.sweepPeriod : 8;
		v.sweepOn = v.sweepPeriod > 0 || v.sweepShift > 0;
		if (v.sweepShift > 0)
			sweptFrequency();
	}
}

void GameBoyChip::tickLength(Voice &v)
{
	if (!v.lengthEnabled || v.length == 0)
		return;
	if (--v.length == 0)
		v.enabled = false;
}

void GameBoyChip::tickSweep()
{
	Voice &v = voices[CHANNEL_SQUARE1];
	if (--v.sweepTimer > 0)
		return;
	v.sweepTimer = v.sweepPeriod > 0 ? v.sweepPeriod : 8;
	if (!v.sweepOn || v.sweepPeriod == 0 || !v.enabled)
		return;
	int to = sweptFrequency();
	if (v.enabled && v.sweepShift > 0)
	{
		v.frequency = v.sweepShadow = to;
		sweptFrequency();
	}
}

void GameBoyChip::tickEnvelope(Voice &v)
{
	if (v.envelopePeriod == 0 || --v.envelopeTimer > 0)
		return;
	v.envelopeTimer = v.envelopePeriod;
	v.volume = std::max(0, std::min(MAX_VOLUME, v.volume + (v.envelopeRising ? 1 : -1)));
}

void GameBoyChip::tickSequencer()
{
	sequencerStep = (sequencerStep + 1) % 8;

	if (sequencerStep % 2 == 0)
	{
		for (Voice &v : voices)
			tickLength(v);
	}

	if (sequencerStep == 2 || sequencerStep == 6)
		tickSweep();

	if (sequencerStep == 7)
	{
		tickEnvelope(voices[CHANNEL_SQUARE1]);
		tickEnvelope(voices[CHANNEL_SQUARE2]);
		tickEnvelope(voices[CHANNEL_NOISE]);
	}
}

// Runs one channel and returns what it put out: outputs times clocks.
int GameBoyChip::run(int channel, int clocks)
{
	Voice &v = voices[channel];
	if (!v.enabled)
		return 0;

	int sum = 0;
	while (clocks > 0)
	{
		int step = std::min(v.timer, clocks);
		sum += output(channel) * step;
		v.timer -= step;
		clocks -= step;

		if (v.timer > 0)
			continue;

		v.timer = period(channel);
		if (channel == CHANNEL_NOISE)
		{
			// The two lowest bits, alike or not, are fed back at the top, and
			// in the narrow form at bit 6 too.
			uint32 alike = ~(v.lfsr ^ (v.lfsr >> 1)) & 1;
			v.lfsr = ((v.lfsr >> 1) & 0x3FFF) | (alike << 14);
			if (v.narrow)
				v.lfsr = (v.lfsr & ~0x40u) | (alike << 6);
		}
		else
			v.position = (v.position + 1) % (channel == CHANNEL_WAVE ? 32 : 8);
	}
	return sum;
}

SoundData *GameBoyChip::advance()
{
	int count = (sampleClocks + FRAME_CLOCKS) / SAMPLE_CLOCKS;
	SoundData *data = new SoundData(count, SAMPLE_RATE, 16, 1);
	int16 *samples = (int16 *) data->getData();

	quiet = true;

	for (int remaining = FRAME_CLOCKS; remaining > 0;)
	{
		int step = std::min(std::min(SAMPLE_CLOCKS - sampleClocks, SEQUENCER_CLOCKS - sequencerClocks), remaining);

		for (int i = 0; i < CHANNEL_MAX_ENUM; i++)
			sampleSum += run(i, step) * shares[i];

		sampleClocks += step;
		sequencerClocks += step;
		remaining -= step;

		if (sequencerClocks >= SEQUENCER_CLOCKS)
		{
			sequencerClocks = 0;
			tickSequencer();
		}

		if (sampleClocks >= SAMPLE_CLOCKS)
		{
			// The shares are halves.
			double level = sampleSum / (2.0 * SAMPLE_CLOCKS);
			double heard = level - charge;
			charge = level - heard * chargeKept;
			double sample = std::floor(heard * MIX_GAIN + 0.5);
			*samples = (int16) std::max(-MAX_SAMPLE, std::min(MAX_SAMPLE, sample));
			if (*samples != 0)
				quiet = false;
			samples++;
			sampleClocks = 0;
			sampleSum = 0;
		}
	}

	return data;
}

} // sound
} // love
