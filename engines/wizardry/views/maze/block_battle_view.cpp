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

#include "wizardry/views/maze/block_battle_view.h"
#include "common/config-manager.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/treasure.h"
#include "wizardry/ui/battle_screens.h"
#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgSlaughtered = 510,
	kMsgLeaveCemetery = 511,
	kMsgEachGetsExperience = 926,   // then the number and 927
	kMsgExperience = 927,
	kMsgEachGetsGold = 827,
	kMsgGold = 828,
	kMsgFriendly = 1000,
	kMsgFightOrLeave = 1001,
	kMsgFightKey = 1002,
	kMsgLeaveKey = 1003,
	kMsgExhausted = 1015,
	kMsgUnknownSpell = 1016,
	kMsgSpellOnPerson = 1017,  // '#' stands for the party's size
	kMsgSpellOnGroup = 1018,
	kMsgItemOnPerson = 1011,
	kMsgItemOnGroup = 1012,
	kMsgUseWhich = 1013,
	kMsgUseLeave = 1014,
	kItemSpecial = 5,
	kMsgSpellName = 1019,
	kMsgDispelWhich = 1028,
	kMsgPartySurprises = 1020,
	kMsgMonstersSurprise = 1021,
	kMsgOptFight = 1022,       // "f)IGHT/"
	kMsgOptDispel = 1023,
	kMsgOptSpell = 1024,
	kMsgOptRest = 1025,        // "U)SE ITEM/p)ARRY/R)UN/T)AKE BACK"
	kMsgFightWhich = 1030,     // '$' stands for the last group
	kMsgPressToFight = 1035,
	kMsgTakeBackOrders = 1036,
	kMsgTakeBackKey = 1037,
	kMsgOptHide = 1038,
	kMsgOptAmbush = 1040,
	kMsgAmbushWhich = 1042,
	kMsgChestWho = 800,        // '#' the party's size, '^' the deed
	kMsgChestLeave = 801,
	kMsgChestInspect = 816,
	kMsgChestCalfo = 818,
	kMsgChestDisarm = 822,
	kMsgChestTrap = 823,
	kMsgChestOpen = 824,
	kMsgChest = 825,
	kMsgChestOptions = 826     // "O)PEN/I)NSPECT/C)ALFO/D)ISARM/L)EAVE ALONE"
};

enum {
	kEndingRows = 4,   // the lines of the message window
	kChestPicture = 2,
	kTrapNameLength = 80
};

static Common::String fillIn(const Common::String &message, char mark, const Common::String &text) {
	Common::String result;
	for (uint i = 0; i < message.size(); ++i) {
		if (message[i] == mark)
			result += text;
		else
			result += message[i];
	}
	return result;
}

static bool isKey(uint16 ascii, uint message) {
	const Common::String &key = _G(messages).get(message);
	return !key.empty() && ascii == (byte)key[0];
}

void BlockBattleView::start(int monsterId, int roomKind) {
	BlockBattleView *view = &views()._blockBattle;

	view->_battle.reset();
	view->_spells.load(_G(scenario));
	view->_battle.reset(new BlockBattle(_G(party), _G(monsters), view->_spells, _G(messages)));
	view->_battle->begin(monsterId, roomKind, _G(blockMazeState));

	view->_pictureMonster = -1;
	view->loadPicture();

	view->addView();
	if (view->_battle->isFriendly()) {
		view->_state = kFriendly;
		view->redraw();
	} else {
		view->nextRound();
	}
}

void BlockBattleView::nextRound() {
	_battle->prepareRound();
	if (_battle->outcome() != BlockBattle::kUndecided) {
		finish();
		return;
	}

	// CUTIL 1 and 48
	_lines.clear();
	_battle->advanceGroups(_lines);
	loadPicture();
	if (!_lines.empty()) {
		_line = 0;
		_state = kAdvance;
		delayFrames(lineFrames());
		redraw();
		return;
	}
	beginOrders();
}

void BlockBattleView::beginOrders() {
	if (_battle->surprise() != BlockBattle::kNoSurprise) {
		_state = kAnnounce;
		delayFrames(kPauseFrames);
		redraw();
		return;
	}

	_battle->startOrders();
	askMember(0);
}

void BlockBattleView::loadPicture() {
	// A group copying a member has that member's class picture
	int picture = -1;
	if (_battle->group(1).alive > 0)
		picture = _battle->picture(1);
	else if (_battle->firstMonster() >= 0 && _battle->firstMonster() < (int)_G(monsters).size())
		picture = _G(monsters)[_battle->firstMonster()].pictureId;
	if (picture == _pictureMonster)
		return;
	_pictureMonster = picture;
	_picture = TileImage();
	if (picture >= 0)
		_G(pictures).load(picture & 0xff, _picture);
}

void BlockBattleView::askMember(uint member) {
	const Party &party = _G(party);
	const MessageData &messages = _G(messages);

	while (member < party.size() && !_battle->canOrder(member))
		++member;

	if (member >= party.size()) {
		// With nobody to order, as when surprised, the round just runs
		bool anyone = false;
		for (uint i = 0; i < party.size(); ++i)
			anyone |= _battle->canOrder(i);
		if (!anyone) {
			playRound();
			return;
		}
		_state = kConfirm;
		redraw();
		return;
	}

	// CUTIL 2
	_member = member;
	_mayCast = _battle->mayCast(member);
	_options.clear();
	if (_battle->mayFight(member))
		_options += messages.get(kMsgOptFight);
	if (_battle->mayDispel(member))
		_options += messages.get(kMsgOptDispel);
	if (_battle->mayHide(member))
		_options += messages.get(_battle->isHidden(member) ? kMsgOptAmbush : kMsgOptHide);
	if (_mayCast)
		_options += messages.get(kMsgOptSpell);
	_options += messages.get(kMsgOptRest);

	_state = kOptions;
	redraw();
}

void BlockBattleView::fightOrder(bool ambush) {
	// CUTIL 5: with only one group in reach there is nothing to ask
	_ambush = ambush;
	_spellTarget = false;
	_dispelTarget = false;
	_reachable = _battle->reachableGroups(_member);
	if (_reachable == 1) {
		_battle->orderFight(_member, 1);
		askMember(_member + 1);
		return;
	}
	_state = kWhichGroup;
	redraw();
}

void BlockBattleView::dispelOrder() {
	_ambush = false;
	_spellTarget = false;
	_dispelTarget = true;
	_reachable = _battle->spellGroups();
	if (_reachable == 1) {
		_battle->orderDispel(_member, 1);
		askMember(_member + 1);
		return;
	}
	_state = kWhichGroup;
	redraw();
}

void BlockBattleView::spellOrder() {
	// CUTIL 19: a name begun is finished when only one spell fits
	_spell = _spells.find(_G(messages), _input);
	if (_spell != BlockSpells::kNone)
		_input = BlockSpells::name(_G(messages), _spell);

	switch (_battle->checkSpell(_member, _spell)) {
	case BlockBattle::kExhausted:
		_refusal = kMsgExhausted;
		_state = kSpellRefused;
		redraw();
		return;
	case BlockBattle::kUnknownSpell:
		_refusal = kMsgUnknownSpell;
		_state = kSpellRefused;
		redraw();
		return;
	default:
		break;
	}
	spellTarget();
}

void BlockBattleView::spellTarget() {
	switch (_spells.target(_spell)) {
	case BlockSpells::kTargetPerson:
		_state = kSpellPerson;
		redraw();
		return;

	case BlockSpells::kTargetGroup:
		_spellTarget = true;
		_dispelTarget = false;
		_reachable = _battle->spellGroups();
		if (_reachable > 1) {
			_state = kWhichGroup;
			redraw();
			return;
		}
		orderCast(1);
		break;

	default:
		orderCast(-1);
		break;
	}
	askMember(_member + 1);
}

void BlockBattleView::orderCast(int target) {
	if (_fromItem) {
		const Character &c = _G(party).member(_member);
		_battle->orderItem(_member, _itemSlot, _G(items)[c.items[_itemSlot].id], target);
	} else {
		_battle->orderSpell(_member, _spell, target);
	}
}

Common::Array<uint> BlockBattleView::usableItems() {
	Character &c = _G(party).member(_member);
	for (int i = c.itemCount - 1; i >= 0; --i) {
		if (c.items[i].id == 0)
			c.removeItem(i);
	}

	Common::Array<uint> usable;
	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		if (slot.id <= 0 || slot.id >= (int)_G(items).size())
			continue;
		const Item &item = _G(items)[slot.id];
		if (item.spellPower > 0 && (item.kind == kItemSpecial || slot.equipped))
			usable.push_back(i);
	}
	return usable;
}

void BlockBattleView::playRound() {
	_battle->endOrders();
	_partyBefore = _G(party);
	_lines.clear();
	_battle->runRound(_lines);
	_line = 0;
	tellRound();
}

void BlockBattleView::tellRound() {
	if (_lines.empty()) {
		toldRound();
		return;
	}
	_state = kTelling;
	delayFrames(lineFrames());
	redraw();
}

void BlockBattleView::toldRound() {
	if (_battle->boonPending()) {
		_state = kBoon;
		redraw();
	} else {
		nextRound();
	}
}

uint BlockBattleView::lineFrames() const {
	return MAX<uint>(1, kPauseFrames * _G(messageDelay) / 20);
}

void BlockBattleView::finish() {
	const MessageData &messages = _G(messages);
	_ending.clear();
	_wiped = false;
	_page = 0;
	_reward = nullptr;
	_chestFirst = false;
	_chestShown = false;

	switch (_battle->outcome()) {
	case BlockBattle::kVictory:
		victory();
		break;

	case BlockBattle::kDefeat:
		_wiped = true;
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		break;

	case BlockBattle::kTeleported:
		teleported();
		close();
		return;

	case BlockBattle::kRecalled:
		BlockEndingView::backToTown();
		return;

	default:
		_battle->awardExperience();
		ranAway();
		close();
		return;
	}

	_state = kOver;
	redraw();
}

void BlockBattleView::ranAway() {
	BlockMazeState &state = _G(blockMazeState);
	state.x = state.previousX;
	state.y = state.previousY;
	state.level = state.previousLevel;
}

void BlockBattleView::teleported() {
	BlockMazeState &state = _G(blockMazeState);
	BlockMaze level;
	if (!level.load(_G(scenario), state.level))
		return;
	uint block = 0;
	int x = 0, y = 0;
	_battle->teleportPlace(block, x, y);
	state.x = level.blockX(block) + x;
	state.y = level.blockY(block) + y;
}

void BlockBattleView::placeAt(uint block, int x, int y) {
	BlockMazeState &state = _G(blockMazeState);
	BlockMaze level;
	if (!level.load(_G(scenario), state.level))
		return;
	state.x = level.blockX(block) + x;
	state.y = level.blockY(block) + y;
}

void BlockBattleView::victory() {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	// REWARDS 75 and 79: with nobody standing, it is the party's end
	bool standing = false;
	for (uint i = 0; i < party.size(); ++i)
		standing |= party.member(i).status < kStatusParalysed;
	if (!standing) {
		_wiped = true;
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		return;
	}

	const int64 experience = _battle->awardExperience();
	const Common::Array<uint> people = _battle->peopleBeaten();
	for (uint i = 0; i < people.size(); ++i)
		_G(blockLevels).killPerson(_G(scenario), people[i]);
	_ending.push_back(messages.get(kMsgEachGetsExperience) +
		Common::String::format("%lld", (long long)experience) + messages.get(kMsgExperience));

	// REWARDS 34: the treasure once the experience is read, after the
	// chest if there is one
	_reward = nullptr;
	_chestFirst = false;
	const int table = _battle->rewardTable(_goldFactor);
	if (table >= 0 && table < (int)_G(rewards).size()) {
		_reward = &_G(rewards)[table];
		if (_reward->hasChest) {
			_chest.reset(new BlockChest(party, messages));
			_chest->begin(_reward->traps, _G(blockMazeState));
			_notes.clear();
			_notes.resize(party.size());
			_notesShown = false;
			_chestFirst = true;
		}
	}
}

void BlockBattleView::chestDeed(uint member) {
	_chestMember = member;
	_lines.clear();
	switch (_deed) {
	case BlockChest::kOpen:
		_chestResult = _chest->open(member, _lines);
		break;
	case BlockChest::kInspect:
	case BlockChest::kCalfo:
		_chestResult = _deed == BlockChest::kInspect ?
			_chest->inspect(member, _lines) : _chest->calfo(member, _lines);
		if (!_chest->lastTold().empty() && member < _notes.size())
			_notes[member] = _chest->lastTold();
		break;
	default:
		_chestResult = _chest->disarm(member, _input, _lines);
		break;
	}

	if (_lines.empty()) {
		chestDone();
		return;
	}
	_line = 0;
	_state = kChestTell;
	delayFrames(kPauseFrames);
	redraw();
}

void BlockBattleView::chestDone() {
	uint block = 0;
	int x = 0, y = 0;
	if (_chest->teleported(block, x, y))
		placeAt(block, x, y);

	switch (_chestResult) {
	case BlockChest::kAgain:
		_state = kChest;
		redraw();
		break;
	case BlockChest::kTreasure:
		handOut();
		break;
	default:
		if (_chest->alarm()) {
			BlockMazeView::alarm();
			close();
		} else {
			_reward = nullptr;
			handOut();
		}
		break;
	}
}

void BlockBattleView::handOut() {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);
	_ending.clear();
	_page = 0;
	_state = kOver;

	// REWARDS 34: with nobody up after the chest, it is the party's end
	bool standing = false;
	for (uint i = 0; i < party.size(); ++i)
		standing |= party.member(i).status < kStatusParalysed;
	if (!standing) {
		_wiped = true;
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		redraw();
		return;
	}

	if (_reward) {
		MazeState unused;
		Common::Array<Common::String> found;
		const int64 gold = Treasure::collect(party, *_reward, _G(items), _goldFactor, unused,
			messages, found);
		for (uint i = 0; i < found.size(); ++i)
			_ending.push_back(found[i]);
		_ending.push_back(messages.get(kMsgEachGetsGold) +
			Common::String::format("%lld", (long long)gold) + messages.get(kMsgGold));
		_reward = nullptr;
	}
	if (_ending.empty())
		close();
	else
		redraw();
}

void BlockBattleView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void BlockBattleView::drawTown(Screens &screens) {
	BattleScreens battleScreens(screens);

	const MessageData &messages = _G(messages);

	const TileImage &picture = _chestShown ? _chestPicture : _picture;
	battleScreens.drawBlockBattle(*_battle, picture.empty() ? nullptr : &picture);
	TextWindow window = battleScreens.battleWindow();

	switch (_state) {
	case kFriendly:
		window.printCenteredLine(messages.get(kMsgFriendly));
		window.printCenteredLine(messages.get(MonsterList::nameMessage(_battle->group(1).monsterId, true, true)));
		window.newLine();
		window.printCenteredLine(messages.get(kMsgFightOrLeave));
		break;

	case kAnnounce:
		window.printCenteredLine(messages.get(_battle->surprise() == BlockBattle::kPartySurprises ?
			kMsgPartySurprises : kMsgMonstersSurprise));
		break;

	case kAdvance:
		if (_line < _lines.size())
			window.printCenteredLine(_lines[_line][0]);
		break;

	case kOptions:
		battleScreens.drawBattleOptions(_G(party).member(_member), _options, _menu);
		break;

	case kWhichGroup: {
		uint message = _ambush ? kMsgAmbushWhich : kMsgFightWhich;
		if (_spellTarget)
			message = _fromItem ? kMsgItemOnGroup : kMsgSpellOnGroup;
		else if (_dispelTarget)
			message = kMsgDispelWhich;
		window.PRINTSTR(fillIn(messages.get(message), '$', Common::String::format("%d", _reachable)));
		break;
	}

	case kSpellName:
		window.PRINTSTR(messages.get(kMsgSpellName) + _input);
		break;

	case kSpellRefused:
		window.printCenteredLine(messages.get(_refusal));
		break;

	case kSpellPerson:
		window.PRINTSTR(fillIn(messages.get(_fromItem ? kMsgItemOnPerson : kMsgSpellOnPerson), '#',
			Common::String::format("%d", _G(party).size())));
		break;

	case kUseWhich:
		window.printCenteredLine(messages.get(kMsgUseWhich));
		window.printCenteredLine(messages.get(kMsgUseLeave));
		battleScreens.drawUsableItems(_G(party).member(_member), usableItems());
		break;

	case kConfirm:
		window.printCenteredLine(messages.get(kMsgPressToFight));
		window.printCenteredLine(messages.get(kMsgTakeBackOrders));
		break;

	case kTelling:
		if (_line < _lines.size())
			BattleScreens::printLines(window, _lines[_line]);
		break;

	case kBoon:
		battleScreens.drawBoons(_battle->boons());
		break;

	case kOver:
		for (uint i = _page * kEndingRows; i < _ending.size() && i < (_page + 1) * kEndingRows; ++i)
			window.printCenteredLine(_ending[i]);
		break;

	case kChest:
		window.printCenteredLine(messages.get(kMsgChest));
		window.newLine();
		window.PRINTSTR(messages.get(kMsgChestOptions));
		if (_notesShown && ConfMan.getBool("chest_notes"))
			battleScreens.drawChestNotes(11, _notes);
		break;

	case kChestWho: {
		static const uint kDeeds[4] = { kMsgChestOpen, kMsgChestInspect, kMsgChestCalfo, kMsgChestDisarm };
		const Common::String who = fillIn(messages.get(kMsgChestWho), '#',
			Common::String::format("%d", _G(party).size()));
		window.MVCURSOR(0, 2);
		window.printCenteredLine(fillIn(who, '^', messages.get(kDeeds[_deed])));
		window.printCenteredLine(messages.get(kMsgChestLeave));
		break;
	}

	case kTrapName:
		window.PRINTSTR(12, 2, messages.get(kMsgChestTrap) + _input);
		if (ConfMan.getBool("trap_picker")) {
			Common::Array<Common::String> names;
			for (int trap = 0; trap < BlockChest::kTrapCount; ++trap)
				names.push_back(_chest->trapName(trap));
			battleScreens.drawTrapPicker(names,
				ConfMan.getBool("chest_notes") ? &_notes : nullptr);
		} else if (_notesShown && ConfMan.getBool("chest_notes")) {
			battleScreens.drawChestNotes(11, _notes);
		}
		break;

	case kChestTell:
		if (_line < _lines.size()) {
			window.MVCURSOR(0, 2);
			window.printCenteredLine(_lines[_line][0]);
		}
		break;
	}
}

const Party &BlockBattleView::shownParty() const {
	return (_state == kTelling || _state == kBoon) ? _partyBefore : _G(party);
}

void BlockBattleView::choose(int result, uint16 ascii) {
	switch (_state) {
	case kFriendly:
		if (isKey(ascii, kMsgFightKey)) {
			_battle->answerFriendly(true);
			nextRound();
		} else if (isKey(ascii, kMsgLeaveKey)) {
			_battle->answerFriendly(false);
			close();
		}
		return;

	case kOptions:
		chooseOptions(ascii);
		return;

	case kUseWhich:
		chooseUseWhich(ascii);
		return;

	case kWhichGroup:
		chooseWhichGroup(ascii);
		return;

	case kSpellName:
		chooseSpellName(ascii);
		return;

	case kSpellRefused:
		_state = kOptions;
		redraw();
		return;

	case kSpellPerson: {
		const int member = ascii - '1';
		if (member < 0 || member >= (int)_G(party).size())
			return;
		orderCast(member);
		askMember(_member + 1);
		return;
	}

	case kConfirm:
		if (ascii == kKeyReturn) {
			_battle->spendSpells();
			playRound();
		} else if (isKey(ascii, kMsgTakeBackKey)) {
			_battle->startOrders();
			askMember(0);
		}
		return;

	case kAdvance:
	case kTelling:
		// A key hurries the telling along
		cancelDelay();
		timeout();
		return;

	case kBoon: {
		const int boon = ascii - '1';
		if (boon < 0 || boon >= (int)_battle->boons().size())
			return;
		_battle->chooseBoon(boon);
		_lines.clear();
		_battle->continueRound(_lines);
		_line = 0;
		tellRound();
		return;
	}

	case kOver:
		chooseOver(ascii);
		return;

	case kChest:
		chooseChest(ascii);
		return;

	case kChestWho:
		chooseChestWho(ascii);
		return;

	case kTrapName:
		if (ConfMan.getBool("trap_picker")) {
			const int which = toupper(ascii) - 'A';
			if (ascii == kKeyReturn || ascii == kKeyEscape) {
				_state = kChest;
				redraw();
			} else if (which >= 0 && which < BlockChest::kTrapCount) {
				_input = _chest->trapName(which);
				chestDeed(_chestMember);
			} else {
				rejectKey();
			}
			return;
		}
		if (ascii == kKeyReturn) {
			chestDeed(_chestMember);
		} else if (ascii == kKeyBackspace) {
			if (!_input.empty())
				_input.deleteLastChar();
			redraw();
		} else if (ascii >= ' ' && ascii < 127 && _input.size() < kTrapNameLength) {
			_input += (char)toupper(ascii);
			redraw();
		}
		return;

	default:
		return;
	}
}

void BlockBattleView::chooseOptions(uint16 ascii) {
	// RETURN is the option written in small letters
	uint16 key = ascii;
	if (ascii == kKeyReturn) {
		if (_battle->mayFight(_member))
			key = 'F';
		else if (_battle->isHidden(_member))
			key = 'A';
		else
			key = 'P';
	}

	switch (key) {
	case 'F':
		if (_battle->mayFight(_member))
			fightOrder(false);
		return;
	case 'A':
		if (_battle->mayHide(_member) && _battle->isHidden(_member))
			fightOrder(true);
		return;
	case 'H':
		if (_battle->mayHide(_member) && !_battle->isHidden(_member)) {
			_battle->orderHide(_member);
			askMember(_member + 1);
		}
		return;
	case 'P':
		_battle->orderParry(_member);
		askMember(_member + 1);
		return;
	case 'R':
		if (_battle->tryRun())
			finish();
		else
			playRound();
		return;
	case 'D':
		if (_battle->mayDispel(_member))
			dispelOrder();
		return;
	case 'S':
		if (_mayCast) {
			_fromItem = false;
			_input.clear();
			_state = kSpellName;
			redraw();
		}
		return;
	case 'T':
		_battle->startOrders();
		askMember(0);
		return;
	case 'U':
		// CUTIL 6: with nothing to use, nothing to ask
		if (!usableItems().empty()) {
			_state = kUseWhich;
			redraw();
		}
		return;
	default:
		return;
	}
}

void BlockBattleView::chooseUseWhich(uint16 ascii) {
	if (ascii == kKeyReturn || ascii == '0') {
		askMember(_member);
		return;
	}
	// Any item with a spell, listed or not
	const Character &c = _G(party).member(_member);
	const int number = ascii - '0';
	if (number < 1 || number > c.itemCount)
		return;
	const int id = c.items[number - 1].id;
	if (id < 0 || id >= (int)_G(items).size() || _G(items)[id].spellPower <= 0)
		return;
	_fromItem = true;
	_itemSlot = number - 1;
	_spell = _G(items)[id].spellPower;
	spellTarget();
}

void BlockBattleView::chooseWhichGroup(uint16 ascii) {
	if (ascii == kKeyReturn) {
		askMember(_member);
		return;
	}
	const int g = ascii - '0';
	if (g < 1 || g > _reachable)
		return;
	if (_spellTarget)
		orderCast(g);
	else if (_dispelTarget)
		_battle->orderDispel(_member, g);
	else
		_battle->orderFight(_member, g);
	askMember(_member + 1);
}

void BlockBattleView::chooseSpellName(uint16 ascii) {
	if (ascii == kKeyBackspace) {
		if (!_input.empty())
			_input.deleteLastChar();
		redraw();
	} else if (ascii == kKeyReturn) {
		if (_input.empty()) {
			_state = kOptions;
			redraw();
		} else {
			spellOrder();
		}
	} else if (ascii >= 'A' && ascii <= 'Z' && _input.size() < BlockSpells::kNameLength) {
		_input += (char)ascii;
		redraw();
	}
}

void BlockBattleView::chooseOver(uint16 ascii) {
	if (ascii != kKeyReturn)
		return;
	if ((_page + 1) * kEndingRows < _ending.size()) {
		++_page;
		redraw();
		return;
	}
	if (!_wiped && _chestFirst) {
		// REWARDS 44: picture 2 until the next screen
		_chestFirst = false;
		if (_chestPicture.empty())
			_G(pictures).load(kChestPicture, _chestPicture);
		_chestShown = true;
		_state = kChest;
		redraw();
		return;
	}
	if (!_wiped && _reward) {
		handOut();
		return;
	}
	if (_wiped) {
		// SHOPS 33
		BlockMaze level;
		const BlockMazeState &state = _G(blockMazeState);
		level.load(_G(scenario), state.level);
		BlockBattle::wipeOut(_G(party), level, state, _G(scenario).levelCount());
		g_events->replaceView(&views()._townCastle, true);
	} else {
		close();
	}
}

void BlockBattleView::chooseChest(uint16 ascii) {
	if (ascii == ' ' && ConfMan.getBool("chest_notes")) {
		_notesShown = !_notesShown;
		redraw();
		return;
	}

	// The letters before each ')' of the options, in order
	const Common::String &options = _G(messages).get(kMsgChestOptions);
	int deed = 0;
	for (uint i = 1; i < options.size(); ++i) {
		if (options[i] != ')')
			continue;
		if (ascii == (byte)options[i - 1])
			break;
		++deed;
	}
	if (deed > BlockChest::kLeaveAlone)
		return;
	if (deed == BlockChest::kLeaveAlone) {
		// REWARDS 47: no treasure
		close();
		return;
	}
	_deed = deed;
	_state = kChestWho;
	redraw();
}

void BlockBattleView::chooseChestWho(uint16 ascii) {
	// REWARDS 36: RETURN, or one who may not, goes back to the options
	const int member = ascii - '1';
	if (ascii != kKeyReturn && (member < 0 || member >= (int)_G(party).size()))
		return;
	if (ascii == kKeyReturn || !_chest->mayAct(member)) {
		_state = kChest;
		redraw();
		return;
	}
	if (_deed == BlockChest::kDisarm) {
		_chestMember = member;
		_input.clear();
		_state = kTrapName;
		redraw();
		return;
	}
	chestDeed(member);
}

void BlockBattleView::timeout() {
	switch (_state) {
	case kAnnounce:
		_battle->startOrders();
		askMember(0);
		break;

	case kAdvance:
		if (++_line < _lines.size()) {
			delayFrames(lineFrames());
			redraw();
		} else {
			beginOrders();
		}
		break;

	case kTelling:
		if (++_line < _lines.size()) {
			delayFrames(lineFrames());
			redraw();
		} else {
			toldRound();
		}
		break;

	case kChestTell:
		if (++_line < _lines.size()) {
			delayFrames(kPauseFrames);
			redraw();
		} else {
			chestDone();
		}
		break;

	default:
		TownView::timeout();
		break;
	}
}

} // End of namespace InMaze
} // End of namespace Wizardry
