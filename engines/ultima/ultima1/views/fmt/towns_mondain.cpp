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

#include "ultima/ultima1/views/fmt/towns_mondain.h"

#include "common/translation.h"
#include "ultima/ultima1/towns_music.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/data.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima1/gfx/fmt/towns_tiles.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// The original waits in loops, so all of these times are estimates
static const uint32 FRAME_MILLIS = 100;
static const uint32 DEFEATED_MILLIS = 4500;
static const uint32 VICTORIOUS_MILLIS = 10000;
static const uint32 LINE_MILLIS = 1400;
// Passes by itself when no key is pressed for this long
static const uint IDLE_FRAMES = 1500;

static const int ENDING_LINES = 39;

// Images of the map tiles, UT1TILE0.TIF and UT1TILE1.TIF, one after the other
static const int FLOOR_IMAGE = 0;
static const int ROCK_IMAGE = 14;
static const int PLAYER_IMAGE = 64;
static const int MONDAIN_IMAGE = 64 + 52;
static const int DEAD_IMAGE = 64 + 54;
static const int BAT_IMAGE = 64 + 56;
static const int GEM_IMAGE = 128;
static const int FLAME_IMAGE = 128 + 8;
static const int TIME_MACHINE_IMAGE = 128 + 52;

// Position of the arena on the screen
static const int ARENA_X = 16;
static const int ARENA_Y = 37;

int TownsMondain::countVehicles(int vehicle) const {
	return player()._vehicles[vehicle];
}

void TownsMondain::showStoryPage() {
	struct Page {
		const char *_format;
		int _lines;
		int _column;
		int _row;
	};
	static const Page PAGES[] = {
		{ "mondain.craft%d", 13, 1, 1 }, { "mondain.launch%d", 13, 0, 2 },
		{ "mondain.moment%d", 5, 0, 6 }, { "mondain.face%d", 5, 0, 6 }
	};
	static const byte HOLE_COLORS[] = { 14, 12, 13, 15 };
	const int LINES_ABOVE_HOLES = 3;

	if (_page == ARRAYSIZE(PAGES)) {
		closeNotice();
		startBattle();
		return;
	}

	const Page &page = PAGES[_page];
	_noticeBox->prepare();
	for (int i = 0; i < page._lines; ++i) {
		// The first page leaves room for the holes
		const int row = page._row + i + (_page == 0 && i >= LINES_ABOVE_HOLES ? 3 : 0);
		printAt(*_noticeBox, page._column, row,
			Common::String::format(page._format, i).c_str());
	}
	if (_page == 0) {
		_noticeBox->setCursor(1, 5);
		for (int i = 0; i < ARRAYSIZE(HOLE_COLORS); ++i) {
			_noticeBox->setFontColor(HOLE_COLORS[i]);
			_noticeBox->applyFont();
			print(*_noticeBox, Common::String::format("mondain.hole%d", i).c_str());
		}
		_noticeBox->setFontColor(15);
	}

	++_page;
	_state = kStateStory;
	showInfo("ui.press_space_continue");
	present();
}

void TownsMondain::openStatusBoxes() {
	_messageBox = createBox(10, 335, 350, 84, 41, 4, 15, 15, 9);
	_statusBox = createBox(366, 335, 263, 84, 31, 5, 15, 15, 9);
	printName(*_statusBox, 2, 0, player()._name);
	printAt(*_statusBox, 2, 1, "stats.hp_ex_label");
	printAt(*_statusBox, 2, 2, "stats.fd_cn_label");
	printAt(*_statusBox, 2, 3, "mondain.weapon_label");
	printAt(*_statusBox, 2, 4, "mondain.armour_label");
	drawStatus();
}

void TownsMondain::drawStatus() {
	const Data::TownsCharacter &c = player();

	printResources(*_statusBox);
	_statusBox->fillArea(12, 3, 30, 4);
	_statusBox->setFontColor(11);
	printAt(*_statusBox, 12, 3,
		Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	printAt(*_statusBox, 12, 4,
		Common::String::format("armour_names.armour%d", c._readyArmour).c_str());
	_statusBox->setFontColor(15);
}

void TownsMondain::startBattle() {
	// Frame of the arena
	static const int16 EDGES[][4] = {
		{ 11, 35, 624, 36 }, { 11, 325, 624, 326 },
		{ 10, 36, 11, 325 }, { 624, 36, 625, 325 }
	};

	sound().playTune(kTuneBattle);
	drawArena();
	for (const int16 *edge : EDGES)
		screen().drawColoredRectangle(edge[0], edge[1], edge[2], edge[3], 15);
	_idleFrames = 0;
	_state = kStateFight;
	present();
}

void TownsMondain::drawArena() {
	for (int y = 0; y < Data::TownsArena::kHeight; ++y) {
		for (int x = 0; x < Data::TownsArena::kWidth; ++x)
			drawSquare(Common::Point(x, y));
	}
}

void TownsMondain::drawSquare(const Common::Point &pos) {
	int image = FLOOR_IMAGE;

	if (pos == _arena.mondain()) {
		image = MONDAIN_IMAGE;
		if (_arena.mood() == Data::TMONDAIN_FLEEING)
			image = BAT_IMAGE;
		else if (_arena.mood() == Data::TMONDAIN_DEAD)
			image = DEAD_IMAGE;
		image += _arena.mondainFrame();
	} else if (pos == _arena.player()) {
		image = PLAYER_IMAGE + player()._class * 2;
	} else {
		switch (_arena.getTile(pos.x, pos.y)) {
		case Data::TARENA_ROCK:
			image = ROCK_IMAGE;
			break;
		case Data::TARENA_GEM:
			image = GEM_IMAGE + _arena.gemFrame();
			break;
		case Data::TARENA_FLAME:
			image = FLAME_IMAGE + _arena.flameFrame();
			break;
		case Data::TARENA_TIME_MACHINE:
			image = TIME_MACHINE_IMAGE;
			break;
		default:
			break;
		}
	}
	drawImage(image, pos);
}

void TownsMondain::drawImage(int image, const Common::Point &pos) {
	const int SIZE = Gfx::TownsTiles::kTileSize;
	const int PIXELS = Gfx::TownsTiles::kTilePixels;
	screen().putPixelBlock(&_tiles[image * PIXELS], PIXELS,
		ARENA_X + pos.x * SIZE, ARENA_Y + pos.y * SIZE, SIZE, SIZE, 8);
}

void TownsMondain::animate() {
	_arena.animate();
	drawSquare(_arena.flame());
	drawSquare(Common::Point(Data::TownsArena::kGemX, Data::TownsArena::kGemY));
	drawSquare(_arena.mondain());
}

void TownsMondain::closeNotice() {
	clearInfo();
	_noticeBox->hide(0);
	delete _noticeBox;
	_noticeBox = nullptr;
}

void TownsMondain::refuse(const char *key) {
	message(key);
	sound().playEffect(Shared::kEffectWhat);
}

void TownsMondain::endTurn() {
	Data::TownsCharacter &c = player();
	_idleFrames = 0;
	_state = kStateFight;

	_arena.spawnFlame();
	if (_arena.updateMood()) {
		message("mondain.mondain_is_dead");
		if (_arena.hasGem()) {
			message("mondain.or_is_he");
		} else {
			_messageBox->advanceLine();
			_hasWon = true;
		}
	}
	if (_hasWon) {
		win();
		return;
	}

	switch (_arena.takeTurn()) {
	case Data::TACTION_CHANT:
		message("mondain.chanting");
		break;
	case Data::TACTION_ATTACK:
		mondainAttacks();
		break;
	case Data::TACTION_CAST:
		mondainCasts();
		break;
	default:
		break;
	}

	drawStatus();
	drawArena();
	if (c._hits < 1 || c._food < 1)
		lose();
	present();
}

void TownsMondain::mondainAttacks() {
	const Data::TownsCharacter &c = player();
	message("mondain.attacked");
	sound().playEffect(Shared::kEffectMonster);

	// In the original armour and stamina make it worse
	const int chance = (c._readyArmour * 8 + 185 - c._stamina / 2) * 2;
	if (getRandomNumber(1, 255) > chance)
		message("combat.missed");
	else
		hurtPlayer(getRandomNumber(1, 20) + c._hits / 32);
}

void TownsMondain::mondainCasts() {
	static const char *const SPELLS[] = {
		"mondain.magic_missile", "mondain.mind_blaster", "mondain.psionic_shock"
	};
	const Data::TownsCharacter &c = player();
	const int spell = getRandomNumber(1, 238) % ARRAYSIZE(SPELLS);

	message("mondain.mondain_casts");
	message(SPELLS[spell]);
	sound().playEffect(Shared::kEffectCast);

	bool isHit;
	if (spell == 0)
		isHit = getRandomNumber(1, 255) < (195 - c._intelligence / 2 - c._wisdom) * 2;
	else
		isHit = getRandomNumber(1, 200) > 140;

	if (!isHit) {
		message("combat.missed");
	} else if (spell == 0) {
		hurtPlayer(getRandomNumber(1, 100));
	} else if (spell == 1) {
		message("mondain.stats_reduced");
		drainAttributes();
	} else {
		const int damage = c._hits / 32;
		hurtPlayer(damage > 255 ? damage - 254 : damage);
	}
}

void TownsMondain::drainAttributes() {
	Data::TownsCharacter &c = player();
	int *const attributes[] = {
		&c._strength, &c._agility, &c._stamina, &c._charisma, &c._wisdom, &c._intelligence
	};

	for (int *attribute : attributes) {
		if (*attribute > 16)
			*attribute -= *attribute / 8;
		else if (*attribute > 1)
			*attribute -= 2;
	}
}

void TownsMondain::hurtPlayer(int damage) {
	_messageBox->applyFont();
	print(*_messageBox, "mondain.hit");
	printNumber(*_messageBox, damage, 3);
	message("mondain.hit_damage");
	player()._hits -= damage;
	sound().playEffect(Shared::kEffectHit);
}

void TownsMondain::move(int deltaX, int deltaY, const char *directionKey) {
	switch (_arena.movePlayer(deltaX, deltaY)) {
	case Data::TSTEP_OK:
		message(directionKey);
		break;
	case Data::TSTEP_BLOCKED:
		message("mondain.blocked");
		sound().playEffect(Shared::kEffectBump);
		break;
	case Data::TSTEP_BURNED: {
		const int damage = MAX(player()._hits / 10, 1);
		sound().playEffect(Shared::kEffectBump);
		message("mondain.burned");
		printNumber(*_messageBox, damage, 3);
		message("combat.damage_by_guard");
		player()._hits -= damage;
		sound().playEffect(Shared::kEffectHit);
		break;
	}
	}
	endTurn();
}

void TownsMondain::attack() {
	const int weapon = player()._readyWeapon;

	_arena.wakeMondain();
	message("mondain.attack_with");
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("weapon_names.weapon%d", weapon).c_str());
	print(*_messageBox, "combat.attack_end");
	if (player().getWeaponRange() == 0) {
		refuse("combat.attack_question");
		endTurn();
		return;
	}

	print(*_messageBox, "combat.direction");
	askDirection(false);
}

void TownsMondain::askDirection(bool isCasting) {
	_isCasting = isCasting;
	_state = kStateDirection;
}

void TownsMondain::handleDirection(const Graphics::Views::KeypressMessage &msg) {
	const Data::TownsCharacter &c = player();
	const char *directionKey = nullptr;
	int deltaX = 0;
	int deltaY = 0;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		directionKey = "movement.west";
		deltaX = -1;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		directionKey = "movement.east";
		deltaX = 1;
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		directionKey = "movement.north";
		deltaY = -1;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		directionKey = "movement.south";
		deltaY = 1;
		break;
	default:
		if (msg.ascii == 0)
			return;
		break;
	}

	if (!directionKey) {
		message("mondain.nothing");
		if (_isCasting) {
			sound().playEffect(Shared::kEffectCast);
			if (c._readySpell == Data::SPELL_MAGIC_MISSILE)
				showSpellResult(false);
		}
	} else {
		message(directionKey);
		if (_isCasting) {
			castAhead(deltaX, deltaY);
		} else {
			strike(deltaX, deltaY, c.getWeaponRange(),
				getRandomNumber(2, MAX(c._readyWeapon * 3 + c._strength, 2)),
				c._agility + 50);
		}
	}
	endTurn();
}

void TownsMondain::strike(int deltaX, int deltaY, int range, int damage, int chance) {
	if (!_arena.isInLine(deltaX, deltaY, range) || getRandomNumber(1, 100) > chance) {
		message("combat.missed");
		return;
	}

	_arena.hurtMondain(damage);
	message("mondain.hit_mondain");
	printNumber(*_messageBox, damage, 3);
	message("combat.damage");
	sound().playEffect(Shared::kEffectHit);
}

void TownsMondain::cast() {
	Data::TownsCharacter &c = player();
	const int spell = c._readySpell;

	message("mondain.cast");
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("spells.long%d", spell).c_str());
	if (spell != Data::SPELL_PRAYER && c._spells[spell] < 1) {
		_messageBox->advanceLine();
		message("mondain.used_up_spell");
		sound().playEffect(Shared::kEffectCast);
		endTurn();
		return;
	}
	if (spell != Data::SPELL_PRAYER)
		--c._spells[spell];

	switch (spell) {
	case Data::SPELL_MAGIC_MISSILE:
	case Data::SPELL_CREATE:
	case Data::SPELL_DESTROY:
		message("spells.cast_direction");
		askDirection(true);
		return;
	case Data::SPELL_BLINK: {
		_messageBox->advanceLine();
		const bool hasWorked = isSpellSuccessful();
		if (hasWorked)
			_arena.blink();
		showSpellResult(hasWorked);
		break;
	}
	case Data::SPELL_KILL:
		_messageBox->advanceLine();
		if (isSpellSuccessful() && _arena.isMondainNear()) {
			message("mondain.kill_phrase");
			message("mondain.stronger");
			message("mondain.stronger2");
			_arena.strengthenMondain();
			sound().playEffect(Shared::kEffectCast);
		} else {
			showSpellResult(false);
		}
		break;
	default:
		_messageBox->advanceLine();
		showSpellResult(false);
		break;
	}
	endTurn();
}

void TownsMondain::castAhead(int deltaX, int deltaY) {
	const int MISSILE_RANGE = 5;
	const bool isSuccessful = isSpellSuccessful();

	switch (player()._readySpell) {
	case Data::SPELL_CREATE:
		showSpellResult(isSuccessful && _arena.placeRock(deltaX, deltaY));
		break;
	case Data::SPELL_DESTROY:
		showSpellResult(isSuccessful && _arena.removeRock(deltaX, deltaY));
		break;
	default:
		if (isSuccessful && _arena.isMondainNear())
			strike(deltaX, deltaY, MISSILE_RANGE, getMagicPower(), 100);
		else
			showSpellResult(false);
		break;
	}
}

void TownsMondain::showSpellResult(bool hasWorked) {
	message(hasWorked ? "mondain.done" : "spells.failed");
	sound().playEffect(Shared::kEffectCast);
}

bool TownsMondain::isSpellSuccessful() {
	const Data::TownsCharacter &c = player();
	return getRandomNumber(1, 249) < c._intelligence + 160 || c._class == Data::TCLASS_CLERIC;
}

int TownsMondain::getMagicPower() {
	const Data::TownsCharacter &c = player();
	const int power = getRandomNumber(2, MAX(c._intelligence, 2));

	switch (c._readyWeapon) {
	case Data::WEAPON_AMULET:
		return power * 3 / 2;
	case Data::WEAPON_WAND:
		return power * 2;
	case Data::WEAPON_STAFF:
	case Data::WEAPON_TRIANGLE:
		return power * 3;
	default:
		return power;
	}
}

void TownsMondain::get() {
	const int EXPLOSIONS = 5;
	Data::TownsCharacter &c = player();

	_messageBox->applyFont();
	print(*_messageBox, "mondain.get_gem");
	if (!_arena.isNextToGem()) {
		_messageBox->advanceLine();
		refuse("mondain.nothing_here");
		endTurn();
		return;
	}

	const int damage = c._hits * 3 / 4;
	_arena.destroyGem();
	message("space.jump_dots");
	printNumber(*_messageBox, damage, 4);
	message("combat.damage_by_guard");
	for (int i = 0; i < EXPLOSIONS; ++i)
		sound().playEffect(Shared::kEffectHit);
	message("mondain.gem_destroyed");
	c._hits -= damage;
	_hasWon = _arena.mood() == Data::TMONDAIN_DEAD;
	endTurn();
}

void TownsMondain::inform() {
	const bool hasGem = _arena.hasGem();
	const int lines = hasGem ? 2 : 5;

	message("mondain.inform");
	_noticeBox = createBox(13, 90, 346, 182, 41, 10, 15, 15, 14);
	for (int i = 0; i < lines; ++i) {
		printAt(*_noticeBox, 0, (hasGem ? 3 : 2) + i, Common::String::format(
			hasGem ? "mondain.making_gem%d" : "mondain.without_gem%d", i).c_str());
	}
	showInfo("ui.press_space_continue");
	_state = kStateNotice;
}

void TownsMondain::showInventory() {
	const int FIRST_ROW = 6;
	const int LAST_ROW = 12;

	collectInventory();
	message("stats.ztats");
	openInventoryBox();
	printCharacter(1);
	printInventory(FIRST_ROW, LAST_ROW);
	_state = kStateInventory;
}

void TownsMondain::openInventoryBox() {
	delete _noticeBox;
	_noticeBox = createBox(13, 58, 346, 246, 41, 14, 15, 15, 10);
}

void TownsMondain::closeInventoryPage() {
	const int LAST_ROW = 12;

	if (_inventory.empty()) {
		closeNotice();
		endTurn();
		return;
	}

	clearInfo();
	openInventoryBox();
	printInventory(1, LAST_ROW);
}

void TownsMondain::handleYellKey(const Graphics::Views::KeypressMessage &msg) {
	if (!typeWord(msg))
		return;

	if (_word.empty())
		message("npc.yell_pass");
	else if (_word == "ENDG" && player()._debugMode == 1)
		_hasWon = true;
	else if (!replyToWord(_word))
		_messageBox->advanceLine();
	endTurn();
}

void TownsMondain::handleCommand(const Graphics::Views::KeypressMessage &msg) {
	// Commands that are only useful elsewhere
	static const struct {
		Common::KeyCode _key;
		const char *_reply;
		const char *_reply2;
	} REPLIES[] = {
		{ Common::KEYCODE_b, "space.board", nullptr },
		{ Common::KEYCODE_d, "items.drop_question", nullptr },
		{ Common::KEYCODE_e, "space.enter", nullptr },
		{ Common::KEYCODE_f, "mondain.fire", nullptr },
		{ Common::KEYCODE_h, "mondain.hyperjump", nullptr },
		{ Common::KEYCODE_k, "mondain.klimb", nullptr },
		{ Common::KEYCODE_o, "space.open", nullptr },
		{ Common::KEYCODE_q, "mondain.quit", nullptr },
		{ Common::KEYCODE_s, "mondain.steal", "mondain.steal2" },
		{ Common::KEYCODE_t, "mondain.transact", "mondain.transact2" },
		{ Common::KEYCODE_u, "space.unlock", nullptr },
		{ Common::KEYCODE_v, "mondain.view", nullptr },
		{ Common::KEYCODE_x, "mondain.exit", nullptr }
	};

	sound().clearPendingEffects();
	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		move(-1, 0, "movement.west");
		return;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		move(1, 0, "movement.east");
		return;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		move(0, -1, "movement.north");
		return;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		move(0, 1, "movement.south");
		return;
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("space.pass");
		endTurn();
		return;
	case Common::KEYCODE_a:
		attack();
		return;
	case Common::KEYCODE_c:
		cast();
		return;
	case Common::KEYCODE_g:
		get();
		return;
	case Common::KEYCODE_i:
		inform();
		return;
	case Common::KEYCODE_n:
		message("npc.noise");
		cycleSoundMode();
		endTurn();
		return;
	case Common::KEYCODE_r:
		message("weapons.ready");
		message("weapons.ready_kind");
		_state = kStateReadyKind;
		return;
	case Common::KEYCODE_y:
		askWord();
		_state = kStateYell;
		return;
	case Common::KEYCODE_z:
		showInventory();
		return;
	default:
		break;
	}

	if (msg.ascii == 0 || msg.ascii >= 128)
		return;
	for (const auto &reply : REPLIES) {
		if (reply._key == msg.keycode) {
			if (reply._reply2)
				message(reply._reply);
			refuse(reply._reply2 ? reply._reply2 : reply._reply);
			endTurn();
			return;
		}
	}
	refuse("ui.huh");
	endTurn();
}

void TownsMondain::lose() {
	const int LINES = 6;

	message("mondain.you_are_dead", 11);
	_noticeBox = createBox(28, 90, 314, 182, 39, 10, 15, 15, 9);
	_noticeBox->setFontColor(14);
	for (int i = 0; i < LINES; ++i)
		printAt(*_noticeBox, 0, 2 + i, Common::String::format("mondain.defeated%d", i).c_str());

	// The overworld takes care of the resurrection
	player()._hits = 0;
	sound().stopTune();
	_state = kStateDefeated;
	_nextTime = g_system->getMillis() + DEFEATED_MILLIS;
}

void TownsMondain::win() {
	const int FANFARES = 3;

	drawStatus();
	drawArena();
	drawImage(DEAD_IMAGE, _arena.mondain());
	sound().stopTune();
	_noticeBox = createBox(14, 90, 342, 176, 41, 10, 15, 15, 9);
	_noticeBox->setFontColor(11);
	printAt(*_noticeBox, 1, 5, "mondain.thou_art_victorious");
	for (int i = 0; i < FANFARES; ++i)
		sound().playEffect(Shared::kEffectCast);

	_state = kStateVictorious;
	_nextTime = g_system->getMillis() + VICTORIOUS_MILLIS;
	present();
}

void TownsMondain::startEnding() {
	// Raised edge: left, top, right, bottom and color
	static const int16 EDGES[][5] = {
		{ 12, 39, 358, 40, 11 }, { 10, 41, 11, 414, 11 }, { 358, 41, 359, 42, 11 },
		{ 12, 41, 357, 42, 9 }, { 12, 41, 13, 412, 9 }, { 12, 413, 13, 414, 11 }
	};

	sound().playCdTrack(kCdTrackEnding);
	delete _noticeBox;
	_noticeBox = createBox(12, 41, 348, 374, 43, 22, 11, 11, 10);
	for (const int16 *edge : EDGES)
		screen().drawColoredRectangle(edge[0], edge[1], edge[2], edge[3], edge[4]);

	_noticeBox->setCursor(0, 1);
	_endingLine = 0;
	_state = kStateEnding;
	showEndingLine();
}

void TownsMondain::showEndingLine() {
	if (_endingLine == ENDING_LINES) {
		sound().playCdTrack(kCdTrackRoster);
		showInfo("mondain.restart");
		_state = kStateFinished;
		return;
	}

	_noticeBox->applyFont();
	print(*_noticeBox, Common::String::format("mondain.ending%d", _endingLine).c_str());
	_noticeBox->advanceLine();
	++_endingLine;
	_nextTime = g_system->getMillis() + LINE_MILLIS;
}

void TownsMondain::start() {
	static const char *const FILES[] = { "UT1MAP.TIF", "UT1TILE0.TIF", "UT1TILE1.TIF" };
	const int SET_PIXELS = Gfx::TownsTiles::kTilesPerSet * Gfx::TownsTiles::kTilePixels;

	bool isLoaded = true;
	_tiles.resize(ARRAYSIZE(FILES) * SET_PIXELS);
	for (int i = 0; i < ARRAYSIZE(FILES); ++i)
		isLoaded = isLoaded && Gfx::TownsTiles::loadSet(FILES[i], &_tiles[i * SET_PIXELS]);
	if (!isLoaded) {
		showDialog(_("Could not load the FM Towns graphics."));
		replaceView("TownsOverworld");
		return;
	}

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	screen().drawColoredRectangle(10, 47, 361, 398, 13);
	openStatusBoxes();
	sound().playTune(kTuneWorld);

	_arena.enter();
	_inventory.clear();
	_hasWon = false;
	_page = 0;
	_noticeBox = createBox(12, 37, 348, 288, 41, 17, 15, 15, 9);
	showStoryPage();
}

void TownsMondain::freeResources() {
	delete _statusBox;
	_statusBox = nullptr;

	if (_state != kStateNone) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_state = kStateNone;
	TownsPlayView::freeResources();
}

TownsMondain::TownsMondain() : TownsPlayView("TownsMondain") {
}

TownsMondain::~TownsMondain() {
	TownsMondain::freeResources();
}

bool TownsMondain::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	switch (_state) {
	case kStateStory:
		showStoryPage();
		break;
	case kStateFight:
		handleCommand(msg);
		break;
	case kStateDirection:
		handleDirection(msg);
		break;
	case kStateReadyKind:
		if (msg.ascii == 0)
			break;
		if (chooseReadyKind(msg)) {
			listReadyItems(40, 282);
			message("weapons.ready_item");
			_state = kStateReadyItem;
		} else {
			endTurn();
		}
		break;
	case kStateReadyItem:
		if (msg.ascii == 0)
			break;
		readyItem(msg);
		closeNotice();
		endTurn();
		break;
	case kStateYell:
		handleYellKey(msg);
		break;
	case kStateNotice:
		closeNotice();
		endTurn();
		break;
	case kStateInventory:
		if (msg.ascii != 0)
			closeInventoryPage();
		break;
	case kStateDefeated:
	case kStateVictorious:
	case kStateEnding:
		_nextTime = g_system->getMillis();
		break;
	case kStateFinished:
		replaceView("TownsTitle");
		break;
	default:
		break;
	}
	return true;
}

bool TownsMondain::tick() {
	const uint32 now = g_system->getMillis();
	if (_state == kStateNone || now < _nextTime)
		return TownsPlayView::tick();

	switch (_state) {
	case kStateFight:
	case kStateDirection:
	case kStateReadyKind:
	case kStateYell:
		_nextTime = now + FRAME_MILLIS;
		animate();
		drawCursor(*_messageBox);
		if (_state == kStateFight && ++_idleFrames >= IDLE_FRAMES) {
			message("space.pass");
			endTurn();
		}
		break;
	case kStateDefeated:
		replaceView("TownsOverworld");
		return true;
	case kStateVictorious:
		startEnding();
		break;
	case kStateEnding:
		showEndingLine();
		break;
	default:
		_nextTime = now + FRAME_MILLIS;
		break;
	}
	present();
	return TownsPlayView::tick();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
