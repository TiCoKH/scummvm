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

#include "common/config-manager.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

static const char *const ROSTER_FILE = "ROSTER1.UT2";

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

static int parseValue(RosterFormat format, const Common::String &value) {
	const char letter = value.firstChar();

	switch (format) {
	case kLetter:
		return letter;
	case kIndex:
		return letter - 'A';
	case kMode:
		for (int i = TCHEAT_ZOMBIE; i <= TCHEAT_RICHMAN; ++i) {
			if (letter == MODE_LETTERS[i])
				return i;
		}
		return TCHEAT_NONE;
	case kLanguage:
		return letter != 'E';
	default:
		return atoi(value.c_str());
	}
}

static void writeValue(Common::WriteStream &stream, RosterFormat format, int value) {
	switch (format) {
	case kLetter:
		stream.writeByte(value);
		break;
	case kIndex:
		stream.writeByte('A' + value);
		break;
	case kMode:
		// The original writes the number, and so loses the mode
		stream.writeByte(MODE_LETTERS[value]);
		break;
	case kLanguage:
		stream.writeByte(value ? 'J' : 'E');
		break;
	default:
		stream.writeString(Common::String::format("%d", value));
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

TownsLoadResult TownsRoster::load() {
	clear();

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (saves->exists(getSaveName())) {
		Common::ScopedPtr<Common::InSaveFile> saveFile(
			saves->openForLoading(getSaveName()));
		if (saveFile && load(*saveFile))
			return TLOAD_OK;

		_isDamaged = true;
		return TLOAD_DAMAGED;
	}

	Common::File f;
	if (!f.open(ROSTER_FILE))
		return TLOAD_MISSING;

	const bool isLoaded = load(f);
	// This file is never overwritten
	_isDamaged = false;
	return isLoaded ? TLOAD_OK : TLOAD_DAMAGED;
}

bool TownsRoster::save() {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (_isDamaged && !saves->copySavefile(getSaveName(), getSaveName() + ".bak", false)) {
		warning("TownsRoster: Could not copy the damaged roster");
		return false;
	}
	_isDamaged = false;

	// Uncompressed, so that the original can use the file
	Common::ScopedPtr<Common::OutSaveFile> f(
		saves->openForSaving(getSaveName(), false));
	if (!f)
		return false;

	save(*f);
	f->finalize();
	return !f->err();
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

bool TownsRoster::load(Common::SeekableReadStream &stream) {
	const bool isRoster = stream.readByte() == 'R' && stream.readByte() == 'o';
	Common::String value;
	readValue(stream, value);	// The rest of the title

	// The second line has the language, which is a ScummVM setting here
	if (!isRoster || !readValue(stream, value)) {
		warning("TownsRoster: '%s' is not a roster", ROSTER_FILE);
		return false;
	}

	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i) {
		TownsCharacter c;
		if (!readCharacter(stream, c)) {
			warning("TownsRoster: '%s' is damaged at character %d", ROSTER_FILE, i);
			clear();
			return false;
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
	return true;
}

void TownsRoster::save(Common::WriteStream &stream) const {
	stream.writeString("Roster data:ULTIMA II for FM-TOWNS\r\n");
	stream.writeString(Common::String::format("LINGUAL=%d\r\n",
		Shared::FMTownsResources::isJapanese() ? 1 : 0));
	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i)
		writeCharacter(stream, i, _characters[i]);
}

Common::String TownsRoster::getSaveName() {
	return ConfMan.getActiveDomainName() + "-roster1.ut2";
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

bool TownsRoster::readValue(Common::SeekableReadStream &stream, Common::String &value) {
	// The stream's own readLine() can't handle the NULs of the unused slots
	bool isValue = false;
	bool ended = false;
	value.clear();
	for (;;) {
		const char c = stream.readByte();
		if (stream.eos() || stream.err() || c == '\n')
			break;
		if (c == '\0')
			ended = true;
		else if (isValue && !ended && c != '\r')
			value += c;
		else if (c == '=')
			isValue = true;
	}
	return isValue;
}

bool TownsRoster::readCharacter(Common::SeekableReadStream &stream, TownsCharacter &c) {
	// Like the original, this goes by the order of the lines
	if (!readValue(stream, c._name))
		return false;
	if (c._name.size() > TOWNS_NAME_LENGTH)
		c._name = Common::String(c._name.c_str(), TOWNS_NAME_LENGTH);

	const Common::Array<int *> fields = getFields(c);
	Common::String value;
	for (uint i = 0; i < fields.size(); ++i) {
		if (!readValue(stream, value))
			return false;
		*fields[i] = parseValue(ROSTER_FIELDS[i]._format, value);
	}
	return true;
}

void TownsRoster::writeCharacter(Common::WriteStream &stream, int slot, TownsCharacter c) {
	stream.writeString(Common::String::format("(%d)NAME=%s", slot, c._name.c_str()));
	if (c.isEmpty())
		stream.writeByte(0);
	stream.writeString("\r\n");

	const Common::Array<int *> fields = getFields(c);
	for (uint i = 0; i < fields.size(); ++i) {
		stream.writeString(Common::String::format("%s=", ROSTER_FIELDS[i]._name));
		writeValue(stream, ROSTER_FIELDS[i]._format, *fields[i]);
		stream.writeString("\r\n");
	}
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
