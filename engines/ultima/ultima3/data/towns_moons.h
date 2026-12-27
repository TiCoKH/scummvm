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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_MOONS_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_MOONS_H

#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {

namespace Shared {
class TownsTextFile;
}

namespace Ultima3 {
namespace Data {

/** The two moons of Sosaria and the moon gate */
class TownsMoons {
public:
	static const int kPictureSize = 16;

	/** Set the phases, at the start of a new game both are 0 */
	void set(int phase1, int phase2);
	/** Pass a turn in Sosaria (WLD_moveMoons) */
	void passTurn();

	int phase1() const { return _phase1; }
	int phase2() const { return _phase2; }
	bool isDawnVisible() const { return _phase1 == 0 && _phase2 == 0; }

	TownsPosition getGate() const { return TownsWorld::getGate(_phase1); }
	/** Size of the gate, 0 to 3. It grows and shrinks while it is in a place. */
	int getGateSize() const;

	/** Rows of the picture of a phase, with the left pixel in the highest bit */
	static const uint16 *getPicture(int phase);

	/** Read or write the end of WORLD.UT3 */
	void synchronize(Shared::TownsTextFile &file);

private:
	// Turns for each phase
	static const int kTurns1 = 12;
	static const int kTurns2 = 4;

	int _phase1 = 0;
	int _phase2 = 0;
	int _turnsLeft1 = 0;
	int _turnsLeft2 = 0;

	static void advance(int &phase, int &turnsLeft, int turns);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
