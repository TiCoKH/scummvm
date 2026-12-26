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

#include "ultima/ultima3/views/fmt/towns_overworld.h"

#include "common/system.h"
#include "common/util.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const char *const SPELL_LETTERS = "ABCDEFGHIJKLMNOP";

static const int SHOT_SPRITE = 0x8b;
static const int KILL = -1;
static const int MAGIC_BLAST = 75;
static const int CURE_MAGIC = 35;			// Given back if nobody is chosen
static const int WISE = 51;
static const int RECALL_WISDOM = 5;
static const int SHORT_LIGHT = 48;
static const int LONG_LIGHT = 240;

static const int OVERVIEW_X = 26;
static const int OVERVIEW_Y = 63;
static const int OVERVIEW_CELL = 5;
static const int DUNGEON_MAP_X = 50;
static const int DUNGEON_MAP_Y = 87;
static const uint32 BLINK_MILLIS = 300;		// Estimate

/** Most of them are in both lists */
enum SpellEffect {
	kSpellDispelOrcs,
	kSpellDispelSkeletons,
	kSpellMissile,
	kSpellFireBall,
	kSpellDrainLife,
	kSpellKill,
	kSpellFlames,
	kSpellKillMany,
	kSpellKillAll,
	kSpellWeaken,
	kSpellLight,
	kSpellLongLight,
	kSpellUp,
	kSpellDown,
	kSpellJump,
	kSpellLeave,
	kSpellTeleport,
	kSpellClericSpell,
	kSpellStopTime,
	kSpellOpenChest,
	kSpellHeal,
	kSpellHealMuch,
	kSpellCure,
	kSpellView,
	kSpellResurrect,
	kSpellRecall
};

static const SpellEffect WIZARD_SPELLS[Data::TOWNS_SPELL_COUNT] = {
	kSpellDispelOrcs, kSpellMissile, kSpellLight, kSpellDown,
	kSpellUp, kSpellFireBall, kSpellTeleport, kSpellDrainLife,
	kSpellLongLight, kSpellClericSpell, kSpellFlames, kSpellKill,
	kSpellStopTime, kSpellKillMany, kSpellWeaken, kSpellKillAll
};

static const SpellEffect CLERIC_SPELLS[Data::TOWNS_SPELL_COUNT] = {
	kSpellDispelSkeletons, kSpellOpenChest, kSpellHeal, kSpellLight,
	kSpellUp, kSpellDown, kSpellJump, kSpellCure,
	kSpellLeave, kSpellLongLight, kSpellHealMuch, kSpellView,
	kSpellKill, kSpellResurrect, kSpellKillAll, kSpellRecall
};

/** Two colors that take turns in both directions */
struct OverviewColors {
	byte _first;
	byte _second;
};

static OverviewColors getOverviewColors(int terrain) {
	static const OverviewColors COUNTER = { 5, 5 };
	static const OverviewColors OTHERS = { 1, 2 };

	switch (terrain) {
	case Data::TTILE_WATER:
		return { 1, 1 };
	case Data::TTILE_GRASS:
		return { 6, 6 };
	case Data::TTILE_BUSH:
		return { 4, 4 };
	case Data::TTILE_FOREST:
		return { 0, 4 };
	case Data::TTILE_MOUNTAIN:
	case Data::TTILE_TILE:
	case Data::TTILE_DOOR:
		return { 6, 2 };
	case Data::TTILE_DUNGEON:
		return { 3, 3 };
	case Data::TTILE_LAVA:
		return { 2, 2 };
	default:
		return terrain >= Data::TTILE_FIRST_COUNTER && terrain <= Data::TTILE_LAST_COUNTER ?
			COUNTER : OTHERS;
	}
}

void TownsOverworld::castBy(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	const Data::TownsProfessionInfo *profession =
		Data::TownsItems::getProfession((char)party().member(index)._profession);
	_actor = index;
	switch (profession ? profession->_spells : Data::TSPELLS_NONE) {
	case Data::TSPELLS_WIZARD:
		chooseSpellKind(0);
		break;
	case Data::TSPELLS_CLERIC:
		chooseSpellKind(1);
		break;
	case Data::TSPELLS_BOTH:
		message("cast.which_kind");
		askLetter(&TownsOverworld::chooseSpellKind, "WC", Shared::kEffectWhat);
		break;
	default:
		sound().playEffect(Shared::kEffectBump);
		message("cast.not_a_mage");
		break;
	}
}

void TownsOverworld::chooseSpellKind(int kind) {
	if (kind == kNoAnswer) {
		message("common.pass");
		return;
	}
	_isClericSpell = kind == 1;
	message(_isClericSpell ? "cast.cleric_spell" : "cast.wizard_spell");
	askSpell();
}

void TownsOverworld::askSpell() {
	showInfo("cast.range");
	askLetter(&TownsOverworld::castSpell, SPELL_LETTERS, Shared::kEffectFuzz);
}

void TownsOverworld::castSpell(int spell) {
	if (spell == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(_actor);
	const int magic = spell * Data::TownsItems::kMagicPerSpell;
	if (c._magic < magic) {
		sound().playEffect(Shared::kEffectBump);
		message("cast.no_magic");
		return;
	}

	c._magic -= magic;
	message(_isClericSpell ? Data::TownsItems::getClericSpellKey(spell) :
		Data::TownsItems::getWizardSpellKey(spell));
	drawPlayer(_actor);
	doSpell(_isClericSpell ? CLERIC_SPELLS[spell] : WIZARD_SPELLS[spell]);
}

void TownsOverworld::doSpell(int effect) {
	const Data::TownsCharacter &c = party().member(_actor);

	if (effect <= kSpellWeaken && !_battle.isActive()) {
		failSpell("spell_effect.not_here");
		return;
	}
	if ((effect == kSpellView || effect == kSpellResurrect || effect == kSpellRecall) &&
			_battle.isActive()) {
		failSpell("spell_effect.not_in_combat");
		return;
	}
	if (effect >= kSpellLight && effect <= kSpellLeave) {
		if (!_dungeon.isActive() || _battle.isActive()) {
			failSpell("spell_effect.not_here");
			return;
		}
		sound().playEffect(Shared::kEffectCast);
	}

	switch (effect) {
	case kSpellDispelOrcs:
		dispel(Data::TMONSTER_ORC);
		break;
	case kSpellDispelSkeletons:
		dispel(Data::TMONSTER_SKELETON);
		break;
	case kSpellMissile:
	case kSpellFireBall:
	case kSpellDrainLife:
	case kSpellKill:
		if (effect == kSpellMissile)
			_spellPower = MAX(getRandomNumber(40), 16);
		else if (effect == kSpellFireBall)
			_spellPower = MAGIC_BLAST;
		else if (effect == kSpellDrainLife)
			_spellPower = c._intelligence * 2;
		else
			_spellPower = KILL;
		sound().playEffect(Shared::kEffectSpell);
		askDirection(&TownsOverworld::shootSpell);
		break;
	case kSpellFlames:
	case kSpellKillMany:
	case kSpellKillAll:
		sound().playEffect(Shared::kEffectCast);
		if (effect == kSpellFlames)
			hitMonsters(MAGIC_BLAST);
		else
			hitMonsters(effect == kSpellKillMany ? c._intelligence * 2 : KILL);
		break;
	case kSpellWeaken:
		sound().playEffect(Shared::kEffectCast);
		if (_battle.type() != Data::TMONSTER_BRITISH) {
			sound().playEffect(Shared::kEffectHit);
			_battle.weakenMonsters();
		}
		break;
	case kSpellLight:
		_light = SHORT_LIGHT;
		break;
	case kSpellLongLight:
		_light = LONG_LIGHT;
		break;
	case kSpellUp:
		if (_dungeon.level() > 1)
			jumpToLevel(_dungeon.level() - 1);
		else
			leaveDungeon();
		break;
	case kSpellDown:
		if (_dungeon.level() < Data::TOWNS_DUNGEON_LEVELS)
			jumpToLevel(_dungeon.level() + 1);
		else
			failSpell("spell_effect.down_failed");
		break;
	case kSpellJump:
		jumpToLevel(_dungeon.level());
		break;
	case kSpellLeave:
		leaveDungeon();
		break;
	case kSpellTeleport:
		teleport();
		break;
	case kSpellClericSpell:
		sound().playEffect(Shared::kEffectCast);
		_isClericSpell = true;
		message("cast.fal_divi");
		askSpell();
		_letters.deleteLastChar();
		break;
	case kSpellStopTime:
		sound().playEffect(Shared::kEffectCast);
		_timeStopped = kStoppedTurns;
		break;
	case kSpellOpenChest:
		openChestWithSpell();
		break;
	case kSpellHeal:
	case kSpellHealMuch:
		sound().playEffect(Shared::kEffectCast);
		_spellPower = effect == kSpellHeal ? getRandomNumber(20) + 10 : getRandomNumber(80) + 20;
		message("spell_effect.heal_whom");
		askPlayer(&TownsOverworld::healMember, false);
		break;
	case kSpellCure:
		message("spell_effect.cure_whom");
		askPlayer(&TownsOverworld::cureMember, false);
		break;
	case kSpellView:
		sound().playEffect(Shared::kEffectCast);
		openOverview(_dungeon.isActive() ? "spell_effect.peer_dungeon" :
			"spell_effect.peer_outdoor");
		break;
	case kSpellResurrect:
		sound().playEffect(Shared::kEffectCast);
		message("spell_effect.resurrect_whom");
		askPlayer(&TownsOverworld::resurrectMember, true);
		break;
	case kSpellRecall:
		sound().playEffect(Shared::kEffectCast);
		message("spell_effect.recall_whom");
		askPlayer(&TownsOverworld::recallMember, true);
		break;
	default:
		failSpell("spell_effect.not_here");
		break;
	}
}

void TownsOverworld::failSpell(const char *key) {
	sound().playEffect(Shared::kEffectFuzz);
	message(key);
}

void TownsOverworld::shootSpell(int direction) {
	const int deltaX = (direction == kEast) - (direction == kWest);
	const int deltaY = (direction == kSouth) - (direction == kNorth);
	int x = _battle.fighter(_fighter)._x;
	int y = _battle.fighter(_fighter)._y;

	sound().playEffect(Shared::kEffectCast);
	for (;;) {
		x += deltaX;
		y += deltaY;
		if (!Data::TownsBattle::isInside(x, y)) {
			addStep(kStepMiss);
			return;
		}

		addEffect(x, y, SHOT_SPRITE);
		const int monster = _battle.findMonster(x, y);
		if (monster != Data::TownsBattle::kNobody) {
			addStep(kStepHitMonster, monster, _spellPower);
			addStep(kStepExperience);
			return;
		}
	}
}

void TownsOverworld::hitMonsters(int power) {
	for (int i = Data::TOWNS_PARTY_SIZE; i < Data::TownsBattle::kFighters; ++i) {
		if (_battle.fighter(i).isThere() && getRandomNumber(3) != 0)
			addStep(kStepHitMonster, i, power);
	}
	addStep(kStepExperience);
}

void TownsOverworld::dispel(int monsterType) {
	if (!_battle._canDispel) {
		failSpell("spell_effect.only_once");
	} else if (_battle.type() != monsterType) {
		failSpell("spell_effect.dispel_no_effect");
	} else {
		_battle._canDispel = false;
		if (getRandomNumber(10) > 4) {
			sound().playEffect(Shared::kEffectCast);
			hitMonsters(KILL);
		} else {
			failSpell("spell_effect.dispel_failed");
		}
	}
}

void TownsOverworld::teleport() {
	sound().playEffect(Shared::kEffectSwell);
	if (!isInWorld() || _battle.isActive() || party()._vehicle == Data::TMONSTER_SHIP) {
		failSpell("spell_effect.not_here");
		return;
	}

	int x;
	int y;
	int object;
	do {
		x = getRandomNumber(Data::TOWNS_MAP_SIZE - 1);
		y = getRandomNumber(Data::TOWNS_MAP_SIZE - 1);
		object = getObject(x, y);
	} while (object != Data::TTILE_GRASS && object != Data::TTILE_BUSH &&
		object != Data::TTILE_FOREST);

	_x = x;
	_y = y;
	startFlash(kFlashGate);
}

void TownsOverworld::healMember(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	party().member(index).addHits(_spellPower);
	sound().playEffect(Shared::kEffectCast);
	drawPlayer(index);
	flashPlayer(index);
}

void TownsOverworld::cureMember(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		party().member(_actor)._magic += CURE_MAGIC;
		drawPlayer(_actor);
		return;
	}

	Data::TownsCharacter &c = party().member(index);
	if (c._status != Data::TSTATUS_POISONED) {
		sound().playEffect(Shared::kEffectBump);
		message("spell_effect.cure_failed");
	}
	c._status = Data::TSTATUS_GOOD;
	sound().playEffect(Shared::kEffectCast);
	drawPlayer(index);
	flashPlayer(index);
}

void TownsOverworld::resurrectMember(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(index);
	if (c._status != Data::TSTATUS_DEAD) {
		message("spell_effect.resurrect_failed");
		return;
	}

	const bool isWise = party().member(_actor)._wisdom >= WISE;
	const bool isFailure = getRandomNumber(isWise ? 6 : 3) == 0;
	c._status = isFailure ? Data::TSTATUS_ASHES : Data::TSTATUS_GOOD;
	sound().playEffect(Shared::kEffectCast);
	drawPlayer(index);
	flashPlayer(index);
	if (isFailure)
		failSpell("spell_effect.turned_to_ashes");
}

void TownsOverworld::recallMember(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(index);
	if (c._status != Data::TSTATUS_ASHES) {
		message("spell_effect.recall_failed");
		return;
	}

	Data::TownsCharacter &caster = party().member(_actor);
	caster._wisdom = MAX(caster._wisdom - RECALL_WISDOM, 0);
	c._status = Data::TSTATUS_GOOD;
	sound().playEffect(Shared::kEffectHit);
	drawPlayer(index);
	drawPlayer(_actor);
	flashPlayer(index);
	flashPlayer(_actor);
}

void TownsOverworld::openChestWithSpell() {
	sound().playEffect(Shared::kEffectCast);
	if (getRandomNumber(3) == 0) {
		message("spell_effect.unlock_failed");
		return;
	}

	if (takeChest())
		openChest(_actor);
	else
		failSpell("spell_effect.no_chest");
}

void TownsOverworld::stopTime(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(index);
	if (c._powders <= 0) {
		sound().playEffect(Shared::kEffectBump);
		message("negate.no_powders");
		return;
	}
	--c._powders;
	_timeStopped = kStoppedTurns;
	if (!_battle.isActive())
		sound().playEffect(Shared::kEffectCast);
}

void TownsOverworld::openOverview(const char *key) {
	if (_dungeon.isActive()) {
		openDungeonMap(key);
		return;
	}

	const int SIZE = Data::TOWNS_MAP_SIZE * OVERVIEW_CELL;
	Common::Array<byte> pixels(SIZE * SIZE);

	for (int y = 0; y < SIZE; ++y) {
		for (int x = 0; x < SIZE; ++x) {
			const int column = x / OVERVIEW_CELL;
			const int row = y / OVERVIEW_CELL;
			OverviewColors colors = getOverviewColors(_map.getTerrain(column, row));
			if (isInWorld() && world().isWhirlpool(column, row))
				colors = { 7, 7 };
			const bool isFirst = (x % OVERVIEW_CELL + y % OVERVIEW_CELL) % 2 == 0;
			pixels[y * SIZE + x] = isFirst ? colors._first : colors._second;
		}
	}

	sound().playEffect(Shared::kEffectSwell);
	message(key);
	clearField();
	screen().putPixelBlock(&pixels[0], pixels.size(), OVERVIEW_X, OVERVIEW_Y, SIZE, SIZE, 8);
	showInfo("peer.push_space");
	_state = kStateOverview;
}

void TownsOverworld::openDungeonMap(const char *key) {
	message(key);
	clearField();
	// The first row and column come again at the end
	for (int row = 0; row <= Data::TownsDungeon::kSize; ++row) {
		for (int column = 0; column <= Data::TownsDungeon::kSize; ++column)
			drawDungeonMapCell(column, row);
	}
	showInfo("peer.push_space");
	_state = kStateOverview;
}

void TownsOverworld::drawDungeonMapCell(int column, int row) {
	const int SIZE = Data::TownsDungeon::kPictureSize;
	const byte *src = Data::TownsDungeon::getMapPicture(_dungeon.getCell(column, row));
	byte pixels[SIZE * SIZE];

	for (int i = 0; i < SIZE * SIZE; i += 2, ++src) {
		pixels[i] = *src & 15;
		pixels[i + 1] = *src >> 4;
	}
	screen().putPixelBlock(pixels, sizeof(pixels), DUNGEON_MAP_X + column * SIZE,
		DUNGEON_MAP_Y + row * SIZE, SIZE, SIZE, 8);
}

void TownsOverworld::drawOverviewParty() {
	const bool isBlink = g_system->getMillis() / BLINK_MILLIS % 2 == 0;
	if (_dungeon.isActive()) {
		const int SIZE = Data::TownsDungeon::kPictureSize;
		const int left = DUNGEON_MAP_X + _dungeon.x() * SIZE;
		const int top = DUNGEON_MAP_Y + _dungeon.y() * SIZE;
		if (isBlink)
			screen().drawColoredRectangle(left, top, left + SIZE - 1, top + SIZE - 1, 0);
		else
			drawDungeonMapCell(_dungeon.x(), _dungeon.y());
		return;
	}

	const int x = OVERVIEW_X + _x * OVERVIEW_CELL;
	const int y = OVERVIEW_Y + _y * OVERVIEW_CELL;
	const uint16 color = isBlink ? 7 : 2;
	screen().drawColoredRectangle(x, y, x + OVERVIEW_CELL - 1, y + OVERVIEW_CELL - 1, color);
}

void TownsOverworld::closeOverview(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;
	clearInfo();
	clearField();
	_state = kStateCommand;
	finishTurn();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
