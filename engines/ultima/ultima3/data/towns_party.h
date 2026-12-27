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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_PARTY_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_PARTY_H

#include "ultima/shared/fmt/towns_text_file.h"
#include "ultima/ultima3/data/towns_character.h"
#include "ultima/ultima3/data/towns_people.h"
#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

constexpr int TOWNS_REGISTER_SIZE = 20;
constexpr int TOWNS_PARTY_SIZE = 4;

/**
 * The register of characters and the party of four of them, from ROSTER.UT3,
 * PLAYERS.UT3 and PARTY.UT3. The members have a copy of their own, which goes
 * back into the register when the party is dispersed.
 */
class TownsParty {
public:
	int _mode = 0;				// Letter for a cheat mode
	int _vehicle = TMONSTER_PARTY;	// TownsMonsterType of a horse or ship, or this
	int _moves = 0;
	int _x = TownsWorld::kStartX;	// In Sosaria
	int _y = TownsWorld::kStartY;
	int _canUseExoticArms = 0;
	int _canUseExoticArmour = 0;
	int _canUseExotics = 0;		// The better ones that the shops sell

	/** Whether there are all files that a game needs */
	static bool hasFiles();
	/** Read the files. What is missing or damaged is empty. */
	Shared::TownsLoadResult load();
	bool saveRegister();
	/** Save the members and the values of the party */
	bool saveParty();

	/** Whether there is a party */
	bool isFormed() const { return _isFormed; }
	TownsCharacter &member(int index) { return _members[index]; }
	const TownsCharacter &member(int index) const { return _members[index]; }
	/** The first one alive, or else the first one */
	const TownsCharacter &leader() const;

	/** Character of the register, with the values it has now */
	const TownsCharacter &character(int slot) const;
	/** Fill or empty a slot of somebody who isn't in the party */
	void setCharacter(int slot, const TownsCharacter &character);

	/** Form the party at the start of Sosaria, and save nothing yet */
	void form(const int *slots);
	void disperse();
	void swapMembers(int index1, int index2);

private:
	TownsCharacter _register[TOWNS_REGISTER_SIZE];
	TownsCharacter _members[TOWNS_PARTY_SIZE];
	int _slots[TOWNS_PARTY_SIZE] = {};	// Of the members in the register
	bool _isFormed = false;
	bool _isDamaged = false;	// The files have more than was loaded

	Shared::TownsLoadResult loadRegister();
	void loadMembers();
	bool isPartyValid() const;
	/** Read or write PARTY.UT3 after its title */
	void synchronize(Shared::TownsTextFile &file, int &size);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
