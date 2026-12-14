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

#include "wizardry/views/town/sheet.h"
#include "common/algorithm.h"
#include "common/config-manager.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/block_camp_spells.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/camp_spells.h"
#include "wizardry/game/equip.h"
#include "wizardry/ui/battle_screens.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/ui/sheet_screens.h"
#include "wizardry/wizardry.h"
#include "wizardry/views/town/equip.h"
#include "wizardry/views/town/spell_books.h"
#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/views.h"
#include "wizardry/views/werdna_start.h"

namespace Wizardry {
namespace Town {

enum {
	kMsgReturnToLeave = 600,
	kMsgCannotCast = 619,
	kMsgFizzle = 620,
	kMsgCastOnWhom = 621,
	kMsgNow = 623,
	kMsgOk = 624,
	kMsgOops = 625,
	kMsgNotDead = 626,
	kMsgLost = 627,
	kMsgTryKadorto = 628,
	kMsgCastWhatSpell = 629,
	kMsgSpellPrompt = 630,
	kMsgWhat = 631,
	kMsgDone = 632,
	kMsgFirstFavour = 970,   // "1) INCREASE STRENGTH" to "8) UNCURSE AN ITEM"
	kMsgWhichFavour = 978,
	kMsgUseWhich = 633,
	kMsgPowerless = 634,
	kMsgNotEquipped = 635,
	kMsgUnknownItem = 655,
	kMsgMenuCamp = 649,
	kMsgDropWhich = 636,
	kMsgCursed = 637,
	kMsgEquipped = 638,
	kMsgDropped = 639,
	kMsgTradeGold = 640,
	kMsgArrow = 641,
	kMsgBadAmount = 642,
	kMsgTooMuch = 643,
	kMsgTradeItem = 644,
	kMsgFull = 645,
	kMsgTradeCursed = 646,
	kMsgTradeEquipped = 647,
	kMsgTradeWithWhom = 648,
	kMsgMenuTavern = 650,
	kMsgMenuTraining = 651,
	kMsgIdentifyWhat = 920,
	kMsgIdentifyItem = 921,
	kMsgIdentifyLeave = 922,
	kMsgIdentified = 923,
	kMsgNoClue = 924,
	kMsgTouched = 928,
	kMsgOblivionAsk = 2100,   // to 2107, Wizardry IV
	kMsgOblivionKeys = 2110,  // "YN"
	kMsgOblivion = 2120,      // to 2125

	kMaxAmount = 12
};

// Results of "R)EAD/E)QUIP/T)RADE/D)ROP/P)OOL GOLD/I)DENTIFY/l)EAVE"; in camp, for
// the healthy, "S)PELL/U)SE" come before "l)EAVE"
enum {
	kRead, kEquip, kTrade, kDrop, kPoolGold, kIdentify, kLeaveSheet,
	kCastSpell = 100, kUseItem
};

namespace {

class EngineDice : public Dice {
public:
	uint roll(uint count) override {
		return g_engine->getRandomNumber(count - 1);
	}
};

} // End of anonymous namespace

bool SheetView::fullMenu() const {
	// Wizardry IV's camp has one menu for Werdna, however he is
	if (_mode == kFromCamp && _G(rules).isWerdna())
		return true;
	return _mode == kFromCamp && _G(party).rosterEntry(_rosterIndex).status == kStatusOk;
}

void SheetView::sayText(const Common::String &text, State next) {
	_said = text;
	_afterSaid = next;
	_state = kSaid;
	delayFrames(kPauseFrames);
	redraw();
}

void SheetView::castSpell(uint target) {
	Party &party = _G(party);
	const MessageData &messages = _G(messages);
	const int member = party.memberIndexOf(_rosterIndex);
	if (member < 0)
		return;

	EngineDice dice;
	const bool wizardry5 = _G(rules).isBlockMaze();
	const CampSpells::Result result = wizardry5 ?
		BlockCampSpells::cast(party, member, _spell, _blockSpells, target, _G(blockMazeState), dice, _fromItem) :
		CampSpells::cast(party, member, _spell, target, _G(mazeState), dice, _fromItem);
	switch (result) {
	case CampSpells::kNotACampSpell:
		say(kMsgWhat, kMenu);
		break;
	case CampSpells::kNotYet:
		sayText("NOT IN THIS VERSION YET", kMenu);
		break;
	case CampSpells::kTeleport:
		_malor[0] = _malor[1] = _malor[2] = 0;
		_state = kMalor;
		redraw();
		break;
	case CampSpells::kToCastle:
		_state = kMenu;
		if (wizardry5) {
			InMaze::BlockEndingView::backToTown();
			break;
		}
		_G(mazeState).toTown = true;
		g_events->replaceView(&InMaze::MazeView::current(), true);
		break;
	case CampSpells::kLocateBody:
		_input.clear();
		_state = kKandiName;
		redraw();
		break;
	case CampSpells::kBestowFavour:
		_favourTarget = target;
		_favours = BlockCampSpells::favours(party.member(target));
		_state = kFavour;
		redraw();
		break;
	case CampSpells::kShowPosition:
		_report = wizardry5 ? BlockCampSpells::position(messages, _G(blockMazeState)) :
			Maze::position(messages, _G(mazeState));
		_state = kReport;
		redraw();
		break;
	case CampSpells::kFizzled:
		say(kMsgFizzle, kMenu);
		break;
	case CampSpells::kHealed: {
		const Character &c = party.member(target);
		sayText(messages.get(kMsgNow) + Common::String::format("%5d/%4d", c.hp, c.hpMax), kMenu);
		break;
	}
	case CampSpells::kNotDead:
		say(kMsgNotDead, kMenu);
		break;
	case CampSpells::kIsLost:
		say(kMsgLost, kMenu);
		break;
	case CampSpells::kTryKadorto:
		say(kMsgTryKadorto, kMenu);
		break;
	case CampSpells::kRaised:
		say(kMsgOk, kMenu);
		break;
	case CampSpells::kRaiseFailed:
		say(kMsgOops, kMenu);
		break;
	default:
		say(kMsgDone, kMenu);
		break;
	}
}

void SheetView::chooseSpell(int spell) {
	const Character &c = character();
	if (_G(rules).isBlockMaze()) {
		// CAMP 17
		if (!BlockCampSpells::isCampSpell(spell)) {
			say(kMsgWhat, kMenu);
			return;
		}
		if (!_fromItem && !BlockCampSpells::canCast(c, _blockSpells, spell)) {
			say(kMsgCannotCast, kMenu);
			return;
		}
		_spell = spell;
		if (!BlockCampSpells::needsTarget(_spell)) {
			castSpell(0);
			return;
		}
		_state = kSpellTarget;
		redraw();
		return;
	}

	if (!CampSpells::isCampSpell(spell)) {
		say(kMsgWhat, kMenu);
		return;
	}
	if (!Spells::canCast(c, spell)) {
		say(kMsgCannotCast, kMenu);
		return;
	}

	_spell = spell;
	if (!CampSpells::needsTarget(_spell)) {
		castSpell(0);
		return;
	}
	_state = kSpellTarget;
	redraw();
}

void SheetView::useWerdnaItem(uint slot) {
	Character &c = character();
	EngineDice dice;
	const Werdna::ItemUse use = Werdna::useItem(c, slot, _G(items), _G(werdnaGame), dice);

	switch (use.kind) {
	case Werdna::kUseBlackBox:
		Werdna::openBlackBox(c);
		_state = kBlackBox;
		redraw();
		return;
	case Werdna::kUsePages:
		_firstPage = use.message;
		_state = kTextPages;
		redraw();
		return;
	case Werdna::kUseMessage:
		say(use.message, kMenu);
		return;
	default:
		break;
	}

	_spell = use.spell;
	_fromItem = true;
	if (!CampSpells::needsTarget(_spell)) {
		castSpell(0);
		return;
	}
	_state = kSpellTarget;
	redraw();
}

void SheetView::werdnaMalor() {
	enum {
		kMsgRock = 200,
		kMsgBounced = 206
	};
	MazeState &state = _G(mazeState);
	_report.clear();

	switch (Werdna::malor(state, _malor[0], _malor[1], _malor[2], _G(werdnaGame).wallBlown(),
			_G(scenario).levelCount())) {
	case Werdna::kMalorOblivion:
		_state = kOblivionAsk;
		redraw();
		return;
	case Werdna::kMalorRock:
		// CAMP 21: Werdna dies
		_report.push_back(_G(messages).get(kMsgRock));
		_G(party).member(0).status = kStatusDead;
		_malorResult = Maze::kMalorRock;
		break;
	case Werdna::kMalorBounces:
		_report.push_back(_G(messages).get(kMsgBounced));
		_malorResult = Maze::kMalorBounced;
		break;
	default:
		_malorResult = Maze::kMalorMoved;
		break;
	}
	_state = kMalorSaid;
	delayFrames(_report.empty() ? 1 : kPauseFrames * 2);
	redraw();
}

void SheetView::useBlockItem(ItemSlot &slot) {
	enum {
		kSpecialKind = 5
	};
	const Item &item = _G(items)[slot.id];
	if (item.kind != kSpecialKind && !slot.equipped) {
		say(kMsgNotEquipped, kMenu);
		return;
	}

	// CAMP 42, 37: the item a square where the party stands waits for
	EngineDice dice;
	const BlockMazeState &state = _G(blockMazeState);
	BlockMaze level;
	if (level.load(_G(scenario), state.level)) {
		_G(blockLevels).apply(level, state.level);
		const int site = BlockWalk::useSite(level, state);
		if (site >= 0 && level.square(site).a > 0 && slot.id == level.square(site).a) {
			if (!slot.identified) {
				say(kMsgUnknownItem, kMenu);
				return;
			}
			if ((int)dice.roll(100) < item.changeChance)
				slot.id = item.changeTo;
			const BlockMaze::Square &s = level.square(site);
			_G(blockMazeState).setFlag(s.c & 0xff, false);
			_G(blockMazeState).setFlag((s.c >> 8) & 0xff, true);
			_usedAt = site;
			say(kMsgDone, kMenu);
			return;
		}
	}

	if (item.spellPower <= 0 && !slot.identified) {
		say(kMsgUnknownItem, kMenu);
		return;
	}
	if (item.spellPower <= 0 && item.specialPower > 0) {
		say(kMsgPowerless, kMenu);
		return;
	}

	// It may break before the spell comes; it stays as known as it was
	const int spell = item.spellPower;
	if ((int)dice.roll(100) < item.changeChance)
		slot.id = item.changeTo;
	if (spell <= 0) {
		say(kMsgPowerless, kMenu);
		return;
	}
	_fromItem = true;
	chooseSpell(spell);
}

void SheetView::malorDone() {
	Party &party = _G(party);
	_state = kMenu;

	// Wizardry IV: into rock Werdna dies
	if (_G(rules).isWerdna() && _malorResult == Maze::kMalorRock) {
		WerdnaStart::nightmares(false);
		return;
	}

	if (_G(rules).isBlockMaze()) {
		switch (_malorResult) {
		case Maze::kMalorMoved:
		case Maze::kMalorBounced:
			InMaze::BlockMazeView::resume();
			break;
		case Maze::kMalorRock:
			party.disband();
			g_events->replaceView(&views()._townCastle, true);
			break;
		default:
			InMaze::BlockEndingView::backToTown();
			break;
		}
		return;
	}

	switch (_malorResult) {
	case Maze::kMalorMoved:
	case Maze::kMalorBounced:
		// Into the level again, where the party now is
		InMaze::MazeView::enter(&_G(mazeState));
		break;
	case Maze::kMalorRock:
		// Lost: the party is no more
		party.disband();
		g_events->replaceView(&views()._townCastle, true);
		break;
	default:
		// Home, whoever is still alive
		_G(mazeState).toTown = true;
		g_events->replaceView(&InMaze::MazeView::current(), true);
		break;
	}
}

void SheetView::open(uint rosterIndex, Mode mode) {
	SheetView *view = &views()._townSheet;
	view->_rosterIndex = rosterIndex;
	view->_mode = mode;
	view->_state = kMenu;
	view->addView();
}

void SheetView::drawWerdnaCamp(Screens &screens) {
	MazeScreens mazeScreens(screens);

	// CAMP 73 opens its windows over the maze view
	mazeScreens.drawMaze(_G(mazeLevel), _G(mazeState), false, false, 0);
	screens.drawCampHeading();
}

Character &SheetView::character() {
	return _G(party).rosterEntry(_rosterIndex);
}

void SheetView::drawBackground(Screens &screens) {
	// The sheet takes the place of the party
	if (_mode == kFromTraining)
		screens.drawTrainingBackground();
	else if (_mode == kFromCamp && _G(rules).isWerdna())
		drawWerdnaCamp(screens);
	else if (_mode == kFromCamp)
		screens.drawCampBackground(false);
	else
		screens.drawBackground(false);
}

void SheetView::drawTown(Screens &screens) {
	SheetScreens sheetScreens(screens);
	BattleScreens battleScreens(screens);

	const MessageData &messages = _G(messages);
	Common::Array<Common::String> lines;

	sheetScreens.drawSheet(character());

	switch (_state) {
	case kMenu:
		sheetScreens.drawSheetMenu(_mode == kFromTraining ? kMsgMenuTraining :
			(fullMenu() ? kMsgMenuCamp : kMsgMenuTavern), _menu);
		break;

	case kSpellName: {
		lines.push_back(messages.get(kMsgCastWhatSpell));
		lines.push_back(messages.get(kMsgReturnToLeave));
		const Common::String input = messages.get(kMsgSpellPrompt) + _input;
		sheetScreens.drawSheetPopup(lines, &input);
		break;
	}

	case kSpellPick:
		battleScreens.drawSpellPick(character(), _matches,
			BattleScreens::kMsgSpellPickTitle, BattleScreens::kMsgSpellPickLeave, _pickPage);
		break;

	case kKandiName:
		sheetScreens.drawKandiName(sheetScreens.withCursor(_input));
		break;

	case kFavour:
		for (uint i = 0; i < _favours.size(); ++i)
			lines.push_back(messages.get(kMsgFirstFavour + _favours[i] - 1));
		lines.push_back("");
		lines.push_back(messages.get(kMsgWhichFavour));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kReport:
		sheetScreens.drawReport(_report);
		break;

	case kSpellTarget:
		screens.drawParty();
		lines.push_back("");
		lines.push_back(messages.get(kMsgCastOnWhom));
		lines.push_back(messages.get(kMsgReturnToLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kMalor:
		sheetScreens.drawMalor(_malor[0], _malor[1], _malor[2], _menu);
		break;

	case kMalorSaid:
		if (!_report.empty())
			sheetScreens.drawSheetPopup(_report, nullptr);
		break;

	case kIdentifyWhich:
		lines.push_back(messages.get(kMsgIdentifyWhat));
		lines.push_back(messages.get(kMsgIdentifyItem));
		lines.push_back(messages.get(kMsgIdentifyLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kUseWhich:
		lines.push_back(messages.get(kMsgUseWhich));
		lines.push_back(messages.get(kMsgReturnToLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kBlackBox:
		sheetScreens.drawBlackBox(character(), _G(werdnaGame));
		break;

	case kTextPages:
		sheetScreens.drawTextPages(_firstPage);
		break;

	case kOblivionAsk:
		sheetScreens.drawTextPages(kMsgOblivionAsk, 5, 10);
		break;

	case kOblivion:
		sheetScreens.drawTextPages(kMsgOblivion, 5, 10);
		break;

	case kDropWhich:
		lines.push_back(messages.get(kMsgDropWhich));
		lines.push_back(messages.get(kMsgReturnToLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kTradeWho:
		// The party shows again while one of it is chosen
		screens.drawParty();
		lines.push_back("");
		lines.push_back(messages.get(kMsgTradeWithWhom));
		lines.push_back(messages.get(kMsgReturnToLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kTradeGold: {
		lines.push_back(messages.get(kMsgTradeGold));
		lines.push_back(messages.get(kMsgReturnToLeave));
		const Common::String input = messages.get(kMsgArrow) + _input;
		sheetScreens.drawSheetPopup(lines, &input);
		break;
	}

	case kTradeItem:
		lines.push_back(messages.get(kMsgTradeItem));
		lines.push_back(messages.get(kMsgReturnToLeave));
		sheetScreens.drawSheetPopup(lines, nullptr);
		break;

	case kSaid:
		sheetScreens.drawSheetNotice(_said);
		break;
	}
}

void SheetView::say(uint message, State next) {
	_said = _G(messages).get(message);
	_afterSaid = next;
	_state = kSaid;
	delayFrames(kPauseFrames);
	redraw();
}

void SheetView::timeout() {
	if (_state == kMalorSaid) {
		malorDone();
		return;
	}

	if (_state == kSaid) {
		_state = _afterSaid;
		redraw();

		// CAMP 37: out of the camp, and the square's specials go on
		if (_usedAt >= 0) {
			const int site = _usedAt;
			_usedAt = -1;
			InMaze::BlockMazeView::resume(site);
			return;
		}

		// A curse that took hold puts the item on
		if (_equipAfter) {
			_equipAfter = false;
			EquipView::open(_rosterIndex);
		}
	} else {
		TownView::timeout();
	}
}

void SheetView::choose(int result, uint16 ascii) {
	Party &party = _G(party);

	switch (_state) {
	case kMenu:
		if (!chooseMenu(result))
			return;
		break;

	case kSpellName:
		if (!chooseSpellName(ascii))
			return;
		break;

	case kSpellPick: {
		if (ascii == kKeyReturn) {
			_state = kMenu;
			break;
		}
		if (ascii == ' ' && _matches.size() > BattleScreens::kSpellPickPage) {
			const uint pages = (_matches.size() + BattleScreens::kSpellPickPage - 1) / BattleScreens::kSpellPickPage;
			_pickPage = (_pickPage + 1) % pages;
			break;
		}
		const int which = _pickPage * BattleScreens::kSpellPickPage + ascii - 'A';
		if (ascii < 'A' || ascii >= 'A' + BattleScreens::kSpellPickPage || which >= (int)_matches.size()) {
			rejectKey();
			return;
		}
		chooseSpell(_matches[which]);
		return;
	}

	case kKandiName:
		if (!chooseKandiName(ascii))
			return;
		break;

	case kFavour: {
		// CAMP 22: only a favour of the menu is taken
		const int favour = ascii - '0';
		if (Common::find(_favours.begin(), _favours.end(), favour) == _favours.end())
			return;
		EngineDice dice;
		Character &target = party.member(_favourTarget);
		BlockCampSpells::bestow(target, favour, dice);
		Equip::recalcWizardry5(target, _G(items));
		_state = kMenu;
		break;
	}

	case kReport:
		if (ascii != kKeyReturn)
			return;
		_state = kMenu;
		break;

	case kSpellTarget:
		if (ascii == kKeyReturn || ascii == '0') {
			say(kMsgOops - 3, kMenu);     // "OOPS"
			return;
		}
		if (ascii < '1' || ascii > '0' + (int)party.size()) {
			rejectKey();
			return;
		}
		castSpell(ascii - '1');
		return;

	case kMalor:
		if (!chooseMalor(result))
			return;
		break;

	case kIdentifyWhich:
		if (!chooseIdentifyWhich(ascii))
			return;
		break;

	case kUseWhich:
		if (!chooseUseWhich(ascii))
			return;
		break;

	case kDropWhich:
		if (!chooseDropWhich(ascii))
			return;
		break;

	case kBlackBox:
		if (!chooseBlackBox(ascii))
			return;
		break;

	case kTextPages:
		_state = kMenu;
		break;

	case kOblivionAsk:
		if (!chooseOblivionAsk(ascii))
			return;
		break;

	case kOblivion:
		// To the P)LAY menu
		_state = kMenu;
		g_events->replaceView(&views()._werdnaStart, true);
		return;

	case kTradeWho:
		if (!chooseTradeWho(ascii))
			return;
		break;

	case kTradeGold:
		if (!chooseTradeGold(ascii))
			return;
		break;

	case kTradeItem:
		if (!chooseTradeItem(ascii))
			return;
		break;

	default:
		return;
	}

	redraw();
}

bool SheetView::chooseMenu(int result) {
	Party &party = _G(party);
	Character &c = character();

	if (_mode == kFromTraining) {
		// "R)EAD/l)EAVE"
		if (result == 0)
			SpellBooks::open(_rosterIndex, true);
		else if (result == 1)
			close();
		return false;
	}

	// Without I)DENTIFY in the tavern's menu the later choices move up
	if (!fullMenu() && result >= kIdentify && !_G(rules).tavernIdentifies)
		++result;

	if (_G(rules).isWerdna() && _mode == kFromCamp) {
		// CAMP 73: "R)EAD/E)QUIP/D)ROP/S)PELL/U)SE/l)EAVE"
		static const int WERDNA_MENU[] = { kRead, kEquip, kDrop, kCastSpell, kUseItem, kLeaveSheet };
		if (result < 0 || result >= (int)ARRAYSIZE(WERDNA_MENU))
			return false;
		result = WERDNA_MENU[result];
	} else if (fullMenu() && result >= kLeaveSheet) {
		// With the long menu, casting and using come before leaving
		result = (result == kLeaveSheet) ? kCastSpell : (result == kLeaveSheet + 1 ? kUseItem : kLeaveSheet);
	}

	switch (result) {
	case kCastSpell:
		_input.clear();
		_fromItem = false;
		_state = kSpellName;
		break;
	case kUseItem:
		if (c.itemCount == 0)
			return false;
		_state = kUseWhich;
		break;
	case kRead:
		SpellBooks::open(_rosterIndex, false);
		return false;
	case kEquip:
		if (c.itemCount > 0)
			EquipView::open(_rosterIndex);
		return false;
	case kIdentify:
		// Only bishops can, and only with something to look at
		if (c.classType != kClassBishop || c.itemCount == 0)
			return false;
		_state = kIdentifyWhich;
		break;
	case kTrade:
		// There must be someone else to trade with
		if (party.size() < 2)
			return false;
		_state = kTradeWho;
		break;
	case kDrop:
		if (c.itemCount == 0)
			return false;
		_state = kDropWhich;
		break;
	case kPoolGold: {
		const int member = party.memberIndexOf(_rosterIndex);
		if (member >= 0)
			party.poolGold(member);
		break;
	}
	case kLeaveSheet:
		close();
		return false;
	default:
		rejectKey();
		return false;
	}
	return true;
}

bool SheetView::chooseSpellName(uint16 ascii) {
	Character &c = character();

	if (ascii == kKeyBackspace) {
		if (!_input.empty())
			_input.deleteLastChar();
		else
			rejectKey();
		return true;
	}
	if (ascii == kKeyEscape) {
		_input.clear();
		return true;
	}
	if ((ascii == '?' || ascii == ' ') && ConfMan.getBool("spell_picker") &&
			!_G(rules).isBlockMaze()) {
		// Every spell the caster can cast now that works in camp
		_matches.clear();
		const Common::Array<int> all = Spells::castable(c);
		for (uint i = 0; i < all.size(); ++i) {
			if (CampSpells::isCampSpell(all[i]))
				_matches.push_back(all[i]);
		}
		if (_matches.empty()) {
			rejectKey();
			return true;
		}
		_input.clear();
		_pickPage = 0;
		_state = kSpellPick;
		return true;
	}
	if (ascii != kKeyReturn) {
		if (ascii >= 'A' && ascii <= 'Z' && _input.size() < 15)
			_input += (char)ascii;
		else
			rejectKey();
		return true;
	}
	if (_input.empty()) {
		_state = kMenu;
		return true;
	}

	// Wizardry V (CAMP 12): the name, or the only one it begins
	if (_G(rules).isBlockMaze()) {
		_blockSpells.load(_G(scenario));
		chooseSpell(_blockSpells.find(_G(messages), _input));
		return false;
	}

	// The first spell the name fits that works in camp; with none, "WHAT?"
	if (_G(rules).spellByFirstFit) {
		const Common::Array<int> fits = Spells::findJapanese(_G(messages), _input);
		for (uint i = 0; i < fits.size(); ++i) {
			if (CampSpells::isCampSpell(fits[i])) {
				chooseSpell(fits[i]);
				return false;
			}
		}
		say(kMsgWhat, kMenu);
		return false;
	}

	// When several known spells begin alike, a list to pick from
	const Common::Array<int> found = Spells::find(_G(messages), c, _input);
	if (found.size() > 1) {
		_matches = found;
		_pickPage = 0;
		_state = kSpellPick;
		return true;
	}
	if (found.empty()) {
		say(kMsgWhat, kMenu);
		return false;
	}
	chooseSpell(found[0]);
	return false;
}

bool SheetView::chooseKandiName(uint16 ascii) {
	Party &party = _G(party);

	if (ascii == kKeyBackspace) {
		if (!_input.empty())
			_input.deleteLastChar();
		else
			rejectKey();
		return true;
	}
	if (ascii != kKeyReturn) {
		if (ascii >= ' ' && ascii < 127 && _input.size() < 15)
			_input += (char)ascii;
		else
			rejectKey();
		return true;
	}
	// No name: the casting is spent all the same
	if (_input.empty()) {
		_state = kMenu;
		return true;
	}
	if (_G(rules).isBlockMaze())
		_report = BlockCampSpells::locateBody(_G(messages), party, _G(scenario), _G(blockMazeState), _input);
	else
		_report = Maze::locateBody(_G(messages), party, _input);
	_state = kReport;
	return true;
}

bool SheetView::chooseMalor(int result) {
	Party &party = _G(party);

	// "E)AST/W)EST/N)ORTH/S)OUTH/U)P/D)OWN/T)ELEPORT/Q)UIT"
	enum {
		kTeleportNow = 6,
		kQuit = 7
	};
	if (result >= 0 && result < kTeleportNow) {
		_malor[result / 2] += (result % 2) ? -1 : 1;
		return true;
	}
	if (result == kQuit) {
		_state = kMenu;
		return true;
	}
	if (result != kTeleportNow) {
		rejectKey();
		return false;
	}

	if (_G(rules).isWerdna()) {
		werdnaMalor();
		return false;
	}

	EngineDice dice;
	_report.clear();
	if (_G(rules).isBlockMaze())
		_malorResult = BlockCampSpells::malor(_G(messages), party, _G(scenario), _G(blockMazeState),
			_malor[0], _malor[1], _malor[2], dice, _report);
	else
		_malorResult = Maze::malor(_G(messages), party, _G(mazeState), _malor[0], _malor[1], _malor[2], dice,
			_report);
	_state = kMalorSaid;
	delayFrames(_report.empty() ? 1 : kPauseFrames * 2);
	return true;
}

bool SheetView::chooseIdentifyWhich(uint16 ascii) {
	Character &c = character();

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kMenu;
		return true;
	}
	if (ascii < '1' || ascii > '0' + c.itemCount) {
		rejectKey();
		return false;
	}

	EngineDice dice;
	bool cursed = false;
	const Equip::IdentifyResult identified = (_G(rules).isBlockMaze()) ?
		Equip::identifyWizardry5(c, ascii - '1', _G(items), dice, cursed) :
		Equip::identify(c, ascii - '1', _G(items), dice, cursed);
	switch (identified) {
	case Equip::kAlreadyKnown:
		_state = kMenu;
		break;
	case Equip::kIdentified:
		_equipAfter = cursed;
		say(kMsgIdentified, kMenu);
		return false;
	case Equip::kNoClue:
		_equipAfter = cursed;
		say(kMsgNoClue, kMenu);
		return false;
	case Equip::kTouched:
		_equipAfter = cursed;
		say(kMsgTouched, kMenu);
		return false;
	}
	return true;
}

bool SheetView::chooseUseWhich(uint16 ascii) {
	Character &c = character();

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kMenu;
		return true;
	}
	if (ascii < '1' || ascii > '0' + c.itemCount) {
		rejectKey();
		return false;
	}

	if (_G(rules).isWerdna()) {
		useWerdnaItem(ascii - '1');
		return false;
	}

	// It must hold a spell, and be equipped unless it is special
	ItemSlot &slot = c.items[ascii - '1'];
	if (slot.id < 0 || slot.id >= (int)_G(items).size())
		return false;
	const Item &item = _G(items)[slot.id];
	if (_G(rules).isBlockMaze()) {
		useBlockItem(slot);
		return false;
	}
	if (item.spellPower <= 0) {
		say(kMsgPowerless, kMenu);
		return false;
	}
	if (item.kind != 5 && !slot.equipped) {
		say(kMsgNotEquipped, kMenu);
		return false;
	}

	// It may break first; then its spell is cast
	EngineDice dice;
	_spell = item.spellPower;
	if ((int)dice.roll(100) < item.changeChance)
		slot.id = item.changeTo;
	_fromItem = true;
	if (!CampSpells::needsTarget(_spell)) {
		castSpell(0);
		return false;
	}
	_state = kSpellTarget;
	return true;
}

bool SheetView::chooseDropWhich(uint16 ascii) {
	Character &c = character();

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kMenu;
		return true;
	}
	if (ascii < '1' || ascii > '0' + c.itemCount) {
		rejectKey();
		return false;
	}

	{
		const int id = c.items[ascii - '1'].id;
		switch (Party::dropItem(c, ascii - '1')) {
		case Party::kTradeCursed:
			say(kMsgCursed, kMenu);
			return false;
		case Party::kTradeEquipped:
			say(kMsgEquipped, kMenu);
			return false;
		default:
			if (_G(rules).isWerdna())
				Werdna::itemDropped(id, _G(mazeState), _G(werdnaGame));
			say(kMsgDropped, kMenu);
			return false;
		}
	}
}

bool SheetView::chooseBlackBox(uint16 ascii) {
	Character &c = character();

	// CAMP 61: 1-8 puts in, A-S takes out, RETURN closes
	if (ascii == kKeyReturn) {
		Werdna::closeBlackBox(c);
		_state = kMenu;
		return true;
	}
	if (ascii >= '1' && ascii < '1' + Werdna::kBoxSlots) {
		if (!Werdna::putInBox(c, ascii - '1', _G(werdnaGame)))
			return false;
		return true;
	}
	if (ascii >= 'A' && ascii < 'A' + WerdnaSaveGame::kBoxPlaces) {
		if (!Werdna::takeFromBox(c, ascii - 'A' + 1, _G(werdnaGame)))
			return false;
		return true;
	}
	return false;
}

bool SheetView::chooseOblivionAsk(uint16 ascii) {
	// "YN"
	const Common::String &keys = _G(messages).get(kMsgOblivionKeys);
	if (keys.size() >= 2 && ascii == (byte)keys[1]) {
		_state = kMenu;
		InMaze::MazeView::enter(&_G(mazeState));
		return false;
	}
	if (keys.empty() || ascii != (byte)keys[0])
		return false;
	WerdnaSaveFile file;
	file.open();
	if (!file.wipeGames())
		warning("Could not write the Wizardry IV save games");
	_state = kOblivion;
	return true;
}

bool SheetView::chooseTradeWho(uint16 ascii) {
	Party &party = _G(party);

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kMenu;
		return true;
	}
	if (ascii < '1' || ascii > '0' + (int)party.size()) {
		rejectKey();
		return false;
	}
	// Not with oneself
	const uint member = ascii - '1';
	if ((int)member == party.memberIndexOf(_rosterIndex))
		return false;

	_receiver = member;
	_input.clear();
	_state = kTradeGold;
	return true;
}

bool SheetView::chooseTradeGold(uint16 ascii) {
	Party &party = _G(party);
	Character &c = character();

	if (ascii == kKeyBackspace) {
		if (!_input.empty())
			_input.deleteLastChar();
		else
			rejectKey();
		return true;
	}
	if (ascii == kKeyEscape) {
		_input.clear();
		return true;
	}
	if (ascii != kKeyReturn) {
		if (ascii >= ' ' && ascii < 127 && _input.size() < kMaxAmount)
			_input += (char)ascii;
		else
			rejectKey();
		return true;
	}

	// Nothing typed: no gold, on to the items
	switch (Party::giveGold(c, party.member(_receiver), _input)) {
	case Party::kTradeBadAmount:
		say(kMsgBadAmount, kMenu);
		return false;
	case Party::kTradeTooMuch:
		say(kMsgTooMuch, kMenu);
		return false;
	default:
		break;
	}
	_state = kTradeItem;
	return true;
}

bool SheetView::chooseTradeItem(uint16 ascii) {
	Party &party = _G(party);
	Character &c = character();

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kMenu;
		return true;
	}
	if (ascii < '1' || ascii > '0' + c.itemCount) {
		rejectKey();
		return false;
	}

	switch (Party::giveItem(c, party.member(_receiver), ascii - '1')) {
	case Party::kTradeFull:
		say(kMsgFull, kMenu);
		return false;
	case Party::kTradeCursed:
		say(kMsgTradeCursed, kMenu);
		return false;
	case Party::kTradeEquipped:
		say(kMsgTradeEquipped, kMenu);
		return false;
	default:
		break;
	}
	// The next item is asked for until RETURN
	return true;
}

} // End of namespace Town
} // End of namespace Wizardry
