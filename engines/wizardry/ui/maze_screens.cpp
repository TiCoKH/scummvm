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

#include "wizardry/ui/maze_screens.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/monsters.h"
#include "wizardry/ui/block_view_drawer.h"
#include "wizardry/ui/maze_view.h"

namespace Wizardry {

// Message numbers of Wizardry I
enum {
	kMsgReordering = 266,
	kMsgEventPress = 101,
	kMsgCampMenu = 653,
	kMsgButtonsHere = 710,
	kMsgMarkedThrough = 711,
	kMsgPressOne = 712,
	kMsgMazeCommands = 717,
	kMsgPentagramGlows = 120,
	kMsgGateOpens = 121,
	kMsgMaySummon = 122,
	kMsgSelectGroups = 123,
	kMsgNextPage = 124,
	kMsgCallForth = 126          // + groups chosen
};

void MazeScreens::drawCampMenu(Menu &menu) {
	const Common::String &options = _messages.get(kMsgCampMenu);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 4, 6), true);
	window.clear();
	menu.print(window, options);
}

void MazeScreens::drawReorder(const Common::Array<uint> &chosen, bool asking) {
	TextWindow window = openWindow(8, 4, 24, 10);
	window.printCenteredLine(_messages.get(kMsgReordering));

	for (uint i = 0; i < _party.size(); ++i) {
		window.MVCURSOR(0, i + 2);
		window.printInt(i + 1, 1);
		window.PRINTCHR(')');

		if (i < chosen.size()) {
			window.PRINTCHR(' ');
			window.PRINTSTR(_party.member(chosen[i]).name);
		} else if (i == chosen.size() && asking) {
			window.PRINTCHR('>');
		}
	}
}

void MazeScreens::drawMaze(const MazeLevel &level, const MazeState &state, bool windows, bool party,
		uint16 arrow, int markX, int markY, bool *markSeen) {
	_screen.clear();

	TextWindow view = openWindow(1, 1, 38, 22);
	MazeViewDrawer drawer(view, level, state, state.lightDuration > 0, _rules.japaneseScreens);
	drawer.setMark(markX, markY);
	drawer.draw();
	if (markSeen)
		*markSeen = drawer.markSeen();

	// Two by two glyphs in the middle, as the original shows a move
	if (arrow) {
		for (int row = 9; row <= 10; ++row) {
			view.MVCURSOR(17, row);
			view.PRINTCHR(arrow);
			view.PRINTCHR(arrow);
		}
	}

	if (windows) {
		TextWindow title = openWindow(0, 0, 40, 3);
		title.PRINTSTR(_messages.get(kMsgMazeCommands));

		if (state.rules.scenario == 4)
			drawWerdnaSpells(state);
	}

	if (party)
		drawParty(true);
}

void MazeScreens::drawWerdnaSpells(const MazeState &state) {
	enum {
		kMsgOff = 718,
		kMsgLight = 719    // then PROTECT and IDENTIFY
	};

	// RUNNER 60: only while one of them works
	const int16 left[] = { state.lightDuration, state.acBonus, state.monstersIdentified };
	if (!left[0] && !left[1] && !left[2])
		return;

	TextWindow window = openWindow(14, 2, 12, 5);
	for (uint i = 0; i < ARRAYSIZE(left); ++i)
		window.PRINTSTR(0, i, _messages.get(left[i] > 0 ? kMsgLight + i : kMsgOff));
}

void MazeScreens::drawBlockMaze(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool party, uint16 arrow) {
	enum {
		kMsgLight = 718    // then PROTECT, IDENTIFY and LEVITATE
	};

	_screen.clear();

	TextWindow view = openWindow(1, 1, 38, 22);
	BlockViewDrawer drawer(level, areas, state, _rules.doorEdgeGlyph);
	drawer.draw(view);

	// RUNNER 85: two by two glyphs in the middle, over the view left
	if (arrow) {
		for (int row = 9; row <= 10; ++row) {
			view.MVCURSOR(17, row);
			view.PRINTCHR(arrow);
			view.PRINTCHR(arrow);
		}
	}

	if (!state.windowsOff) {
		TextWindow title = openWindow(0, 0, 40, 3);
		title.PRINTSTR(_messages.get(kMsgMazeCommands));

		// RUNNER 92: only while one of them works
		if (state.light + state.protectTime + state.identify + state.levitate > 0) {
			TextWindow window = openWindow(10, 2, 20, 4);
			const int16 left[] = { state.light, state.protect, state.identify, state.levitate };
			for (uint i = 0; i < ARRAYSIZE(left); ++i) {
				if (left[i] > 0)
					window.PRINTSTR(1 + (i / 2) * 8, i % 2, _messages.get(kMsgLight + i));
			}
		}
	}

	if (party)
		drawParty(true);
}

void MazeScreens::drawBlockPassage(const Common::String &first, const Common::String &second) {
	TextWindow window = openWindow(8, 10, 24, 4);
	const int x = (22 - MAX(_screen.textWidth(first), _screen.textWidth(second))) / 2;
	window.PRINTSTR(x, 0, first);
	window.PRINTSTR(x, 1, second);
}

void MazeScreens::drawBlockMenu(const Common::String &title, const Common::String &options, Menu &menu) {
	int rows = 1;
	for (uint i = 0; i < options.size(); ++i)
		rows += options[i] == '/';

	const int half = (Menu::textWidth(options) + 1) / 2;
	TextWindow box = openWindow(18 - half, 3, 4 + half * 2, rows + 4);
	box.MVCURSOR(1, 2);
	menu.print(box, options);

	const int titleHalf = (_screen.textWidth(title) + 1) / 2;
	TextWindow heading = openWindow(19 - titleHalf, 2, 2 + titleHalf * 2, 3);
	heading.PRINTSTR(title);
}

void MazeScreens::drawBlockSearch(const Common::String &text, uint dots) {
	enum {
		kWidth = 20
	};

	TextWindow window = openWindow(9, 2, 22, 16);
	window.PRINTSTR(text);
	for (uint i = 0; i < dots; ++i) {
		const uint at = text.size() + i;
		window.MVCURSOR(at % kWidth, at / kWidth);
		window.PRINTCHR('.');
	}
}

void MazeScreens::drawBlockText(int rows, const Common::Array<BlockText::Line> &lines, bool prompt) {
	enum {
		kMsgPressReturn = 2101
	};

	TextWindow window = openWindow(0, 0, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(lines[i].x, lines[i].row, lines[i].text);

	if (prompt) {
		const Common::String &text = _messages.get(kMsgPressReturn);
		const int width = _screen.textWidth(text) + 2;
		TextWindow box = openWindow((40 - width) / 2, rows + 1, width, 3);
		box.PRINTSTR(text);
	}
}

void MazeScreens::drawBlockPicture(const TileImage &picture, bool party) {
	Common::Array<TileImage> pictures;
	pictures.push_back(picture);
	drawBlockPictures(pictures);
	if (party)
		drawParty(true);
}

void MazeScreens::drawMeetingApproach() {
	enum {
		kMsgApproaches = 11112
	};

	TextWindow window = openWindow(9, 9, 22, 3);
	window.PRINTSTR(_messages.get(kMsgApproaches));
}

void MazeScreens::drawMeeting(const Common::String &name, const Common::String &gang, const Common::String *rows,
		bool prompt, Menu *options) {
	enum {
		kMsgPressReturn = 2101,
		kMsgOptionsTitle = 11111,
		kMsgOptions = 11050,
		kRows = 4
	};

	// The window of what is said lies over the one of who is met
	TextWindow who = openWindow(0, 0, 40, 6);
	who.PRINTSTR(0, 0, name);
	if (!gang.empty())
		who.PRINTSTR(0, 1, gang);

	const int top = gang.empty() ? 2 : 3;
	TextWindow said = openWindow(0, top, 40, kRows + 2);
	if (options) {
		said.PRINTSTR(0, 0, _messages.get(kMsgOptionsTitle));
		said.MVCURSOR(0, 1);
		options->print(said, _messages.get(kMsgOptions));
		return;
	}
	for (uint i = 0; i < kRows; ++i)
		said.PRINTSTR(0, i, rows[i]);

	// ROLLER 9, WIZARDRY 56: over the window's lower edge
	if (prompt) {
		const Common::String &text = _messages.get(kMsgPressReturn);
		const int half = (_screen.textWidth(text) + 2) / 2;
		TextWindow box = openWindow(19 - half, top + kRows + 1, 2 * half + 2, 3);
		box.PRINTSTR(text);
	}
}

void MazeScreens::drawMeetingWho(int option) {
	enum {
		kMsgWhoWill = 800,     // '^' stands for what is done
		kMsgToLeave = 801,
		kMsgDeeds = 11129
	};

	const Common::String &format = _messages.get(kMsgWhoWill);
	const Common::String &deed = _messages.get(kMsgDeeds + option);
	Common::String text;
	for (uint i = 0; i < format.size(); ++i) {
		if (format[i] == '^')
			text += deed;
		else
			text += format[i];
	}

	const int half = (_screen.textWidth(text) + 1) / 2;
	TextWindow window = openWindow(18 - half, 13, 4 + 2 * half, 4);
	window.PRINTSTR(0, 0, text);
	window.PRINTSTR(0, 1, _messages.get(kMsgToLeave));
}

void MazeScreens::drawMeetingList(const Common::Array<Common::String> &lines, const Common::String &question,
		bool yesNo) {
	enum {
		kMsgToLeave = 801
	};

	// Without LINES.24 (global 2580)
	TextWindow list = openWindow(3, 13, 34, 12);
	for (uint i = 0; i < lines.size(); ++i)
		list.PRINTSTR(0, i + 1, lines[i]);

	const int half = (_screen.textWidth(question) + 1) / 2;
	if (yesNo) {
		TextWindow ask = openWindow(18 - half, 10, 4 + 2 * half, 5);
		ask.PRINTSTR(0, 1, question);
	} else {
		TextWindow ask = openWindow(18 - half, 10, 4 + 2 * half, 4);
		ask.PRINTSTR(0, 0, question);
		ask.PRINTSTR(0, 1, _messages.get(kMsgToLeave));
	}
}

void MazeScreens::drawBlockAsk(const Common::Array<Common::String> &lines, const Common::String *typed, int top) {
	enum {
		kTypedX = 5
	};

	const int rows = lines.size() + (typed ? 1 : 0);
	TextWindow window = openWindow(0, top, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(0, i, lines[i]);
	if (typed)
		window.PRINTSTR(kTypedX, lines.size(), *typed);
}

void MazeScreens::drawBlockChoice(const Common::Array<Common::String> &lines,
		const Common::Array<Common::String> &options, uint32 chosen) {
	enum {
		kMsgOption = 953,   // '^' stands for the letter, '$' for the option
		kOptionsX = 2,
		kOptionsY = 4,
		kStarX = 1
	};

	TextWindow window = openWindow(0, 0, 40, lines.size() + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(0, i, lines[i]);

	int width = 0;
	for (uint i = 0; i < options.size(); ++i)
		width = MAX<int>(width, options[i].size());
	TextWindow list = openWindow(kOptionsX, kOptionsY, width + 6, options.size() + 2);
	const Common::String &format = _messages.get(kMsgOption);
	for (uint i = 0; i < options.size(); ++i) {
		Common::String line;
		for (uint j = 0; j < format.size(); ++j) {
			if (format[j] == '^')
				line += (char)('A' + i);
			else if (format[j] == '$')
				line += options[i];
			else
				line += format[j];
		}
		if ((chosen >> i) & 1)
			line.setChar('*', kStarX);
		list.PRINTSTR(0, i, line);
	}
}

void MazeScreens::drawBlockEnding(const Common::Array<Common::String> &lines,
		const Common::String &prompt, const Common::Array<Common::String> &ask) {
	enum {
		kPromptRow = 19
	};

	_screen.clear();
	TextWindow window = openWindow(1, 1, 38, 22);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.MVCURSOR(0, kPromptRow);
	window.printCenteredLine(prompt);

	if (ask.empty())
		return;
	TextWindow question = openWindow(3, 14, 34, 6);
	for (uint i = 0; i < ask.size(); ++i)
		question.printCenteredLine(ask[i]);
}

void MazeScreens::drawBlockWho(const Common::String &action) {
	enum {
		kMsgWho = 800,
		kMsgReturnToLeave = 801
	};

	Common::String text;
	const Common::String &who = _messages.get(kMsgWho);
	for (uint i = 0; i < who.size(); ++i) {
		if (who[i] == '^')
			text += action;
		else
			text += who[i];
	}

	const int half = (_screen.textWidth(text) + 1) / 2;
	TextWindow window = openWindow(18 - half, 8, 4 + half * 2, 5);
	window.PRINTSTR(text);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgReturnToLeave));
}

void MazeScreens::drawMazePopup(const Common::String &text, const Common::String &second) {
	const int width = MAX(_screen.textWidth(text), _screen.textWidth(second));
	const int half = (width + 1) / 2;
	const int rows = second.empty() ? 1 : 2;

	TextWindow window = openWindow(19 - half, 10, half * 2 + 2, rows + 2);
	window.PRINTSTR(text);
	if (!second.empty())
		window.PRINTSTR(0, 1, second);
}

void MazeScreens::drawDelay(const Common::String &typed) {
	enum {
		kMsgDelay = 716
	};

	TextWindow window = openWindow(0, 10, 40, 3);
	window.PRINTSTR(_messages.get(kMsgDelay));
	window.PRINTSTR(typed);
}

void MazeScreens::drawInspect(const Common::Array<uint> &found, Menu *menu) {
	enum {
		kMsgFound = 6,
		kMsgNoOne = 7,
		kMsgGetWho = 8,
		kMsgReturnToLeave = 9,
		kMsgMenu = 11
	};

	// Wizardry V letters those found and has the texts 2000 on
	const uint base = equipMessageBase();
	TextWindow window = openWindow(9, 2, 22, 16);
	window.PRINTSTR(_messages.get(base + kMsgFound));

	for (uint i = 0; i < found.size(); ++i) {
		if (found[i] == kNobody)
			continue;
		window.MVCURSOR(0, i + 2);
		if (_rules.isBlockMaze())
			window.PRINTCHR('A' + i);
		else
			window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_party.rosterEntry(found[i]).name);
	}
	// SPECIALS 2 leaves at once when no one is found
	if (found.empty()) {
		window.PRINTSTR(0, 2, _messages.get(base + kMsgNoOne));
		return;
	}

	window.MVCURSOR(0, 12);
	if (menu) {
		menu->print(window, _messages.get(base + kMsgMenu));
	} else {
		window.PRINTSTR(_messages.get(base + kMsgGetWho));
		window.PRINTSTR(0, 13, _messages.get(base + kMsgReturnToLeave));
	}
}

void MazeScreens::drawSearching(int dots) {
	enum {
		kMsgSearching = 10
	};

	TextWindow window = openWindow(9, 2, 22, 16);
	window.PRINTSTR(_messages.get(kMsgSearching));
	for (int i = 0; i < dots; ++i)
		window.PRINTCHR('.');
}

void MazeScreens::drawWerdnaCaught() {
	enum {
		kMsgGhost = 2506,   // "THE GHOST OF TREBOR APPEARS"
		kLines = 3
	};

	TextWindow window = openWindow(0, 9, 40, 5);
	for (int i = 0; i < kLines; ++i)
		window.PRINTSTR(0, i, _messages.get(kMsgGhost + i));
}

void MazeScreens::drawWerdnaCodes(const int64 codes[3]) {
	enum {
		kMsgCodes = 1950,    // "YOUR THREE CODE NUMBERS ARE:", then "PRESS ~ ..."
		kNumberX = 13,
		kNumberWidth = 12
	};

	// SPECIALS 5 with 7: the window from row 9
	TextWindow window = openWindow(0, 9, 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgCodes));
	for (int i = 0; i < 3; ++i) {
		// WIZARDRY 11: right-aligned in 12 places
		Common::String digits;
		int64 value = codes[i];
		do {
			digits.insertChar('0' + (char)(value % 10), 0);
			value /= 10;
		} while (value > 0);
		while (digits.size() < kNumberWidth)
			digits.insertChar(' ', 0);
		window.PRINTSTR(kNumberX, 2 + i, digits);
	}
	window.PRINTSTR(0, 6, _messages.get(kMsgCodes + 1));
}

void MazeScreens::drawWerdnaLoading(uint message, int row) {
	_screen.clear();
	openWindow(1, 1, 38, 22);

	const Common::String &text = _messages.get(message);
	const int width = _screen.textWidth(text) + 4;
	TextWindow window = openWindow((40 - width) / 2, row, width, 3);
	window.printCentered(0, text);
}

uint MazeScreens::drawEventText(const Common::Array<Common::String> &lines, uint first,
		const TileImage *picture, bool press, int pressRow) {
	// Where a fight shows the monsters
	if (picture)
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	// A line starting with '@' or '#' starts a new page
	uint end = first;
	while (end < lines.size() && end - first < 13 &&
			!(end > first && (lines[end].hasPrefix("@") || lines[end].hasPrefix("#"))))
		++end;

	// The window is as high as the longest page of the text
	uint longest = 1, run = 0;
	for (uint i = 0; i < lines.size(); ++i) {
		run = (lines[i].hasPrefix("@") || lines[i].hasPrefix("#")) ? 1 : run + 1;
		longest = MAX(longest, run);
	}
	longest = MIN<uint>(longest, 13);

	// SPECIALS 11: a line after '#' is a page of its own, half way down
	int row = 0;
	if (lines.size() > first && lines[first].hasPrefix("#"))
		row = longest / 2;

	TextWindow window = openWindow(0, 0, 40, longest + 2);
	int width = 0;
	for (uint i = first; i < end; ++i, ++row) {
		Common::String line = lines[i];
		if (line.hasPrefix("@") || line.hasPrefix("#"))
			line.deleteChar(0);

		int x;
		if (line.hasPrefix("$")) {
			// At the left; a line under it lines up with a full line
			line.deleteChar(0);
			x = 0;
			width = window.width();
		} else if (line.hasPrefix("^")) {
			// Under the line before
			line.deleteChar(0);
			x = window.width() / 2 - (width + 1) / 2;
		} else {
			width = _screen.textWidth(line);
			x = window.width() / 2 - (width + 1) / 2;
		}
		window.PRINTSTR(x, row, line);
	}

	if (press)
		drawPopup(_messages.get(kMsgEventPress), pressRow < 0 ? (int)longest + 3 : row24(pressRow));
	return end;
}

void MazeScreens::drawEventLine(const Common::String &line, const Common::String &second) {
	TextWindow window = openWindow(0, 0, 40, second.empty() ? 3 : 4);
	window.printCenteredLine(line);
	if (!second.empty())
		window.printCenteredLine(second);
}

void MazeScreens::drawEventPrompt(const Common::Array<Common::String> &lines, int y, int inputX,
		const Common::String &input) {
	const int rows = lines.size() + (inputX >= 0 ? 1 : 0);
	TextWindow window = openWindow(0, y, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (inputX >= 0)
		window.PRINTSTR(inputX, lines.size(), input);
}

void MazeScreens::drawElevator(int floors) {
	TextWindow window = openWindow(0, 0, 40, 5);
	window.printCenteredLine(_messages.get(kMsgButtonsHere));
	window.printCenteredLine(substCaret(_messages.get(kMsgMarkedThrough), Common::String((char)('A' + floors - 1))));
	window.printCenteredLine(_messages.get(kMsgPressOne));
}

void MazeScreens::drawWerdnaElevator(char first, char second) {
	// 711 has ^ and # for the two buttons
	Common::String marked = _messages.get(kMsgMarkedThrough);
	for (uint i = 0; i < marked.size(); ++i) {
		if (marked[i] == '^')
			marked.setChar(first, i);
		else if (marked[i] == '#')
			marked.setChar(second, i);
	}

	TextWindow window = openWindow(0, 10, 40, 6);
	window.printCenteredLine(_messages.get(kMsgButtonsHere));
	window.printCenteredLine(marked);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgPressOne));
}

void MazeScreens::drawSummon(const Common::Array<uint> &chosen, uint page, uint pages, uint monsterCount) {
	// SPECIALS 27 and 29
	enum {
		kListRow = 5,
		kPromptRow = 12,
		kGroups = 3,
		kPerPage = 12
	};

	TextWindow window = openWindow(0, 0, 40, kPromptRow + 4);
	window.printCenteredLine(_messages.get(kMsgPentagramGlows));
	window.printCenteredLine(_messages.get(kMsgGateOpens));
	window.MVCURSOR(0, 3);
	window.printCenteredLine(_messages.get(kMsgCallForth + MIN<uint>(chosen.size(), kGroups)));

	for (uint i = 0; i < kPerPage; ++i) {
		const uint id = page * kPerPage + i;
		if (id >= monsterCount)
			break;
		window.MVCURSOR(19 * (i / 6), kListRow + i % 6);
		window.PRINTCHR('A' + i);
		bool isChosen = false;
		for (uint c = 0; c < chosen.size(); ++c)
			isChosen |= chosen[c] == id;
		window.PRINTSTR(isChosen ? "+ " : ") ");
		window.PRINTSTR(_messages.get(MonsterList::nameMessage(id, true, true)));
	}

	window.MVCURSOR(0, kPromptRow);
	window.printCenteredLine(_messages.get(kMsgSelectGroups));
	if (chosen.size() >= kGroups)
		window.printCenteredLine(_messages.get(kMsgMaySummon));
	else if (pages > 1)
		window.printCenteredLine(_messages.get(kMsgNextPage));
}

void MazeScreens::drawMainText(const Common::Array<Common::String> &lines) {
	_screen.clear();
	TextWindow window = openWindow(1, 1, 38, 22);
	window.MVCURSOR(0, MAX<int>((window.height() - (int)lines.size()) / 2, 0));
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
}

void MazeScreens::drawWerdnaLines(const Common::Array<Common::String> &lines, int height, bool press) {
	TextWindow window = openWindow(0, 0, 40, height);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (press)
		drawPopup(_messages.get(kMsgEventPress), height + 1);
}

void MazeScreens::drawItemChoices(const Character &werdna, const Common::Array<uint> &slots,
		uint firstMessage) {
	TextWindow window = openWindow(4, 11, 32, 13);
	window.printCenteredLine(_messages.get(firstMessage));
	window.printCenteredLine(_messages.get(firstMessage + 1));
	window.newLine();
	for (uint i = 0; i < slots.size(); ++i) {
		window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(ItemList::nameMessage(werdna.items[slots[i]].id, true)));
		window.newLine();
	}
}

} // End of namespace Wizardry
