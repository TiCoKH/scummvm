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

#ifndef WIZARDRY_GAME_BLOCK_SPELLS_H
#define WIZARDRY_GAME_BLOCK_SPELLS_H

#include "common/str.h"
#include "wizardry/resources/messages.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

/**
 * Wizardry V's spells: the table of the scenario's first record (globals
 * 1852 to 1937), and the numbers the game gives them, 1 to 31 the mage's,
 * 32 to 63 the priest's
 */
class BlockSpells {
public:
	enum {
		kCount = 64,
		kFirstPriest = 32,
		kNameLength = 12
	};

	enum Spell {
		kNone,
		kKatino, kHalito, kDumapic, kMogref, kPonti, kMelito, kDesto, kMorlis,
		kBolatu, kCalific, kMahalito, kCortu, kKantios, kTzalik, kLahalito,
		kLitofeit, kRokdo, kSocordi, kMadalto, kPalios, kVaskyre, kBacortu,
		kMamogref, kZilwan, kLokara, kLadalto, kMalor, kMahaman, kTiltowait,
		kAbriel, kMawxiwtz,
		kDios, kBadios, kMilwa, kKalki, kPorfic, kKatu, kCalfo, kMontino,
		kKandi, kLatumapic, kDialko, kBamatu, kLomilwa, kHakanido, kDial,
		kBadial, kLatumofis, kMaporfic, kBariko, kDialma, kBadi, kDi, kBamordi,
		kMogato, kLoktofeit, kMadi, kLabadi, kKakamen, kMabariko, kKadorto,
		kIhalon, kBakadi
	};

	enum Target {
		kTargetNone,
		kTargetPerson,
		kTargetGroup
	};

	bool load(const ScenarioFile &scenario);

	int level(int spell) const;
	Target target(int spell) const;
	static bool isMage(int spell) { return spell > kNone && spell < kFirstPriest; }

	/** The name, without the mark that starts a spell level in the list */
	static Common::String name(const MessageFile &messages, int spell);

	/** CUTIL 25 */
	static uint hash(const Common::String &typed);

	/**
	 * CUTIL 19: the spell of that name, or else the only one whose name
	 * is longer and begins with it
	 * @returns kNone for none
	 */
	int find(const MessageFile &messages, const Common::String &typed) const;

private:
	uint16 _hashes[kCount] = {};
	byte _levels[kCount] = {};
	byte _targets[kCount] = {};
};

} // End of namespace Wizardry

#endif
