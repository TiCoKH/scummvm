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

#include "ultima/ultima3/data/towns_character.h"

#include "common/util.h"
#include "ultima/shared/fmt/towns_text_file.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const int HITS_PER_LEVEL = 100;
static const int MAX_HITS = 2500;
static const int MAX_HITS_WITHOUT_MARK = 500;

bool TownsCharacter::isValid() const {
	return TownsItems::getRace((char)_race) && TownsItems::getProfession((char)_profession) &&
		TownsItems::getSexKey((char)_sex) && TownsItems::getStatusKey((char)_status) &&
		_readyArmour >= 0 && _readyArmour < TOWNS_ARMOUR_COUNT &&
		_readyWeapon >= 0 && _readyWeapon < TOWNS_WEAPON_COUNT;
}

int TownsCharacter::getLevel() const {
	return CLIP(_experience / 100 + 1, 1, 99);
}

int TownsCharacter::getSprite() const {
	const TownsProfessionInfo *profession = TownsItems::getProfession((char)_profession);
	const int sprite = profession ? profession->_combatTile : 0;
	return _sex == TSEX_FEMALE ? sprite + 2 : sprite;
}

void TownsCharacter::setStartingValues() {
	_status = TSTATUS_GOOD;
	_magic = TownsItems::getMaxMagic((char)_profession, _intelligence, _wisdom);
	_hits = 150;
	_maxHits = 150;
	_food = 150 * TOWNS_FOOD_UNIT;
	_gold = 150;
	_armours[TARMOUR_SKIN] = 1;
	_armours[TARMOUR_CLOTH] = 1;
	_weapons[TWEAPON_HAND] = 1;
	_weapons[TWEAPON_DAGGER] = 1;
}

void TownsCharacter::damage(int amount) {
	_hits -= amount;
	if (_hits < 0) {
		_hits = 0;
		_status = TSTATUS_DEAD;
	}
}

void TownsCharacter::addHits(int amount) {
	_hits = MIN(_hits + amount, _maxHits);
}

void TownsCharacter::addExperience(int amount) {
	_experience = MIN(_experience + amount, TOWNS_MAX_EXPERIENCE);
}

void TownsCharacter::addGold(int amount) {
	if (_gold + amount <= TOWNS_MAX_GOLD)
		_gold += amount;
}

bool TownsCharacter::pay(int amount) {
	if (_gold < amount)
		return false;
	_gold -= amount;
	return true;
}

void TownsCharacter::raiseAttribute(TownsAttribute attribute, int points) {
	const TownsRaceInfo *race = TownsItems::getRace((char)_race);
	if (!race)
		return;

	switch (attribute) {
	case TATTRIBUTE_STRENGTH:
		_strength = MIN(_strength + points, (int)race->_maxStrength);
		break;
	case TATTRIBUTE_DEXTERITY:
		_dexterity = MIN(_dexterity + points, (int)race->_maxDexterity);
		break;
	case TATTRIBUTE_INTELLIGENCE:
		_intelligence = MIN(_intelligence + points, (int)race->_maxIntelligence);
		break;
	case TATTRIBUTE_WISDOM:
		_wisdom = MIN(_wisdom + points, (int)race->_maxWisdom);
		break;
	default:
		break;
	}
}

TownsKingAnswer TownsCharacter::askKing() {
	const bool hasMark = _marks[TMARK_KINGS] != 0;

	if (_experience / HITS_PER_LEVEL < _maxHits / HITS_PER_LEVEL)
		return TKING_MORE_EXPERIENCE;
	if (_maxHits >= MAX_HITS)
		return TKING_NO_MORE;
	if (_maxHits >= MAX_HITS_WITHOUT_MARK && !hasMark)
		return TKING_SEEK_MARK;

	_maxHits += HITS_PER_LEVEL;
	if (!hasMark)
		_maxHits = MIN(_maxHits, MAX_HITS_WITHOUT_MARK);
	return TKING_GREATER;
}

int TownsCharacter::getSkill() const {
	// The original looks for these letters in the race
	switch (_profession) {
	case TPROFESSION_BARBARIAN:
	case TPROFESSION_ILLUSIONIST:
	case TPROFESSION_RANGER:
		return _dexterity + 40;
	case TPROFESSION_THIEF:
		return _dexterity + 80;
	default:
		return _dexterity;
	}
}

void TownsCharacter::recoverMagic() {
	// Like in the original, this can go one above the starting value
	switch (_profession) {
	case TPROFESSION_CLERIC:
		_magic += _magic <= _wisdom ? 1 : 0;
		break;
	case TPROFESSION_WIZARD:
		_magic += _magic <= _intelligence ? 1 : 0;
		break;
	case TPROFESSION_LARK:
	case TPROFESSION_ALCHEMIST:
		_magic += _magic <= _intelligence / 2 ? 1 : 0;
		break;
	case TPROFESSION_PALADIN:
	case TPROFESSION_ILLUSIONIST:
		_magic += _magic <= _wisdom / 2 ? 1 : 0;
		break;
	case TPROFESSION_DRUID:
		// Gets it for both attributes
		_magic += _magic <= _intelligence / 2 ? 1 : 0;
		_magic += _magic <= _wisdom / 2 ? 1 : 0;
		break;
	case TPROFESSION_RANGER:
		_magic += _magic < MIN(_intelligence, _wisdom) / 2 ? 1 : 0;
		break;
	default:
		break;
	}
}

void TownsCharacter::synchronize(Shared::TownsTextFile &file) {
	static const char *const MARK_NAMES[TMARK_COUNT] = {
		"  KING", "  SNAKE", "  FIRE", "  FORCE"
	};
	static const char *const CARD_NAMES[TCARD_COUNT] = {
		"  DEATH", "  MOON", "  SOL", "  LOVE"
	};

	for (int i = 0; i < TMARK_COUNT; ++i)
		file.syncFlag(MARK_NAMES[i], _marks[i]);
	for (int i = 0; i < TCARD_COUNT; ++i)
		file.syncFlag(CARD_NAMES[i], _cards[i]);

	file.syncNumber("  TORCHES", _torches);
	file.syncFlag("  MEMBER", _isMember);
	file.syncLetter("  STATUS", _status);
	file.syncNumber("  STRENGTH", _strength);
	file.syncNumber("  DEXTERITY", _dexterity);
	file.syncNumber("  INTELLIGENCE", _intelligence);
	file.syncNumber("  WISDOM", _wisdom);
	file.syncLetter("  RACE", _race);
	file.syncLetter("  PROFESSION", _profession);
	file.syncLetter("  SEX", _sex);
	file.syncNumber("  MAGIC", _magic);
	file.syncNumber("  HITPOINT", _hits);
	file.syncNumber("  MAXHIT", _maxHits);
	file.syncNumber("  EXPERIENCE", _experience);
	file.syncNumber("  FOOD1", _food);
	file.syncNumber("  FOOD2", _food2);
	file.syncNumber("  GOLD", _gold);
	file.syncNumber("  GEM", _gems);
	file.syncNumber("  KEY", _keys);
	file.syncNumber("  POWDER", _powders);

	file.syncIndex("  ARMOUR", _readyArmour);
	for (int i = 0; i < TOWNS_ARMOUR_COUNT; ++i)
		file.syncNumber(Common::String::format("  ARMOUR%d", i + 1), _armours[i]);
	file.syncIndex("  WEAPON", _readyWeapon);
	for (int i = 0; i < TOWNS_WEAPON_COUNT; ++i)
		file.syncNumber(Common::String::format("  WEAPON%02d", i + 1), _weapons[i]);
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
