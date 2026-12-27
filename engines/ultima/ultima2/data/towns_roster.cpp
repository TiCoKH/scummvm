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

#include "ultima/ultima2/data/towns_roster.h"

#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

static const char *const ROSTER_FILE = "ROSTER1.UT2";
static const char *const ROSTER_TITLE = "Roster data:ULTIMA II for FM-TOWNS";

enum RosterFormat {
	kNumber,
	kLetter,		// The letter itself
	kIndex,			// Letter for a number, starting with A
	kMode,
	kLanguage
};

struct RosterField {
	const char *_name;
	RosterFormat _format;
};

// Lines of a character after its name
static const RosterField ROSTER_FIELDS[] = {
	{ "MODE", kMode },
	{ "LANGAGE", kLanguage },
	{ "SHAPE", kNumber },
	{ "SPID", kNumber },
	{ "TORCHES", kNumber },
	{ "STRENGTH", kNumber },
	{ "AGILITY", kNumber },
	{ "STAMINA", kNumber },
	{ "CHARISMA", kNumber },
	{ "WISDOM", kNumber },
	{ "INTELLIGENCE", kNumber },
	{ "RACE", kLetter },
	{ "PROFESSION", kLetter },
	{ "SEX", kLetter },
	{ "MAGIC", kNumber },
	{ "HP", kNumber },
	{ "MHP", kNumber },
	{ "EXPERIENCE", kNumber },
	{ "FOOD", kNumber },
	{ "GOLD", kNumber },
	{ "KEY", kNumber },
	{ "ERA", kNumber },
	{ "TOOLS", kNumber },
	{ "R_ARMOUR", kIndex },
	{ "R_WEAPON", kIndex },
	{ "SKIN", kNumber },
	{ "CLOTH", kNumber },
	{ "LEATHER", kNumber },
	{ "CHAIN", kNumber },
	{ "PLATE", kNumber },
	{ "REFLECT", kNumber },
	{ "POWER", kNumber },
	{ "HAND", kNumber },
	{ "DAGGER", kNumber },
	{ "MACE", kNumber },
	{ "AXE", kNumber },
	{ "BOW", kNumber },
	{ "SWORD", kNumber },
	{ "GREAT_SWORD", kNumber },
	{ "LIGHT_SWORD", kNumber },
	{ "PHASER", kNumber },
	{ "QUICK_SWORD", kNumber },
	{ "RING", kNumber },
	{ "WAND", kNumber },
	{ "STAFF", kNumber },
	{ "BOOTS", kNumber },
	{ "CLOAK", kNumber },
	{ "HELM", kNumber },
	{ "GEM", kNumber },
	{ "ANKH", kNumber },
	{ "RED_GEM", kNumber },
	{ "SKULL_KEY", kNumber },
	{ "GREEN_GEM", kNumber },
	{ "BRASS_BUTTON", kNumber },
	{ "BLUE_TASSLE", kNumber },
	{ "STRANGE_COIN", kNumber },
	{ "GREEN_IDOL", kNumber },
	{ "TRI_LITHIUM", kNumber },
	{ "NONE", kNumber },
	{ "LIGHT", kNumber },
	{ "DOWN", kNumber },
	{ "UP", kNumber },
	{ "PASSWALL", kNumber },
	{ "SURFACE", kNumber },
	{ "PRAYER", kNumber },
	{ "MISSILE", kNumber },
	{ "BLINK", kNumber },
	{ "KILL", kNumber },
	{ "SCORE", kNumber },
	{ "MAP", kNumber },
	{ "MAP_X", kNumber },
	{ "MAP_Y", kNumber },
	{ "DUNG_X", kNumber },
	{ "DUNG_Y", kNumber },
	{ "PLAYER_X", kNumber },
	{ "PLAYER_Y", kNumber },
	{ "TORCH", kNumber },
	{ "SPELL", kNumber },
	{ "VEHICLE", kNumber },
	{ "SEED", kNumber },
	{ "FUEL", kNumber },
	{ "FOUND", kNumber },
	{ "WORLD", kNumber },
	{ "ARM", kNumber },
	{ "FOOT", kNumber },
	{ "SLEEP", kNumber },
	{ "GATE_X", kNumber },
	{ "GATE_Y", kNumber },
	{ "GATE_TIME", kNumber }
};

// In the order of TownsCheatMode. The first one stands for no mode.
static const char MODE_LETTERS[] = "\0ZDUF";

static void syncField(Shared::TownsTextFile &file, const RosterField &field, int &value) {
	int letter;

	switch (field._format) {
	case kLetter:
		file.syncLetter(field._name, value);
		break;
	case kIndex:
		file.syncIndex(field._name, value);
		break;
	case kMode:
		// The original writes the number, and so loses the mode
		letter = MODE_LETTERS[value];
		file.syncLetter(field._name, letter);
		value = TCHEAT_NONE;
		for (int i = TCHEAT_ZOMBIE; i <= TCHEAT_RICHMAN; ++i) {
			if (letter == MODE_LETTERS[i])
				value = i;
		}
		break;
	case kLanguage:
		letter = value ? 'J' : 'E';
		file.syncLetter(field._name, letter);
		value = letter != 'E';
		break;
	default:
		file.syncNumber(field._name, value);
		break;
	}
}

bool TownsCharacter::isValid() const {
	return TownsItems::getRace(_race) && TownsItems::getClass(_class) &&
		TownsItems::getSex(_sex) &&
		_readyArmour >= 0 && _readyArmour < TOWNS_ARMOUR_COUNT &&
		_readyWeapon >= 0 && _readyWeapon < TOWNS_WEAPON_COUNT &&
		_readySpell >= 0 && _readySpell < TOWNS_SPELL_COUNT &&
		_world >= 0 && _world < TOWNS_WORLD_COUNT &&
		_x >= 0 && _x < TOWNS_MAP_SIZE && _y >= 0 && _y < TOWNS_MAP_SIZE &&
		_gatePhase >= 0 && _gatePhase < TownsWorld::kGatePhases;
}

void TownsCharacter::setStartingValues() {
	const TownsBonus *const bonuses[] = {
		TownsItems::getRace(_race), TownsItems::getSex(_sex), TownsItems::getClass(_class)
	};
	for (const TownsBonus *bonus : bonuses) {
		assert(bonus);
		_strength += bonus->_strength;
		_agility += bonus->_agility;
		_stamina += bonus->_stamina;
		_charisma += bonus->_charisma;
		_wisdom += bonus->_wisdom;
		_intelligence += bonus->_intelligence;
	}

	_japanese = Shared::FMTownsResources::isJapanese();
	_sprite = getSprite();
	_magic = 'A';
	_hits = 400;
	_maxHits = 400;
	_gold = 400;
	_food = 400 * TOWNS_FOOD_UNIT;
	_armour[TARMOUR_SKIN] = 1;
	_armour[TARMOUR_CLOTH] = 1;
	_weapons[TWEAPON_HANDS] = 1;
	_weapons[TWEAPON_DAGGER] = 1;
	_world = TWORLD_1423_BC;
	_x = 20;
	_y = 20;
	// The original adds the time, but its rosters show that this gets lost
	_seed = _wisdom + _class;
}

void TownsCharacter::refill() {
	_food = 9999 * TOWNS_FOOD_UNIT;
	_torches = _keys = _tools = 99;
	_gold = 9999;
	if (_cheatMode == TCHEAT_RICHMAN) {
		_hits = _race == TRACE_DWARF ? 99 : 75;
		return;
	}

	_fuel = _hits = 9999;
	_experience = 2500;
	_strength = _agility = _stamina = 99;
	_charisma = _wisdom = _intelligence = 99;
}

int TownsCharacter::getSprite() const {
	int sprite;
	switch (_class) {
	case TCLASS_CLERIC:
		sprite = 4;
		break;
	case TCLASS_WIZARD:
		sprite = 8;
		break;
	case TCLASS_THIEF:
		sprite = 12;
		break;
	default:	// Fighter
		sprite = 0;
		break;
	}
	return _sex == TSEX_FEMALE ? sprite + 2 : sprite;
}

void TownsCharacter::startCheatMode() {
	_cheatMode = _mode == TCHEAT_NONE && _name.hasPrefix("TOY") ?
		(int)TCHEAT_DUNGEON_MASTER : _mode;
}

Shared::TownsLoadResult TownsRoster::load() {
	clear();

	Shared::TownsTextFile file;
	const Shared::TownsLoadResult result = file.load(ROSTER_FILE, ROSTER_TITLE);
	if (result != Shared::TLOAD_OK) {
		_isDamaged = result == Shared::TLOAD_DAMAGED;
		return result;
	}

	// The second line has the language, which is a ScummVM setting here
	Common::String language;
	file.syncText("", language);

	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i) {
		TownsCharacter c;
		syncCharacter(file, i, c);
		if (file.isDamaged()) {
			warning("TownsRoster: '%s' is damaged at character %d", ROSTER_FILE, i);
			clear();
			_isDamaged = true;
			return Shared::TLOAD_DAMAGED;
		}
		if (!c.isEmpty() && !c.isValid()) {
			warning("TownsRoster: Skipped invalid character %d", i);
			_isDamaged = true;
			continue;
		}
		// Unused slots have no letters for these
		if (c.isEmpty())
			c = TownsCharacter();
		_characters[i] = c;
	}
	return Shared::TLOAD_OK;
}

bool TownsRoster::save() {
	if (_isDamaged && !Shared::TownsTextFile::backUp(ROSTER_FILE))
		return false;
	_isDamaged = false;

	Shared::TownsTextFile file;
	file.create(ROSTER_TITLE, true);
	int language = Shared::FMTownsResources::isJapanese() ? 1 : 0;
	file.syncNumber("LINGUAL", language);
	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i) {
		TownsCharacter c = _characters[i];
		syncCharacter(file, i, c);
	}
	return file.save(ROSTER_FILE);
}

bool TownsRoster::isEmpty() const {
	for (const TownsCharacter &c : _characters) {
		if (!c.isEmpty())
			return false;
	}
	return true;
}

void TownsRoster::clear() {
	for (TownsCharacter &c : _characters)
		c = TownsCharacter();
	_isDamaged = false;
}

Common::Array<int *> TownsRoster::getFields(TownsCharacter &c) {
	Common::Array<int *> fields;
	auto add = [&fields](int *values, int count) {
		for (int i = 0; i < count; ++i)
			fields.push_back(values + i);
	};

	for (int *field : { &c._mode, &c._japanese, &c._shape, &c._sprite, &c._torches,
			&c._strength, &c._agility, &c._stamina, &c._charisma, &c._wisdom,
			&c._intelligence, &c._race, &c._class, &c._sex, &c._magic, &c._hits,
			&c._maxHits, &c._experience, &c._food, &c._gold, &c._keys, &c._world,
			&c._tools, &c._readyArmour, &c._readyWeapon })
		fields.push_back(field);

	add(c._armour, TOWNS_ARMOUR_COUNT);
	add(c._weapons, TOWNS_WEAPON_COUNT);
	add(c._items, TOWNS_ITEM_COUNT);
	add(c._spells, TOWNS_SPELL_COUNT);

	for (int *field : { &c._moves, &c._mapKind, &c._worldX, &c._worldY,
			&c._dungeonX, &c._dungeonY, &c._x, &c._y, &c._torch, &c._readySpell,
			&c._vehicle, &c._seed, &c._fuel, &c._found, &c._gatePhase,
			&c._armsParalyzed, &c._legsParalyzed, &c._sleeping, &c._gateX,
			&c._gateY, &c._gateTime })
		fields.push_back(field);

	assert(fields.size() == ARRAYSIZE(ROSTER_FIELDS));
	return fields;
}

void TownsRoster::syncCharacter(Shared::TownsTextFile &file, int slot, TownsCharacter &c) {
	file.syncName(Common::String::format("(%d)NAME", slot), c._name, TOWNS_NAME_LENGTH);

	const Common::Array<int *> fields = getFields(c);
	for (uint i = 0; i < fields.size(); ++i)
		syncField(file, ROSTER_FIELDS[i], *fields[i]);
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
