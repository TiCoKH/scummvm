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


#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/str.h"
#include "common/str-enc.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"
#include "ultima/ultima1/gfx/fmt/ext_font.h"
#include "ultima/ultima1/gfx/fmt/fmt_string_util.h"

namespace Ultima {
namespace Ultima1 {

// Convert the escapes, and the ExtFont characters in braces, to plain UTF-8
static Common::String decodeText(const Common::String &str) {
	const Common::U32String text = Common::convertToU32String(str.c_str(), Common::kUtf8);
	Common::U32String out;
	bool isExt = false;

	for (uint i = 0; i < text.size(); ++i) {
		Common::u32char_type_t cp = text[i];
		if (cp == '{' || cp == '}') {
			isExt = cp == '{';
			continue;
		}

		if (cp == '\\' && i + 1 < text.size()) {
			cp = text[++i];
			if (cp == 'n') {
				out += '\n';
				continue;
			}
			if (cp == 'u') {
				cp = 0;
				for (uint digits = 0; digits < 4 && i + 1 < text.size() &&
						text[i + 1] < 0x80 && Common::isXDigit(text[i + 1]); ++digits) {
					const Common::u32char_type_t ch = text[++i];
					cp = cp * 16 + (Common::isDigit(ch) ? ch - '0' : (ch | 0x20) - 'a' + 10);
				}
				out += cp;
				continue;
			}
		}

		if (isExt) {
			const uint16 code = Gfx::ExtFont::fromUnicode(cp);
			if (code)
				cp = 0xe000 | (code & 0xff);
			else if (cp == ' ')
				cp = 0x3000;
			else
				warning("strings_fmt.yml: No ExtFont character for U+%04X", cp);
		}
		out += cp;
	}
	return out.encode();
}

// ---------------------------------------------------------------------------
// Minimal line-by-line parser for strings_fmt.yml.
// Handles the three-level structure:
//   section:        (indent 0)
//     key:          (indent 2)
//       en: "..."   (indent 4)
//       ja: "..."   (indent 4)
// ---------------------------------------------------------------------------
void FMTownsResources::loadFromYml() {
	Common::File f;
	if (!f.open(Common::Path("strings_fmt.yml")))
		return;

	Common::HashMap<Common::String, Text> &table = _texts;

	Common::String section, key;
	Text cur;
	bool inEntry = false;

	while (!f.eos()) {
		Common::String line;
		char c;
		while (!f.eos()) {
			c = (char)f.readByte();
			if (f.eos() || c == '\n') break;
			if (c != '\r') line += c;
		}

		// Strip inline comment
		int commentPos = line.findFirstOf('#');
		if (commentPos != -1)
			line = Common::String(line.c_str(), commentPos);

		if (line.empty()) continue;

		uint indent = 0;
		while (indent < line.size() && line[indent] == ' ') indent++;
		Common::String trimmed(line.c_str() + indent);

		if (indent == 0) {
			if (inEntry) { table[section + "." + key] = cur; inEntry = false; }
			if (trimmed.hasSuffix(":"))
				section = Common::String(trimmed.c_str(), trimmed.size() - 1);
		} else if (indent == 2) {
			if (inEntry) table[section + "." + key] = cur;
			if (trimmed.hasSuffix(":")) {
				key = Common::String(trimmed.c_str(), trimmed.size() - 1);
				cur = Text();
				inEntry = true;
			}
		} else if (indent == 4 && inEntry) {
			auto extractVal = [](const Common::String &s) -> Common::String {
				int q1 = s.findFirstOf('"');
				if (q1 == -1) return "";
				int q2 = s.findLastOf('"');
				if (q2 <= q1) return "";
				return decodeText(Common::String(s.c_str() + q1 + 1, q2 - q1 - 1));
			};
			if (trimmed.hasPrefix("en:"))
				cur.en = extractVal(trimmed);
			else if (trimmed.hasPrefix("ja:"))
				cur.ja = extractVal(trimmed);
		}
	}
	if (inEntry)
		table[section + "." + key] = cur;
	f.close();

	// Intro header: prefer intro.header, fall back to common.header
	for (const char *hk : {"common.header", "intro.header"}) {
		if (table.contains(hk)) {
			_introHeaderEn = table[hk].en;
			_introHeaderJa = table[hk].ja;
			INTRO_HEADER_EN = _introHeaderEn.c_str();
			INTRO_HEADER_JA = _introHeaderJa.c_str();
		}
	}

	static const char *const slideKeys[kIntroTextCount] = {
		"intro.slide1_1", "intro.slide1_2", "intro.slide1_3",
		"intro.slide1_4", "intro.slide1_5", "intro.slide1_6",
		"intro.slide2_1", "intro.slide2_2", "intro.slide2_3",
		"intro.slide2_4", "intro.slide2_5", "intro.slide2_6",
		"intro.slide2_7", "intro.slide2_8", "intro.slide3_1",
		"intro.slide3_2", "intro.slide3_3", "intro.slide3_4",
		"intro.slide3_5", "intro.slide4_1", "intro.slide4_2"
	};
	for (int i = 0; i < kIntroTextCount; ++i) {
		if (table.contains(slideKeys[i])) {
			INTRO_SLIDE_EN[i] = table[slideKeys[i]].en;
			INTRO_SLIDE_JA[i] = table[slideKeys[i]].ja;
		}
	}
}

FMTownsResources::FMTownsResources() {
	INTRO_HEADER_EN = "";
	INTRO_HEADER_JA = "";
	loadFromYml();
}

Common::String FMTownsResources::text(const char *key) const {
	Common::HashMap<Common::String, Text>::const_iterator it = _texts.find(key);
	if (it == _texts.end())
		return Common::String();

	const Text &entry = it->_value;
	return fmtUtf8ToSjis(isJapanese() ? entry.ja.c_str() : entry.en.c_str());
}

} // End of namespace Ultima1
} // End of namespace Ultima
