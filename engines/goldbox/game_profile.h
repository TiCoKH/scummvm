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

#ifndef GOLDBOX_GAME_PROFILE_H
#define GOLDBOX_GAME_PROFILE_H

#include "common/str.h"

namespace Goldbox {

namespace Combat {
class CombatRules;
class TilePropertyProvider;
}

namespace Data {
class ADnDCharacter;
namespace Effects {
class EffectHandlerBase;
}
namespace Items {
struct CharacterItem;
}
namespace Rules {
class RulesProvider;
}
} // namespace Data

namespace ECL {
class GameConfig;
}

namespace Spells {
class SpellRules;
}

/**
 * What the shared code needs to know about one game: its ECL memory layout
 * and dialect, rules, effects and files. Differences between the platforms of
 * a game belong to GfxBackend and DaxFormat instead.
 */
class GameProfile {
public:
	virtual ~GameProfile() {}

	/** ECL dialect and VM memory layout. */
	virtual ECL::GameConfig &gameConfig() = 0;

	/** A new, empty character of the game. The caller owns it. */
	virtual Data::ADnDCharacter *createCharacter() const = 0;

	/** Race, class and level tables. */
	virtual Data::Rules::RulesProvider &rules() const = 0;

	/** Battlefield tile properties. */
	virtual const Combat::TilePropertyProvider &tileProperties() const = 0;

	/** Combat rules; Pool's by default. */
	virtual const Combat::CombatRules &combatRules() const;

	/** Spell durations, ranges and handlers; Pool's by default. */
	virtual const Spells::SpellRules &spellRules() const;

	/** A new effect handler, ready to use. The caller owns it. */
	virtual Data::Effects::EffectHandlerBase *createEffectHandler() const = 0;

	/** File with the game's English text. */
	virtual const char *stringsFile() const = 0;

	/** How the game's create character menus run; Pool's by default. */
	struct CreationFlow {
		bool selectOption = false; ///< The pick lists offer Select before Exit
		bool askReroll = false;    ///< "Reroll stats?" instead of "Keep this character?"
		bool pickPortrait = true;  ///< A portrait is picked before the icon
		bool askSave = false;      ///< "Save <name>?" after the icon
		/** "Overwrite <name>?" when the roster already has the file. */
		bool askOverwrite = false;
		const int *raceOrder = nullptr; ///< The six races as listed, or by number
	};
	virtual CreationFlow creationFlow() const { return CreationFlow(); }

	/** Whether menus show the chosen option inverse (black on its color). */
	virtual bool inverseMenuHighlight() const { return false; }

	/**
	 * Whether the party menu is a list with a bar that Up and Down move,
	 * instead of lines picked by their letter.
	 */
	virtual bool partyMenuIsList() const { return false; }

	/** Whether Up and Down move the bar of a list, besides Home and End. */
	virtual bool arrowKeysMoveLists() const { return false; }

	/**
	 * Build an item's name when the game joins the fragments its own way;
	 * false for the shared rules.
	 */
	virtual bool itemName(const Data::Items::CharacterItem &item,
			Common::String &name) const {
		(void)item;
		(void)name;
		return false;
	}
};

} // namespace Goldbox

#endif // GOLDBOX_GAME_PROFILE_H
