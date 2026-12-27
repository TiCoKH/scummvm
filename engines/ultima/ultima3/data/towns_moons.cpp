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

#include "ultima/ultima3/data/towns_moons.h"

#include "common/util.h"
#include "ultima/shared/fmt/towns_text_file.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const uint16 PICTURES[TOWNS_MOON_PHASES][TownsMoons::kPictureSize] = {
	{
		0x0000, 0x03c0, 0x0c30, 0x1008, 0x2004, 0x2004, 0x4002, 0x4002,
		0x4002, 0x4002, 0x2004, 0x2004, 0x1008, 0x0c30, 0x03c0, 0x0000
	},
	{
		0x0000, 0x0300, 0x0e00, 0x1c00, 0x3c00, 0x3c00, 0x7c00, 0x7800,
		0x7800, 0x7c00, 0x3c00, 0x3c00, 0x1c00, 0x0e00, 0x0300, 0x0000
	},
	{
		0x0000, 0x0300, 0x0f00, 0x1f00, 0x3f00, 0x3f00, 0x7f00, 0x7f00,
		0x7f00, 0x7f00, 0x3f00, 0x3f00, 0x1f00, 0x0f00, 0x0300, 0x0000
	},
	{
		0x0000, 0x0300, 0x0f80, 0x1fc0, 0x3fc0, 0x3fc0, 0x7fe0, 0x7fe0,
		0x7fe0, 0x7fe0, 0x3fc0, 0x3fc0, 0x1fc0, 0x0f80, 0x0300, 0x0000
	},
	{
		0x0000, 0x03c0, 0x0ff0, 0x1ff8, 0x3ffc, 0x3ffc, 0x7ffe, 0x7ffe,
		0x7ffe, 0x7ffe, 0x3ffc, 0x3ffc, 0x1ff8, 0x0ff0, 0x03c0, 0x0000
	},
	{
		0x0000, 0x00c0, 0x01f0, 0x03f8, 0x03fc, 0x03fc, 0x07fe, 0x07fe,
		0x07fe, 0x07fe, 0x03fc, 0x03fc, 0x03f8, 0x01f0, 0x00c0, 0x0000
	},
	{
		0x0000, 0x00c0, 0x00f0, 0x00f8, 0x00fc, 0x00fc, 0x00fe, 0x00fe,
		0x00fe, 0x00fe, 0x00fc, 0x00fc, 0x00f8, 0x00f0, 0x00c0, 0x0000
	},
	{
		0x0000, 0x00c0, 0x0070, 0x0038, 0x003c, 0x003c, 0x003e, 0x001e,
		0x001e, 0x003e, 0x003c, 0x003c, 0x0038, 0x0070, 0x00c0, 0x0000
	}
};

void TownsMoons::set(int phase1, int phase2) {
	assert(phase1 >= 0 && phase1 < TOWNS_MOON_PHASES && phase2 >= 0 && phase2 < TOWNS_MOON_PHASES);
	_phase1 = phase1;
	_phase2 = phase2;
	_turnsLeft1 = 0;
	_turnsLeft2 = 0;
}

void TownsMoons::passTurn() {
	advance(_phase1, _turnsLeft1, kTurns1);
	advance(_phase2, _turnsLeft2, kTurns2);
}

int TownsMoons::getGateSize() const {
	const int step = _turnsLeft1 / 2;
	return step > 3 ? 5 - step : step;
}

const uint16 *TownsMoons::getPicture(int phase) {
	assert(phase >= 0 && phase < TOWNS_MOON_PHASES);
	return PICTURES[phase];
}

void TownsMoons::synchronize(Shared::TownsTextFile &file) {
	// The place of the gate always belongs to the phase
	int gateX = getGate()._x;
	int gateY = getGate()._y;
	int gateTime = 0;		// Not used

	file.syncNumber("Moon1", _phase1);
	file.syncNumber("Moon2", _phase2);
	file.syncNumber("Moon1time", _turnsLeft1);
	file.syncNumber("Moon2time", _turnsLeft2);
	file.syncNumber("Gate_X", gateX);
	file.syncNumber("Gate_Y", gateY);
	file.syncNumber("Gatetime", gateTime);

	_phase1 = CLIP<int>(_phase1, 0, TOWNS_MOON_PHASES - 1);
	_phase2 = CLIP<int>(_phase2, 0, TOWNS_MOON_PHASES - 1);
	_turnsLeft1 = CLIP<int>(_turnsLeft1, 0, kTurns1 - 1);
	_turnsLeft2 = CLIP<int>(_turnsLeft2, 0, kTurns2 - 1);
}

void TownsMoons::advance(int &phase, int &turnsLeft, int turns) {
	if (--turnsLeft < 0) {
		turnsLeft = turns - 1;
		phase = (phase + 1) % TOWNS_MOON_PHASES;
	}
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
