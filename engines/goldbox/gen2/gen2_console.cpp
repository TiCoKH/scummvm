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


#include "goldbox/gen2/gen2_console.h"
#include "common/fs.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/engine.h"
#include "goldbox/game_profile.h"
#include "goldbox/gen2/gen2_engine.h"
#include "goldbox/gen2/gen2_saves.h"

namespace Goldbox {
namespace Gen2 {

Console::Console() : Goldbox::Console() {
	registerCmd("checkchar", WRAP_METHOD(Console, cmdCheckChar));
	registerCmd("checksave", WRAP_METHOD(Console, cmdCheckSave));
}

bool Console::cmdCheckSave(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("checksave <slot letter>\n");
		return true;
	}
	Gen2Engine *engine = static_cast<Gen2Engine *>(g_engine);
	const char slot = (char)(argv[1][0] & ~0x20);
	const Common::String fileName = engine->saveFileName(slot);
	Common::FSNode node = findFile(engine->resolveSavePath(), fileName);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		debugPrintf("Cannot open %s\n", fileName.c_str());
		return true;
	}
	Common::Array<byte> original(in->size());
	in->read(original.data(), original.size());

	Common::String error;
	Common::Array<byte> built;
	if (!engine->loadGameSlotX86(slot, error) || !engine->buildGameFile(slot, built)) {
		debugPrintf("%s: %s\n", fileName.c_str(), error.c_str());
		return true;
	}
	int differences = 0;
	for (uint i = 0; i < original.size(); ++i) {
		const byte now = i < built.size() ? built[i] : 0;
		if (now != original[i]) {
			if (differences < 40)
				debugPrintf("0x%04X: %02X -> %02X\n", i, original[i], now);
			++differences;
		}
	}
	debugPrintf("%s: %u party members, %u bytes built, %d differ\n",
		fileName.c_str(), engine->getParty().size(), (uint)built.size(), differences);
	return true;
}

bool Console::cmdCheckChar(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("checkchar <file in the save folder, e.g. CHRDATA1.SAV>\n");
		return true;
	}
	Common::FSNode node(g_engine->resolveSavePath() / argv[1]);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		debugPrintf("Cannot open %s\n", argv[1]);
		return true;
	}
	Common::Array<byte> original(in->size());
	in->read(original.data(), original.size());
	Common::MemoryReadStream source(original.data(), original.size());
	Common::ScopedPtr<Data::ADnDCharacter> character(
		g_engine->profile().createCharacter());
	character->load(source);
	Common::MemoryWriteStreamDynamic written(DisposeAfterUse::YES);
	character->save(written);
	if (written.size() != original.size()) {
		debugPrintf("%s is not a character record\n", argv[1]);
		return true;
	}
	int differences = 0;
	for (uint i = 0; i < original.size(); ++i) {
		const byte now = written.getData()[i];
		if (now != original[i]) {
			debugPrintf("0x%03X: %02X -> %02X\n", i, original[i], now);
			++differences;
		}
	}
	debugPrintf("%s: %s, %u bytes written, %d differ\n", argv[1],
		character->name.c_str(), (uint)written.size(), differences);
	return true;
}

} // namespace Gen2
} // namespace Goldbox
