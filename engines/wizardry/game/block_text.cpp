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

#include "wizardry/game/block_text.h"
#include "common/util.h"
#include "wizardry/resources/messages.h"

namespace Wizardry {

static bool isCode(char c) {
	return c == '%' || c == '#' || c == '&' || c == '\\';
}

Common::Array<BlockText::Screen> BlockText::build(const MessageFile &messages, uint first, bool wait) {
	const int height = windowLines(messages, first);
	Common::Array<Screen> screens;
	Screen screen;
	int row = 0;
	int lastLength = 0;

	for (uint id = first; hasLine(messages, id); ++id) {
		Common::String line = messages.get(id);

		// SPECIAL 14: the codes at the start, one after the other
		while (!line.empty() && isCode(line[0])) {
			const char code = line[0];
			line.deleteChar(0);
			if (code == '%') {
				screen.waitKey = false;
				screens.push_back(screen);
			} else if (code == '#') {
				// SPECIAL 12: picture 0 only clears the window
				if (!line.empty()) {
					const int picture = (byte)line[0] - 32;
					line.deleteChar(0);
					if (picture > 0)
						screen.picture = picture;
					else
						screen.lines.clear();
				}
			} else if (code == '&') {
				// SPECIAL 7
				screen.picture = 0;
			} else if (code == '\\') {
				screen.lines.clear();
				row = 0;
			}
		}

		const bool page = !line.empty() && line[0] == '@';
		if (page)
			line.deleteChar(0);
		if (page || row == height) {
			screen.waitKey = wait;
			screens.push_back(screen);
			screen.lines.clear();
			row = 0;
		}

		Line out;
		out.row = row;
		if (!line.empty() && line[0] == '$') {
			line.deleteChar(0);
			lastLength = kWidth;
		} else if (!line.empty() && line[0] == '^') {
			line.deleteChar(0);
			out.x = kWidth / 2 - (1 + lastLength) / 2;
		} else if (!line.empty() && line[0] != ' ') {
			lastLength = line.size();
			out.x = kWidth / 2 - (1 + lastLength) / 2;
		}
		out.x = MAX(out.x, 0);
		out.text = line;
		screen.lines.push_back(out);
		++row;
	}

	screen.waitKey = wait;
	screens.push_back(screen);
	return screens;
}

int BlockText::windowLines(const MessageFile &messages, uint first) {
	int count = 0, most = 0;
	bool picture = false;
	for (uint id = first; hasLine(messages, id); ++id) {
		const Common::String &line = messages.get(id);
		uint i = 0;
		if (!line.empty() && line[0] == '@') {
			count = 0;
			i = 1;
		}
		for (; i < line.size() && isCode(line[i]); ++i) {
			if (line[i] == '#')
				picture = true;
			else if (line[i] == '\\')
				count = 0;
		}
		most = MAX(most, ++count);
	}
	if (picture && most > kMostWithPicture)
		most = kMostWithPicture;
	return CLIP<int>(most, 1, kMostLines);
}

bool BlockText::hasLine(const MessageFile &messages, uint id) {
	return messages.contains(id);
}

} // End of namespace Wizardry
