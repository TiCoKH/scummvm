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

#include "wizardry/resources/dump.h"
#include "common/file.h"
#include "wizardry/resources/charset.h"
#include "wizardry/data/format/message_format.h"
#include "wizardry/resources/picture_file.h"
#include "wizardry/resources/scenario_file.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

/** A new file in the folder "dumps". The caller deletes it. */
static Common::WriteStream *createDump(const Common::String &name) {
	Common::DumpFile *file = new Common::DumpFile();
	if (!file->open(Common::Path("dumps").appendComponent(name), true))
		error("Could not create dumps/%s", name.c_str());
	return file;
}

static void dumpGfxSet(const Profile &profile, const GfxSet &gfx,
		Common::WriteStream &summary) {
	if (!gfx.isPresent())
		return;

	// The first three characters of the file name are "200" or "400"
	const Common::String set(gfx.charset, 3);
	summary.writeString(Common::String::format("set %s: screen %dx%d, tile %dx%d\n",
		set.c_str(), gfx.screenW, gfx.screenH, gfx.tileW, gfx.tileH));

	CharSet charset;
	if (g_engine->getReader()->openCharSet(gfx, charset)) {
		Common::WriteStream *out = createDump("charset_" + set + ".bin");
		for (uint i = 0; i < charset.size(); ++i)
			out->write(charset.glyph(i), gfx.tileW * gfx.tileH);
		delete out;
		summary.writeString(Common::String::format("  %s: %u glyphs\n", gfx.charset, charset.size()));
	} else {
		summary.writeString(Common::String::format("  %s: NOT LOADED\n", gfx.charset));
	}

	PictureFile pictures;
	if (!gfx.pictures) {
		summary.writeString("  no picture file\n");
	} else if (pictures.open(profile, gfx)) {
		Common::WriteStream *out = createDump("pictures_" + set + ".bin");
		TileImage image;
		for (uint id = 1; id <= pictures.size(); ++id) {
			pictures.load(id, image);
			out->write(&image.pixels[0], image.pixels.size());
		}
		delete out;
		summary.writeString(Common::String::format("  %s: %u pictures of %ux%u tiles, %ux%u pixels\n",
			gfx.pictures, pictures.size(), image.cols, image.rows, image.width(), image.height()));
	} else {
		summary.writeString(Common::String::format("  %s: NOT LOADED\n", gfx.pictures));
	}

	TileImage title;
	if (!gfx.title) {
		summary.writeString("  no title file\n");
	} else if (g_engine->getReader()->openTitle(gfx, title)) {
		Common::WriteStream *out = createDump("title_" + set + ".bin");
		out->write(&title.pixels[0], title.pixels.size());
		delete out;
		summary.writeString(Common::String::format("  %s: %ux%u tiles, %ux%u pixels\n",
			gfx.title, title.cols, title.rows, title.width(), title.height()));
	} else {
		summary.writeString(Common::String::format("  %s: NOT LOADED\n", gfx.title));
	}
}

static void dumpMessages(const char *label, const char *name, const char *huffman,
		Common::WriteStream &summary) {
	if (!name)
		return;

	MessageData messages;
	if (!MessageFormat::openOriginal(name, huffman, messages)) {
		summary.writeString(Common::String::format("%s: NOT LOADED\n", name));
		return;
	}

	Common::WriteStream *out = createDump(Common::String::format("messages_%s.txt", label));
	for (uint i = 0; i < messages.size(); ++i) {
		const MessageData::Entry &e = messages.entry(i);
		Common::String line = Common::String::format("%u\t", e.id);
		for (uint j = 0; j < e.text.size(); ++j)
			line += Common::String::format("%02x", (byte)e.text[j]);
		line += '\n';
		out->writeString(line);
	}
	delete out;

	summary.writeString(Common::String::format("%s: %u messages\n", name, messages.size()));
}

static void dumpScenario(const char *name, const char *huffman, bool wizardry5,
		Common::WriteStream &summary) {
	ScenarioFile scenario;
	if (!scenario.open(name, huffman, wizardry5)) {
		summary.writeString(Common::String::format("%s: no table of contents of the known kind\n", name));
		return;
	}

	Common::WriteStream *text = createDump("scenario.txt");
	Common::WriteStream *records = createDump("scenario.bin");

	for (uint j = 0; j < scenario.title().size(); ++j)
		text->writeString(Common::String::format("%02x", (byte)scenario.title()[j]));
	text->writeString("\n");

	uint total = 0;
	for (uint t = 0; t < kRecordTypeCount; ++t) {
		const ScenarioFile::Type &type = scenario.type((RecordType)t);
		uint written = 0;
		if (t == kRecordMazeExtra && !wizardry5)
			break;

		for (uint i = 0; t != kRecordHeader && i < type.count; ++i) {
			const byte *record = scenario.record((RecordType)t, i);
			if (record) {
				records->write(record, type.recordSize);
				++written;
			}
		}

		text->writeString(Common::String::format("%u %u %u %u %u %u %u\n", t, type.perPair,
			type.count, type.third, type.firstBlock, type.recordSize, written));
		total += written;
	}

	delete text;
	delete records;
	summary.writeString(Common::String::format("%s: %u records\n", name, total));
}

void dumpResources(const Profile &profile) {
	Common::WriteStream *summary = createDump("summary.txt");

	dumpGfxSet(profile, profile.low, *summary);
	dumpGfxSet(profile, profile.high, *summary);
	dumpMessages("ascii", profile.asciiText, profile.huffman, *summary);
	dumpMessages("kana", profile.kanaText, profile.huffman, *summary);
	dumpMessages("kanji", profile.kanjiText, profile.huffman, *summary);
	const bool packed = g_engine->getGameType() == kWizardry4 || g_engine->getGameType() == kWizardry5;
	dumpScenario(profile.scenario, packed ? profile.huffman : nullptr, g_engine->getGameType() == kWizardry5,
		*summary);

	delete summary;
}

} // End of namespace Wizardry
