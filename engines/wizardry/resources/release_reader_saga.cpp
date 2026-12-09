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

#include "wizardry/resources/release_reader.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "wizardry/data/format/saga_format.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/items.h"
#include "wizardry/game/party.h"
#include "wizardry/gfx/psx_font.h"
#include "wizardry/resources/mtm_file.h"
#include "wizardry/resources/psx_picture.h"
#include "wizardry/resources/charset.h"
#include "wizardry/data/format/message_format.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

namespace {

enum Pattern {
	kStripes,   // every other column
	kChecker
};

/**
 * A glyph of the maze view: a pattern on one side of a line, and the line.
 * The line runs from height start / 2 on the left to end / 2 on the right.
 */
struct Wedge {
	byte glyph;
	byte start, end;
	bool below;
	byte pattern;
};

const Wedge WEDGES[] = {
	{ 0x61, 2, 0, true, kStripes }, { 0x63, 0, 2, true, kStripes },
	{ 0x64, 0, 2, false, kStripes }, { 0x65, 2, 0, false, kStripes },
	{ 0x66, 2, 0, true, kChecker }, { 0x68, 0, 2, true, kChecker },
	{ 0x69, 0, 2, false, kChecker }, { 0x6a, 2, 0, false, kChecker },
	{ 0x6b, 2, 1, true, kStripes }, { 0x6c, 1, 0, true, kStripes },
	{ 0x6d, 0, 1, true, kStripes }, { 0x6e, 1, 2, true, kStripes },
	{ 0x6f, 0, 1, false, kStripes }, { 0x70, 1, 2, false, kStripes },
	{ 0x71, 2, 1, false, kStripes }, { 0x72, 1, 0, false, kStripes },
	{ 0x73, 2, 1, true, kChecker }, { 0x74, 1, 0, true, kChecker },
	{ 0x75, 0, 1, true, kChecker }
};

bool patternAt(uint pattern, uint x, uint y) {
	return pattern == kStripes ? !(x & 1) : !((x + y) & 1);
}

void drawWedge(const Wedge &wedge, byte *dst, uint w, uint h) {
	for (uint x = 0; x < w; ++x) {
		// The line at the middle of the column is at h * line / (4 w)
		const uint line = h * ((2 * w - 2 * x - 1) * wedge.start + (2 * x + 1) * wedge.end);
		for (uint y = 0; y < h; ++y) {
			const uint at = (2 * y + 1) * 2 * w;
			const bool inside = wedge.below ? at >= line : at <= line;
			if (inside && patternAt(wedge.pattern, x, y))
				dst[y * w + x] = 1;
		}
		dst[MIN<uint>(h - 1, line / (4 * w)) * w + x] = 1;
	}
}

enum Side {
	kSideTop = 1,
	kSideBottom = 2,
	kSideLeft = 4,
	kSideRight = 8
};

void drawSides(uint sides, uint thickness, byte *dst, uint w, uint h) {
	for (uint y = 0; y < h; ++y) {
		for (uint x = 0; x < w; ++x) {
			if (((sides & kSideTop) && y < thickness) || ((sides & kSideBottom) && y >= h - thickness) ||
					((sides & kSideLeft) && x < thickness) || ((sides & kSideRight) && x >= w - thickness))
				dst[y * w + x] = 1;
		}
	}
}

} // End of anonymous namespace

SagaReader::~SagaReader() {
	delete _font;
}

bool SagaReader::openCharSet(const GfxSet &gfx, CharSet &charset) const {
	enum {
		kGlyphs = 512,
		kFrameThickness = 2,
		kDoorEdge = 0x80
	};
	// Window frames 1 to 8 from the top left, then the edges of walls
	static const byte FRAMES[] = {
		kSideTop | kSideLeft, kSideTop, kSideTop | kSideRight, kSideLeft,
		kSideRight, kSideBottom | kSideLeft, kSideBottom, kSideBottom | kSideRight
	};
	static const byte EDGES[] = { kSideBottom, kSideTop, kSideLeft, kSideRight };
	static const byte PATTERNS[][2] = { { 0x60, kChecker }, { 0x62, kStripes }, { 0x67, kChecker } };

	PsxFont font;
	charset.create(gfx.tileW, gfx.tileH, 0);
	if (!gfx.charset || !font.open(gfx.charset))
		return false;

	const uint w = gfx.tileW, h = gfx.tileH;
	charset.create(gfx.tileW, gfx.tileH, kGlyphs);

	// Single characters: the narrow ones of the font, for what is not text
	// (strings are drawn from the font in half tiles). The maze takes the
	// codes of the small letters.
	for (uint c = 0x21; c < 0x7f; ++c)
		font.drawNarrow(c, charset.glyphPixels(c), w, w, h);

	// The disc has no glyphs for frames and the maze view: they are drawn
	// as lines and patterns of the same shape as those of the IBM-PC
	for (uint i = 0; i < ARRAYSIZE(FRAMES); ++i)
		drawSides(FRAMES[i], kFrameThickness, charset.glyphPixels(1 + i), w, h);
	for (uint i = 0; i < ARRAYSIZE(EDGES); ++i)
		drawSides(EDGES[i], 1, charset.glyphPixels(9 + i), w, h);

	byte *slantA = charset.glyphPixels(13), *slantB = charset.glyphPixels(14);
	for (uint x = 0; x < w; ++x) {
		slantA[(w - 1 - x) * h / w * w + x] = 1;
		slantB[x * h / w * w + x] = 1;
	}

	for (uint i = 0; i < ARRAYSIZE(PATTERNS); ++i) {
		byte *g = charset.glyphPixels(PATTERNS[i][0]);
		memset(g, 0, w * h);
		for (uint y = 0; y < h; ++y) {
			for (uint x = 0; x < w; ++x)
				g[y * w + x] = patternAt(PATTERNS[i][1], x, y) ? 1 : 0;
		}
	}

	for (uint i = 0; i < ARRAYSIZE(WEDGES); ++i) {
		byte *g = charset.glyphPixels(WEDGES[i].glyph);
		memset(g, 0, w * h);
		drawWedge(WEDGES[i], g, w, h);
	}

	byte *door = charset.glyphPixels(kDoorEdge);
	for (uint y = 0; y < h; ++y)
		door[y * w] = door[y * w + w / 2] = 1;

	return true;
}

void SagaReader::openText(MessageData &messages, TextSetup &setup) {
	// The text as on the disc, mostly Japanese, in its own font
	if (!_font) {
		_font = new PsxFont();
		if (!_font->open(_profile.low.charset)) {
			delete _font;
			_font = nullptr;
			error("Could not load the font %s", _profile.low.charset);
		}
	}
	if (!DbsMessageFormat(false).open(_profile.asciiText, messages))
		error("Could not load the messages from %s", _profile.asciiText);

	setup.wideFont = _font;
	setup.kana = true;
	setup.coding = TileScreen::kPsxCoding;
	for (int i = 0; i < TextSetup::kTitleLines; ++i)
		setup.titleLines[i] = messages.get(TextSetup::kTitleFirst + i);
}

bool SagaReader::openScenario(ScenarioFile &scenario) const {
	return scenario.openSaga(_profile.scenario);
}

ScenarioFormat *SagaReader::createScenarioFormat() const {
	return new SagaFormat(_profile.game == kWizardry2 || _profile.game == kWizardry3);
}

void SagaReader::completeRoster(Party &party, const ItemList &items) const {
	// The PlayStation works out armour class, hits and saves when it loads
	// a character
	for (uint i = 0; i < party.rosterSize(); ++i)
		Equip::recalc(party.rosterEntry(i), items);
}

bool SagaReader::openMuseumPicture(bool item, uint picture, PsxPicture &out) const {
	// RESOURCE_LoadItemIllustrationAssets and ..MonsterPortraitAssets:
	// packs of 20 items or 5 monsters, numbered from 1
	const uint perPack = item ? 20 : 5;
	const int scenario = _profile.game - kWizardry1 + 1;
	const Common::String name = item ? Common::String::format("WIZ/W%d/IT%d.MTM", scenario, picture / perPack + 1) :
		Common::String::format("WIZ/W%dM/PS%d.MTM", scenario, picture / perPack + 1);

	MtmFile pack;
	Common::Array<byte> data;
	return pack.open(name.c_str()) && pack.entry(picture % perPack, data) && out.load(data);
}

} // End of namespace Wizardry
