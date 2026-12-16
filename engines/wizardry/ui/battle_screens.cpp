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

#include "wizardry/ui/battle_screens.h"
#include "common/algorithm.h"
#include "wizardry/game/inn.h"
#include "wizardry/ui/title_screens.h"

namespace Wizardry {

// Message numbers of Wizardry I
enum {
	kMsgChestReturn = 801,
	kMsgChest = 825,
	kMsgChestMenu = 826,
	kMsgOptionsOf = 1027
};

TextWindow BattleScreens::battleWindow() {
	return TextWindow(_screen, Common::Rect(0, 5, 40, 11), true);
}

void BattleScreens::drawOrder(TextWindow &window, uint index, const Common::String &order) {
	enum {
		kOrderColumn = 32
	};

	if (order.empty())
		return;

	window.PRINTSTR(kOrderColumn, index + 1, order);
	while (window.cursorX() < window.width())
		window.PRINTCHR(' ');
}

void BattleScreens::printLines(TextWindow &window, const MessageLines::Screen &lines) {
	for (uint i = 0; i < lines.size(); ++i)
		printWrapped(window, lines[i]);
}

void BattleScreens::printWrapped(TextWindow &window, const Common::String &text) {
	const uint limit = window.width();
	Common::String rest = text;

	while (!rest.empty()) {
		int split = -1;
		uint pos = 0;
		for (uint count = 0; count < limit; ++count, ++pos) {
			if (pos >= rest.size()) {
				split = rest.size();
				break;
			}
			if (rest[pos] == ' ')
				split = pos;
			// A Shift-JIS pair counts once
			if ((byte)rest[pos] >= 0x81 && (byte)rest[pos] <= 0x9F)
				++pos;
		}

		if (split < 0) {
			// No space to break at, where the original would hang
			window.printCenteredLine(rest.substr(0, limit));
			rest = rest.size() > limit ? rest.substr(limit) : Common::String();
			continue;
		}

		int start = 0;
		while (start < split && rest[start] == ' ')
			++start;
		if (start < split)
			window.printCenteredLine(rest.substr(start, split - start));
		rest = (uint)split + 1 < rest.size() ? rest.substr(split + 1) : Common::String();
	}
}

void BattleScreens::drawUsableItems(const Character &c, const Common::Array<uint> &slots) {
	if (slots.empty())
		return;

	TextWindow window = openWindow(9, 13, 22, 10);
	for (uint i = 0; i < slots.size(); ++i) {
		const ItemSlot &slot = c.items[slots[i]];
		window.printInt(slots[i] + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(ItemList::nameMessage(slot.id, slot.identified)));
		window.newLine();
	}
}

void BattleScreens::drawBoons(const Common::Array<int> &boons) {
	enum {
		kMsgWhichBoon = 1064,
		kMsgFirstBoon = 1065
	};

	TextWindow window = openWindow(0, 9, 40, 8);
	window.printCenteredLine(_messages.get(kMsgWhichBoon));
	window.newLine();
	for (uint i = 0; i < boons.size(); ++i) {
		window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(kMsgFirstBoon + boons[i]));
		window.newLine();
	}
}

void BattleScreens::drawSpellPick(const Character &c, const Common::Array<int> &spells,
		uint title, uint leave, uint page) {
	enum {
		kCountColumn = 21,
		kShortList = 12,
		kColumnWidth = 19,
		kTwoColumnCount = 15
	};

	const uint first = page * kSpellPickPage;
	const int n = MIN<int>(spells.size() - MIN<uint>(first, spells.size()), kSpellPickPage);
	const bool columns = spells.size() > kShortList;
	const int rows = columns ? (n + 1) / 2 : n;
	TextWindow window = columns ? openWindow(1, 9 - (rows + 1) / 2, 38, rows + 6) :
		openWindow(7, 9 - (rows + 1) / 2, 26, rows + 6);
	window.printCenteredLine(_messages.get(title));
	if (spells.size() > kSpellPickPage) {
		const uint pages = (spells.size() + kSpellPickPage - 1) / kSpellPickPage;
		const Common::String number = Common::String::format("%u/%u", page + 1, pages);
		window.PRINTSTR(window.width() - number.size(), 0, number);
	}

	for (int i = 0; i < n; ++i) {
		const int spell = spells[first + i];
		const int level = Spells::level(spell);
		const int left = Spells::isMage(spell) ? c.mageSlots[level - 1] : c.priestSlots[level - 1];

		Common::String line = Common::String::format("%c) ", 'A' + i) + Spells::name(_messages, spell);
		while (line.size() < (uint)(columns ? kTwoColumnCount : kCountColumn))
			line += ' ';
		line += Common::String::format("(%d)", left);
		if (columns)
			window.PRINTSTR(i < rows ? 0 : kColumnWidth, (i % rows) + 2, line);
		else
			window.PRINTSTR(0, i + 2, line);
	}

	window.PRINTSTR(0, rows + 3, "");
	window.printCenteredLine(_messages.get(leave));
}

void BattleScreens::drawBattle(const Battle &battle, const TileImage *picture) {
	_screen.clear();
	openWindow(1, 1, 38, 22);

	// The picture sits in the middle of the main window, below the text
	if (picture && !picture->empty())
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	TextWindow enemies = openWindow(2, 0, 36, 6);
	const Common::Array<Battle::ShownGroup> &shown = battle.shownGroups();
	for (uint i = 0; i < shown.size(); ++i) {
		enemies.printInt(shown[i].group, 1);
		enemies.PRINTSTR(") ");
		enemies.PRINTSTR(shown[i].line);
		enemies.MVCURSOR(enemies.width() - 6, enemies.cursorY());
		enemies.PRINTSTR(" (");
		enemies.printInt(shown[i].able, 1);
		enemies.PRINTCHR(')');
		enemies.newLine();
	}

	battleWindow().clear();
	TextWindow party = drawParty(true);
	for (uint i = 0; i < _party.size(); ++i)
		drawOrder(party, i, battle.orderText(i));
}

void BattleScreens::drawBattleWindows() {
	openWindow(2, 0, 36, 6);
	battleWindow().clear();
	drawParty(true);
}

void BattleScreens::drawBlockBattle(const BlockBattle &battle, const TileImage *picture) {
	_screen.clear();
	openWindow(1, 1, 38, 22);
	if (picture && !picture->empty())
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	// CUTIL 43
	TextWindow groups = openWindow(0, 0, 40, 6);
	const Common::Array<BlockBattle::ShownGroup> &shown = battle.shownGroups();
	for (uint i = 0; i < shown.size(); ++i) {
		groups.printInt(shown[i].group, 1);
		groups.PRINTSTR(") ");
		groups.PRINTSTR(shown[i].line);
		groups.MVCURSOR(groups.width() - 6, groups.cursorY());
		groups.PRINTSTR(" (");
		groups.printInt(shown[i].able, 1);
		groups.PRINTCHR(')');
		groups.newLine();
	}

	// CUTIL 47: the summoned, in a window of their own
	const Common::String &allies = battle.shownAllies();
	if (!allies.empty()) {
		TextWindow window = openWindow(9, 14, 22, 3);
		window.PRINTSTR(allies);
	}

	battleWindow().clear();
	TextWindow party = drawParty(true);
	for (uint i = 0; i < _party.size(); ++i)
		drawOrder(party, i, battle.orderText(i));
}

void BattleScreens::drawWerdnaBattle(const WerdnaBattle &battle, const Common::Array<TileImage> &pictures,
		bool ordersChosen) {
	enum {
		kMsgArmorClass = 1039,
		kMsgWerdnaName = 1041,
		kMsgWerdnaArmorClassLow = 1006,
		kMsgPoison = 1005,
		kMsgHawkwindArmorClass = 25154
	};

	_screen.clear();
	openWindow(1, 1, 38, 22);
	// CINIT 21: the same places as the title's creatures
	const int count = MIN<int>(pictures.size(), 4);
	for (int i = 0; i < count; ++i) {
		if (!pictures[i].empty())
			_screen.addImage(pictures[i], 2 + TitleScreens::titlePictureColumn(count, i), 2 + 9);
	}

	TextWindow enemies = openWindow(2, 0, 36, 6);
	for (int g = 1; g < WerdnaBattle::kGroupCount; ++g) {
		const WerdnaBattle::Group &group = battle.shownGroup(g);
		if (group.aliveCount <= 0)
			continue;

		enemies.printInt(g, 1);
		enemies.PRINTSTR(") ");

		if (group.monsterId >= 0) {
			int able = 0;
			enemies.PRINTSTR(battle.groupLine(g, able));
			enemies.MVCURSOR(enemies.width() - 6, enemies.cursorY());
			enemies.PRINTSTR(" (");
			enemies.printInt(able, 1);
			enemies.PRINTCHR(')');
			enemies.newLine();
			continue;
		}

		// Werdna himself, with his armour class and hit points
		const Character &w = _party.member(0);
		const WerdnaBattle::Fighter &f = battle.shownGroup(0).members[WerdnaBattle::kWerdnaPlace];
		enemies.PRINTSTR(_messages.get(kMsgWerdnaName));
		while (enemies.cursorX() < enemies.width() - 17)
			enemies.PRINTCHR('.');
		enemies.PRINTSTR(_messages.get(kMsgArmorClass));
		const int ac = w.armorClass - f.acModifier;
		if (ac > -10)
			enemies.printInt(ac, 2);
		else
			enemies.PRINTSTR(_messages.get(kMsgWerdnaArmorClassLow));
		enemies.PRINTSTR("  ");
		if (f.status == kStatusOk) {
			enemies.printInt(MAX<int>(f.hp, 0), 3);
			enemies.PRINTCHR(w.poison > 0 ? '-' : (w.poison < 0 ? '+' : '/'));
			enemies.printInt(w.hpMax, 3);
		} else {
			enemies.PRINTSTR(_messages.get(kMsgStatusNames + f.status).substr(0, 6));
		}
		enemies.newLine();
	}

	battleWindow().clear();

	// The adventurers, with the armour class they fight with
	TextWindow window = openWindow(0, 16, 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgPartyHeader));
	for (uint i = 0; i < battle.adventurerCount(); ++i) {
		const WerdnaBattle::Adventurer &a = battle.adventurer(i);
		const Character &c = a.c;
		const WerdnaBattle::Fighter &f = battle.shownGroup(0).members[i];
		// Those who got away leave an empty line
		if (f.status == kStatusLost)
			continue;

		window.MVCURSOR(0, i + 1);
		window.printInt(i + 1, 1);
		window.PRINTCHR(' ');
		window.PRINTSTR(c.name);
		while (window.cursorX() < 18)
			window.PRINTCHR(' ');
		window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
		window.PRINTCHR('-');
		window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
		window.PRINTCHR(' ');

		const int ac = c.age - f.acModifier;
		if (a.number == WerdnaBattle::kCharHawkwind)
			window.PRINTSTR(_messages.get(kMsgHawkwindArmorClass));
		else if (ac < -9)
			window.PRINTSTR(_messages.get(kMsgArmorClassLow));
		else
			window.printInt(ac, 2);

		// CUTIL 51: a minus when poison outweighs healing
		window.printInt(MAX<int>(f.hp, 0), 5);
		window.PRINTCHR(c.healPoints - c.poison < 0 && f.status < kStatusDead ? '-' : ' ');
		if (f.status != kStatusOk)
			window.PRINTSTR(_messages.get(kMsgStatusNames + f.status).substr(0, 6));
		else if (c.poison != 0)
			window.PRINTSTR(_messages.get(kMsgPoison));
		else
			window.printInt(c.hpMax, 4);

		// CUTIL 4, 39: over the last column, for the round
		if (ordersChosen)
			drawOrder(window, i, battle.orderText(i));
		else if (f.status == kStatusOk)
			drawOrder(window, i, kNoOrderYet);
	}
}

void BattleScreens::drawBattleOptions(const Character &c, const Common::String &options, Menu &menu) {
	// CUTIL 2: in the message window, the options in columns below the title
	TextWindow window = battleWindow();
	window.printCenteredLine(c.name + _messages.get(kMsgOptionsOf));
	window.newLine();
	menu.print(window, options);
}

void BattleScreens::drawPicture(const TileImage &picture) {
	if (!picture.empty())
		_screen.addImage(picture, 2 + 15, 2 + 9);
}

TextWindow BattleScreens::chestWindow() {
	return TextWindow(_screen, Common::Rect(0, 2, 40, 8), true);
}

void BattleScreens::drawChest(Menu &menu) {
	TextWindow window = chestWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgChest));
	window.MVCURSOR(0, 2);
	menu.print(window, _messages.get(kMsgChestMenu));
}

void BattleScreens::drawChestWho(uint deed) {
	TextWindow window = chestWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgChest));
	window.MVCURSOR(0, 2);
	window.printCenteredLine(substCaret(_messages.get(kMsgWhoWill), _messages.get(deed)));
	window.printCenteredLine(_messages.get(kMsgChestReturn));
}

void BattleScreens::drawChestSaid(const Common::String &line) {
	TextWindow window = chestWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgChest));
	window.MVCURSOR(0, 2);
	window.printCenteredLine(line);
}

void BattleScreens::drawRewardLine(const Common::String &line) {
	TextWindow window = openWindow(0, 2, 40, 3);
	window.printCenteredLine(line);
}

void BattleScreens::drawTrapPicker(const Common::Array<Common::String> &names,
		const Common::Array<Common::String> *marked) {
	const int rows = (names.size() + 1) / 2;
	TextWindow window = openWindow(0, 10, 40, rows + 2);
	for (uint i = 0; i < names.size(); ++i) {
		window.MVCURSOR(i < (uint)rows ? 0 : 19, i % rows);
		const bool star = marked && Common::find(marked->begin(), marked->end(), names[i]) != marked->end();
		window.PRINTCHR(star ? '*' : ' ');
		window.PRINTCHR('A' + i);
		window.PRINTSTR(") ");
		window.PRINTSTR(names[i].substr(0, 14));
	}
}

void BattleScreens::drawChestNotes(int top, const Common::Array<Common::String> &notes) {
	uint count = 0;
	for (uint i = 0; i < notes.size(); ++i)
		count += !notes[i].empty();
	if (!count)
		return;

	const int rows = (count + 1) / 2;
	TextWindow window = openWindow(0, top, 40, rows + 2);
	uint n = 0;
	for (uint i = 0; i < notes.size(); ++i) {
		if (notes[i].empty())
			continue;
		window.MVCURSOR(n < (uint)rows ? 0 : 19, n % rows);
		window.printInt(i + 1, 1);
		window.PRINTCHR(' ');
		window.PRINTSTR(notes[i].substr(0, 16));
		++n;
	}
}

} // End of namespace Wizardry
