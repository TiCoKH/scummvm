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


#include "goldbox/secret/views/dialogs/secret_character_profile.h"
#include "goldbox/gen2/gen2_character.h"
#include "goldbox/secret/secret_frames.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

using Common::String;

namespace {

const int kGreen = 10;
const int kMagenta = 13;
const int kYellow = 14;
const int kWhite = 15;

String text(const char *key) {
	return VmInterface::getString(key);
}

String listText(const char *list, int index) {
	return VmInterface::getString(String::format("%s.%d", list, index));
}

/** Write text ending in the column before endX. */
void writeRight(Surface &s, int endX, int y, int color, const String &str) {
	s.writeStringC(endX - (int)str.size(), y, color, str);
}

/** The first class given up whose level the new class has passed, or -1. */
int passedClass(const Gen2::Gen2Character &pc) {
	for (int i = Data::C_CLERIC; i <= Data::C_THIEF; ++i) {
		if (pc.oldClassLevels[i] > 0
				&& pc.oldClassLevels[i] < pc.currentDualClassLevel())
			return i;
	}
	return -1;
}

} // namespace

void SecretCharacterProfile::draw() {
	if (!_adnd)
		return;
	Surface s = getSurface();
	drawCharacterFrame(s);
	drawHeader();
	redrawStats();
	redrawValuables();
	redrawCombat();
}

void SecretCharacterProfile::redrawStats() {
	if (!_adnd)
		return;
	static const char *const kLabels[6] = {
		"profile.str", "profile.int", "profile.wis",
		"profile.dex", "profile.con", "profile.cha"
	};
	const Data::AbilityScores &scores = _adnd->abilities;
	const Data::Stat *const stats[6] = {
		&scores.strength, &scores.intelligence, &scores.wisdom,
		&scores.dexterity, &scores.constitution, &scores.charisma
	};
	Surface s = getSurface();
	for (int i = 0; i < 6; ++i) {
		const int y = 9 + i;
		const int color = _field == i ? kMagenta : kGreen;
		const uint8 value = stats[i]->current;
		s.clearBox(5, y, 12, y, 0);
		s.writeStringC(1, y, kGreen, text(kLabels[i]));
		s.writeStringC(value < 10 ? 6 : 5, y, color, String::format("%u", value));

		bool changed = value != stats[i]->base;
		if (i == 0) {
			const uint8 exceptional = scores.strException.current;
			if (value == 18 && exceptional > 0)
				s.writeStringC(7, y, color, String::format("(%02u)", exceptional % 100));
			changed = changed || exceptional != scores.strException.base;
		}
		if (changed)
			s.writeStringC(12, y, color, "*");
	}
}

void SecretCharacterProfile::redrawValuables() {
	if (!_adnd)
		return;
	Surface s = getSurface();
	s.clearBox(20, 9, 38, 15, 0);
	int y = 9;
	for (int i = 0; i < Data::VALUABLE_COUNT; ++i) {
		const uint16 count = _adnd->valuableItems.values[i];
		if (!count)
			continue;
		s.writeStringC(20, y, kGreen, listText("stats.currencies", i));
		writeRight(s, 38, y, kGreen, String::format("%u", count));
		++y;
	}
}

void SecretCharacterProfile::redrawCombat() {
	if (!_adnd)
		return;
	Surface s = getSurface();
	const Data::StatHP &hp = _adnd->hitPoints;
	s.writeStringC(20, 3, kWhite, text("profile.hitpoints"));
	s.clearBox(31, 3, 37, 3, 0);
	const String current = String::format("%u", hp.current);
	s.writeStringC(31, 3, _field == kFieldHitPoints ? kMagenta
		: (hp.current < hp.max ? kYellow : kGreen), current);
	s.writeStringC(31 + (int)current.size(), 3, kGreen, String::format("/%u", hp.max));

	s.clearBox(1, 17, 18, 19, 0);
	s.clearBox(20, 17, 38, 19, 0);
	s.writeStringC(1, 17, kWhite, text("profile.armorclass"));
	writeRight(s, 18, 17, kGreen, String::format("%d", _adnd->armorClass.getCurrent()));
	s.writeStringC(20, 17, kWhite, text("profile.encumbrance"));
	writeRight(s, 38, 17, kGreen, String::format("%u", _adnd->encumbrance));
	s.writeStringC(1, 18, kWhite, text("profile.thac0"));
	writeRight(s, 18, 18, kGreen, String::format("%d", _adnd->thac0.getCurrent()));
	s.writeStringC(20, 18, kWhite, text("profile.movement"));
	writeRight(s, 38, 18, kGreen, String::format("%u", _adnd->movement.current));

	const Data::CombatRoll &roll = _adnd->curPrimaryRoll;
	String damage = String::format("%ud%u", roll.action.roll.diceNum,
		roll.action.roll.diceSides);
	if (roll.action.modifier != 0)
		damage += String::format("%+d", roll.action.modifier);
	s.writeStringC(1, 19, kWhite, text("profile.damage"));
	writeRight(s, 18, 19, kGreen, damage);
}

void SecretCharacterProfile::redrawName() {
	if (!_adnd)
		return;
	Surface s = getSurface();
	s.clearBox(1, 1, 19, 1, 0);
	drawName();
}

void SecretCharacterProfile::drawName() {
	if (!_adnd)
		return;
	Surface s = getSurface();
	const String &name = _adnd->name;
	if (_field != kFieldName) {
		s.writeStringC(1, 1, _adnd->getNameColor(), name);
		return;
	}
	s.writeStringC(1, 1, kMagenta, name);
	const char letter = _cursor < name.size() ? name[_cursor] : ' ';
	s.writeStringC(1 + (int)_cursor, 1, kWhite, String(letter == ' ' ? '%' : letter));
}

void SecretCharacterProfile::setField(int field, uint cursor) {
	_field = field;
	_cursor = cursor;
	redraw();
}

String SecretCharacterProfile::levelText() const {
	const Gen2::Gen2Character &pc = *static_cast<const Gen2::Gen2Character *>(_adnd);
	bool changedClass = false;
	for (int i = Data::C_CLERIC; i <= Data::C_THIEF; ++i)
		changedClass = changedClass || pc.oldClassLevels[i] > 0;

	if (changedClass && pc.race == Data::R_HUMAN) {
		String levels = String::format("%u", pc.currentDualClassLevel());
		const int passed = passedClass(pc);
		if (passed >= 0)
			levels += String::format("/%u", pc.oldClassLevels[passed]);
		return levels;
	}

	String levels;
	for (int i = Data::C_CLERIC; i <= Data::C_THIEF; ++i) {
		if (!pc.levels.levels[i])
			continue;
		if (!levels.empty())
			levels += '/';
		levels += String::format("%u", pc.levels.levels[i] + pc.oldClassLevels[i]);
	}
	return levels;
}

String SecretCharacterProfile::classText() const {
	const Gen2::Gen2Character &pc = *static_cast<const Gen2::Gen2Character *>(_adnd);
	String classes = listText("stats.classes", pc.classType);
	const int passed = pc.race == Data::R_HUMAN ? passedClass(pc) : -1;
	if (passed >= 0)
		classes += "/" + listText("stats.classes", passed);
	return classes;
}

void SecretCharacterProfile::drawHeader() {
	Surface s = getSurface();
	drawName();
	s.writeStringC(20, 1, kWhite, text("profile.status"));
	s.writeStringC(27, 1, kGreen, listText("stats.conditions", _adnd->healthStatus));
	s.writeStringC(1, 3, kWhite, listText("stats.gender", _adnd->gender));
	s.writeStringC(8, 3, kWhite, String::format("%u", _adnd->age) + text("profile.years"));
	s.writeStringC(1, 4, kWhite, listText("stats.alignments", _adnd->alignment));
	s.writeStringC(20, 4, kWhite, listText("stats.races", _adnd->race));
	s.writeStringC(1, 5, kWhite, classText());
	s.writeStringC(1, 7, kWhite, text("profile.level"));
	s.writeStringC(7, 7, kWhite, levelText());
	s.writeStringC(24, 6, kWhite, text("profile.exp"));
	const String experience = String::format("%u", _adnd->experiencePoints);
	s.writeStringC(20 + (20 - (int)experience.size()) / 2, 7, kGreen, experience);

	using Data::Items::Slot;
	const Data::Items::CharacterItem *weapon = _adnd->getEquippedItem(Slot::S_MAIN_HAND);
	if (weapon)
		s.writeStringC(1, 21, kGreen, weapon->getDisplayName());
	const Data::Items::CharacterItem *armor = _adnd->getEquippedItem(Slot::S_BODY_ARMOR);
	if (armor)
		s.writeStringC(1, 22, kGreen, armor->getDisplayName());
}

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox
