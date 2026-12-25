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


#ifndef ULTIMA_ULTIMA1_GFX_FMT_FMTOWNS_RESOURCES_H
#define ULTIMA_ULTIMA1_GFX_FMT_FMTOWNS_RESOURCES_H

#include "common/config-manager.h"
#include "common/language.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/str.h"
#include "common/array.h"

namespace Ultima {
namespace Ultima1 {

/**
 * Texts of the FM Towns version in English and Japanese, from strings_fmt.yml.
 * The file has the ExtFont characters (0xEB 0xNN in the original) in braces.
 * Here they are U+E000 to U+E0FF.
 */
class FMTownsResources {
public:
	static bool isJapanese() {
		return Common::parseLanguage(ConfMan.get("language")) == Common::JA_JPN;
	}

	/**
	 * Returns the en or ja string based on the active ScummVM language setting.
	 * The English one is also used if there is no Japanese one.
	 */
	static const char *str(const char *en, const char *ja) {
		if (isJapanese() && ja && *ja)
			return ja;
		return en;
	}

	// --- Intro ---
	const char *INTRO_HEADER_EN;
	const char *INTRO_HEADER_JA;

	// --- Intro slide text (UTF-8), in the order the intro script prints them ---
	enum { kIntroTextCount = 21 };
	Common::String INTRO_SLIDE_EN[kIntroTextCount];
	Common::String INTRO_SLIDE_JA[kIntroTextCount];

	FMTownsResources();

	/** True if the string file has the text */
	bool hasText(const char *key) const { return _texts.contains(key); }

	/**
	 * Text of a "section.key" of the string file in the active language,
	 * as Shift-JIS for the text boxes. Empty if there is none: the original
	 * leaves some lines blank in one of the languages.
	 */
	Common::String text(const char *key) const;

private:
	struct Text {
		Common::String en, ja;
	};
	Common::HashMap<Common::String, Text> _texts;

	// Backing storage for INTRO_HEADER_EN/JA pointers
	Common::String _introHeaderEn;
	Common::String _introHeaderJa;
	void loadFromYml();
};

} // End of namespace Ultima1
} // End of namespace Ultima

#endif
