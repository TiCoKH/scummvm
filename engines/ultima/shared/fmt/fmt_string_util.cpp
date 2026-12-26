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

#include "ultima/shared/fmt/fmt_string_util.h"
#include "common/str-enc.h"
#include "common/ustr.h"

namespace Ultima {
namespace Shared {

static void appendSjis(Common::String &out, Common::U32String &run) {
	if (run.empty())
		return;

	out += Common::convertFromU32String(run, Common::kWindows932);
	run.clear();
}

Common::String fmtUtf8ToSjis(const char *utf8) {
	if (!utf8 || !*utf8)
		return Common::String();

	const Common::U32String text = Common::convertToU32String(utf8, Common::kUtf8);
	Common::String out;
	Common::U32String run;

	for (uint i = 0; i < text.size(); ++i) {
		const Common::u32char_type_t cp = text[i];

		// PUA U+E000..U+E0FF are the custom font glyphs 0xEB 0xNN
		if (cp >= 0xE000 && cp <= 0xE0FF) {
			appendSjis(out, run);
			out += (char)0xEB;
			out += (char)(cp & 0xFF);
		} else {
			run += cp;
		}
	}

	appendSjis(out, run);
	return out;
}

Common::String wrapWords(const Common::String &text, int columns, int &column) {
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		uint wordEnd = i + 1;
		while (wordEnd < text.size() && text[wordEnd] != ' ')
			++wordEnd;

		if (text[i] == ' ' && column + (int)(wordEnd - i) > columns) {
			result += '\n';
			column = 0;
		} else {
			result += text[i];
			++column;
		}
	}
	return result;
}

} // End of namespace Shared
} // End of namespace Ultima
