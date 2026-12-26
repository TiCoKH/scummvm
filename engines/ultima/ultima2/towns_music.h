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

#ifndef ULTIMA_ULTIMA2_TOWNS_MUSIC_H
#define ULTIMA_ULTIMA2_TOWNS_MUSIC_H

namespace Ultima {
namespace Ultima2 {

/** Tunes of the game */
enum TownsTune {
	kTuneEras = 0,
	kTuneDungeon = 2,
	kTuneSpace = 4,
	kTuneCastle = 6,
	kTunePlanets = 7,
	kTuneTowne = 8,
	kTuneVillage = 9
};

/** Audio tracks of the CD */
enum TownsCdTrack {
	kCdTrackTitle = 5,
	kCdTrackRoster = 7,
	kCdTrackEnding = 8
};

} // namespace Ultima2
} // namespace Ultima

#endif
