/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef WIZARDRY_SID_SOUND_H
#define WIZARDRY_SID_SOUND_H

#include "common/mutex.h"
#include "common/scummsys.h"

namespace SID {
class SID;
}

namespace Wizardry {

/** The three sound effects of the Commodore 64 versions */
class SidSound {
public:
	~SidSound();

	/** False if ScummVM was built without the SID emulator */
	bool init();
	/** An effect not in the table is silent, as in the original */
	void play(int effect);

private:
	enum {
		kVoices = 2
	};

	SID::SID *_sid = nullptr;
	Common::Mutex _mutex;
	int _pending = -1;                 ///< the effect to begin at the next tick
	byte _ticksLeft[kVoices] = {};

	void writeVoice(int voice, uint16 frequency, byte control);
	void onTimer();
};

} // End of namespace Wizardry

#endif
