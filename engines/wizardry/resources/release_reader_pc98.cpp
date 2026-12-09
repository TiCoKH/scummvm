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
#include "common/config-manager.h"
#include "common/textconsole.h"
#include "wizardry/resources/release_reader.h"
#include "wizardry/detection.h"
#include "wizardry/gfx/wide_font.h"
#include "wizardry/data/format/message_format.h"
#include "wizardry/resources/title_image.h"

namespace Wizardry {

Pc98Reader::~Pc98Reader() {
	delete _kanjiFont;
}

bool Pc98Reader::prefersHighSet() const {
	return !ConfMan.hasKey("hires") || ConfMan.getBool("hires");
}

void Pc98Reader::openText(MessageData &messages, TextSetup &setup) {
	// The kana text where the release has it and the game option asks for
	// it. Its two-byte characters are drawn from the character set, as the
	// PC-98 driver does; the English text of the PC-98 has some too.
	const int language = ConfMan.hasKey("text_language") ? ConfMan.getInt("text_language") : kTextEnglish;
	bool kanji = _profile.kanjiText && language == kTextKanji;
	const bool kana = _profile.kanaText && (language == kTextKana || language == kTextKanji);

	// Kanji needs a font of them; without one the kana text is shown
	if (kanji && !_kanjiFont) {
#ifdef USE_SJIS
		_kanjiFont = createPC98WideFont();
#endif
		if (!_kanjiFont) {
			warning("No kanji font (FONT.ROM, FONT.BMP or SJIS.FNT): showing the kana text");
			kanji = false;
		}
	}

	const char *name = kanji ? _profile.kanjiText : (kana ? _profile.kanaText : _profile.asciiText);
	if (!MessageFormat::openOriginal(name, _profile.huffman, messages))
		error("Could not load the messages from %s", name);

	setup.wideFont = kanji ? _kanjiFont : nullptr;
	setup.kana = kanji || kana;
	// The driver of every game reads two-byte characters
	setup.coding = TileScreen::kShiftJis;

	// The title is shown before the original asks for a language, so its
	// lines always come from the ASCII text
	MessageData ascii;
	const MessageData *source = &messages;
	if ((kana || kanji) && MessageFormat::openOriginal(_profile.asciiText, _profile.huffman, ascii))
		source = &ascii;
	for (int i = 0; i < TextSetup::kTitleLines; ++i)
		setup.titleLines[i] = source->get(TextSetup::kTitleFirst + i);
}

bool Pc98Reader::openTitle(const GfxSet &gfx, TileImage &image) const {
	// Whole rows. The driver copies them into the red plane alone (segment
	// B000h, driver offset 0x1930), so a set bit is colour 2: red. II and
	// III have the same driver code, moved.
	const TitleFormat format = { 0, 80, 2 };
	return loadTitleImage(gfx, format, image);
}

} // End of namespace Wizardry
