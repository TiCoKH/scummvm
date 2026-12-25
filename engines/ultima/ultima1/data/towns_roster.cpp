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

#include "ultima/ultima1/data/towns_roster.h"

#include "common/config-manager.h"
#include "common/file.h"
#include "common/language.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima1/data/map.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const char *const ROSTER_FILE = "ROSTER.UT1";

// Lines of a character after its name
struct RosterField {
	const char *_name;
	int _count;
	int _firstNumber;
};

static const RosterField ROSTER_FIELDS[] = {
	{ "RACE", 1, 0 },
	{ "TYPE", 1, 0 },
	{ "SEX", 1, 0 },
	{ "HITPOINT", 1, 0 },
	{ "STRENGTH", 1, 0 },
	{ "AGILITY", 1, 0 },
	{ "STAMINA", 1, 0 },
	{ "CHARISMA", 1, 0 },
	{ "WISDOM", 1, 0 },
	{ "INTELLIGENCE", 1, 0 },
	{ "GOLD", 1, 0 },
	{ "EXPERIENCE", 1, 0 },
	{ "FOOD", 1, 0 },
	{ "WEAPON", 1, 0 },
	{ "SPELL", 1, 0 },
	{ "ARMOUR", 1, 0 },
	{ "VEHICLE", 1, 0 },
	{ "RANDSEED", 1, 0 },
	{ "X", 1, 0 },
	{ "Y", 1, 0 },
	{ "SOUNDSWITCH", 1, 0 },
	{ "QUEST%d", 8, 1 },
	{ "GEMS%d", 4, 1 },
	{ "ARMOUR%d", 6, 1 },
	{ "WEAPON%02d", 16, 1 },
	{ "SPELL%d", 11, 1 },
	{ "VEHICLE%d", 8, 1 },
	{ "DEADDALEKS", 1, 0 },
	{ "LANDMARK", 1, 0 },
	{ "HEAPPOINTER", 1, 0 },
	{ "TOTAL", 1, 0 },
	{ "FUEL", 1, 0 },
	{ "SHIELD", 1, 0 },
	{ "VITEM%d", TOWNS_SAVED_VEHICLES, 0 },
	{ "VXPOS%d", TOWNS_SAVED_VEHICLES, 0 },
	{ "VYPOS%d", TOWNS_SAVED_VEHICLES, 0 },
	{ "DEBUGMODE", 1, 0 }
};

bool TownsCharacter::isValid() const {
	return _race >= 0 && _race < 4 && _class >= 0 && _class < 4 &&
		_sex >= 0 && _sex < 3 &&
		_readyWeapon >= 0 && _readyWeapon < ARRAYSIZE(_weapons) &&
		_readySpell >= 0 && _readySpell < ARRAYSIZE(_spells) &&
		_readyArmour >= 0 && _readyArmour < ARRAYSIZE(_armour) &&
		_vehicle >= 0 && _vehicle < ARRAYSIZE(_vehicles) &&
		_mapX >= 0 && _mapX < OVERWORLD_WIDTH &&
		_mapY >= 0 && _mapY < OVERWORLD_HEIGHT;
}

void TownsCharacter::setStartingValues() {
	switch (_race) {
	case 0:		// Human
		_intelligence += 5;
		break;
	case 1:		// Elf
		_agility += 5;
		break;
	case 2:		// Dwarf
		_strength += 5;
		break;
	default:	// Bobbit
		_strength -= 5;
		_wisdom += 10;
		break;
	}

	switch (_class) {
	case TCLASS_FIGHTER:
		_strength += 10;
		_agility += 10;
		break;
	case TCLASS_CLERIC:
		_wisdom += 10;
		break;
	case TCLASS_WIZARD:
		_intelligence += 10;
		break;
	default:	// Thief
		_agility += 10;
		break;
	}

	_hits = 150;
	_gold = 100;
	_food = 200;
	_readyWeapon = 1;
	_readyArmour = 1;
	_mapX = 49;
	_mapY = 40;
	_soundOn = 1;
	// The original adds the time, but its rosters show that this gets lost
	_randomSeed = _wisdom + _class;

	// The first entries stand for bare hands, no armour and so on
	_armour[0] = -1;
	_armour[1] = 1;
	_weapons[0] = -1;
	_weapons[1] = 2;
	_spells[0] = -1;
	_vehicles[0] = -1;
	_landmark = -1;
	for (int i = 0; i < TOWNS_SAVED_VEHICLES; ++i) {
		_vehicleX[i] = -1;
		_vehicleY[i] = -1;
	}
}

int TownsCharacter::raiseAttribute(int TownsCharacter::*attribute) {
	const int MAX_ATTRIBUTE = 99;
	const int value = this->*attribute;
	const int points = CLIP(MAX_ATTRIBUTE - value, 0, (value + 8) / 10);
	this->*attribute += points;
	return points;
}

int TownsCharacter::getWeaponRange() const {
	static const byte RANGES[] = { 1, 1, 1, 1, 0, 1, 1, 3, 0, 0, 0, 1, 3, 1, 3, 3 };
	return RANGES[_readyWeapon];
}

int TownsCharacter::findMissingWeapon() const {
	for (int i = 1; i < ARRAYSIZE(_weapons); ++i) {
		if (_weapons[i] == 0)
			return i;
	}
	return 0;
}

bool TownsCharacter::completeQuest(int castle) {
	if (_quests[castle] != TQUEST_ACTIVE)
		return false;
	_quests[castle] = TQUEST_COMPLETED;
	return true;
}

bool TownsRoster::load() {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (saves->exists(getSaveName())) {
		Common::ScopedPtr<Common::InSaveFile> saveFile(
			saves->openForLoading(getSaveName()));
		if (saveFile)
			return load(*saveFile);

		warning("TownsRoster: Could not open the savegame file");
		clear();
		_isDamaged = true;
		return false;
	}

	Common::File f;
	if (!f.open(ROSTER_FILE)) {
		clear();
		return false;
	}

	const bool isLoaded = load(f);
	// This file is never overwritten
	_isDamaged = false;
	return isLoaded;
}

bool TownsRoster::load(Common::SeekableReadStream &stream) {
	clear();

	// The second line has the language, which is a ScummVM setting here
	Common::String language;
	if (!readLine(stream).hasPrefix("Ro") || !readValue(stream, language)) {
		warning("TownsRoster: '%s' is not a roster", ROSTER_FILE);
		_isDamaged = true;
		return false;
	}

	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i) {
		TownsCharacter c;
		if (!readCharacter(stream, c)) {
			warning("TownsRoster: '%s' is damaged at character %d", ROSTER_FILE, i);
			clear();
			_isDamaged = true;
			return false;
		}
		if (!c.isEmpty() && !c.isValid()) {
			warning("TownsRoster: Skipped invalid character %d", i);
			_isDamaged = true;
			continue;
		}
		_characters[i] = c;
	}

	return true;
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

void TownsRoster::save(Common::WriteStream &stream) const {
	const bool japanese =
		Common::parseLanguage(ConfMan.get("language")) == Common::JA_JPN;
	stream.writeString("Roster data:ULTIMA I for FM-TOWNS\r\n");
	stream.writeString(Common::String::format("LANGAGE=%c\r\n", japanese ? 'J' : 'E'));
	for (int i = 0; i < TOWNS_ROSTER_SIZE; ++i)
		writeCharacter(stream, i, _characters[i]);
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

Common::String TownsRoster::getSaveName() {
	return ConfMan.getActiveDomainName() + "-roster.ut1";
}

Common::Array<int *> TownsRoster::getFields(TownsCharacter &c) {
	int *const fields[] = {
		&c._race, &c._class, &c._sex, &c._hits, &c._strength, &c._agility,
		&c._stamina, &c._charisma, &c._wisdom, &c._intelligence, &c._gold,
		&c._experience, &c._food, &c._readyWeapon, &c._readySpell,
		&c._readyArmour, &c._vehicle, &c._randomSeed, &c._mapX, &c._mapY,
		&c._soundOn, c._quests, c._gems, c._armour, c._weapons, c._spells,
		c._vehicles, &c._enemyVessels, &c._landmark, &c._entityCount,
		&c._turnCount, &c._shipFuel, &c._shipShield, c._vehicleTiles,
		c._vehicleX, c._vehicleY, &c._debugMode
	};
	static_assert(sizeof(fields) / sizeof(fields[0]) ==
		sizeof(ROSTER_FIELDS) / sizeof(ROSTER_FIELDS[0]), "Roster field without a name");
	return Common::Array<int *>(fields, ARRAYSIZE(fields));
}

Common::String TownsRoster::readLine(Common::SeekableReadStream &stream) {
	// Unused slots have a NUL as their name, which the stream's own readLine()
	// can't handle
	Common::String line;
	bool ended = false;
	for (;;) {
		const char c = stream.readByte();
		if (stream.eos() || stream.err() || c == '\n')
			break;
		if (c == '\0')
			ended = true;
		else if (c != '\r' && !ended)
			line += c;
	}
	return line;
}

bool TownsRoster::readValue(Common::SeekableReadStream &stream, Common::String &value) {
	const Common::String line = readLine(stream);
	const char *separator = strchr(line.c_str(), '=');
	if (!separator)
		return false;

	value = separator + 1;
	return true;
}

bool TownsRoster::readNumbers(Common::SeekableReadStream &stream, int *dest, int count) {
	Common::String value;
	for (int i = 0; i < count; ++i) {
		if (!readValue(stream, value))
			return false;
		dest[i] = atoi(value.c_str());
	}
	return true;
}

bool TownsRoster::readCharacter(Common::SeekableReadStream &stream, TownsCharacter &c) {
	// Like the original, this goes by the order of the lines
	if (!readValue(stream, c._name))
		return false;
	if (c._name.size() > TOWNS_NAME_LENGTH)
		c._name = Common::String(c._name.c_str(), TOWNS_NAME_LENGTH);

	const Common::Array<int *> fields = getFields(c);
	for (uint i = 0; i < fields.size(); ++i) {
		if (!readNumbers(stream, fields[i], ROSTER_FIELDS[i]._count))
			return false;
	}
	return true;
}

void TownsRoster::writeCharacter(Common::WriteStream &stream, int slot, TownsCharacter c) {
	if (c.isEmpty()) {
		stream.writeString(Common::String::format("(%d)NAME      =", slot));
		stream.writeByte(0);
		stream.writeString("\r\n");
	} else {
		stream.writeString(Common::String::format("(%d)NAME       =%s\r\n",
			slot, c._name.c_str()));
	}

	const Common::Array<int *> fields = getFields(c);
	for (uint i = 0; i < fields.size(); ++i) {
		const RosterField &field = ROSTER_FIELDS[i];
		for (int j = 0; j < field._count; ++j) {
			const Common::String name =
				Common::String::format(field._name, field._firstNumber + j);
			stream.writeString(Common::String::format("  %-12s=%d\r\n",
				name.c_str(), fields[i][j]));
		}
	}
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
