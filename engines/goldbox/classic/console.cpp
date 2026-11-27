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

#include "goldbox/classic/console.h"
#include "goldbox/classic/classic_engine.h"

#include "common/str.h"
#include "common/file.h"
#include "common/system.h"
#include "graphics/paletteman.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/daxblockcontainer.h"
#include "goldbox/gfx/dax_tile.h"
#include "goldbox/gfx/first_person_renderer.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/classic/views/combat_view.h"
#include "goldbox/vm_interface.h"
#include "image/bmp.h"

namespace {

static const uint32 kColorBlack = 0;
static const uint32 kColorGrid = 1;
static const uint32 kColorRoom = 8;
static const uint32 kColorWall = 7;
static const uint32 kColorCursor = 15;
static const uint32 kDoorColors[4] = {0, 15, 14, 12};

static const byte kEgaPalette[16 * 3] = {
	0x00,0x00,0x00, 0x00,0x00,0xAA, 0x00,0xAA,0x00, 0x00,0xAA,0xAA,
	0xAA,0x00,0x00, 0xAA,0x00,0xAA, 0xAA,0x55,0x00, 0xAA,0xAA,0xAA,
	0x55,0x55,0x55, 0x55,0x55,0xFF, 0x55,0xFF,0x55, 0x55,0xFF,0xFF,
	0xFF,0x55,0x55, 0xFF,0x55,0xFF, 0xFF,0xFF,0x55, 0xFF,0xFF,0xFF
};

// Pictures are dumped with the active screen palette (EGA or Amiga).
static void writePicBMP(Common::DumpFile &outFile,
		const Goldbox::Gfx::Pic &pic) {
	byte pal[32 * 3];
	g_system->getPaletteManager()->grabPalette(pal, 0, 32);
	Image::writeBMP(outFile, pic, pal, 32);
}

static void blitPic(Graphics::Screen *screen, const Goldbox::Gfx::Pic *pic,
		int x, int y) {
	if (!screen || !pic)
		return;
	pic->draw(screen, x, y);
}

static void renderGeoMap(Graphics::Screen *screen, Goldbox::Surface &surface,
		const Goldbox::Data::DaxBlockGeo &geo, uint16 cursorX,
		uint16 cursorY, uint8 cursorDir, uint8 mapId) {
	const int cellSize = 10;
	const int wallThickness = 2;
	const int mapLeft = 8;
	const int mapTop = 8;
	const int mapSizePx = Goldbox::Data::DaxBlockGeo::GRID_SIZE * cellSize;
	const int infoCharX = 24;

	screen->fillRect(Common::Rect(0, 0, screen->w, screen->h), kColorBlack);

	for (int row = 0; row < Goldbox::Data::DaxBlockGeo::GRID_SIZE; ++row) {
		for (int col = 0; col < Goldbox::Data::DaxBlockGeo::GRID_SIZE; ++col) {
			const int x = mapLeft + col * cellSize;
			const int y = mapTop + row * cellSize;
			const Goldbox::Data::DaxBlockGeo::MapCell cell = geo.cellAt(row, col);

			uint32 fill = (cell.event != 0) ? 2 : kColorRoom;
			screen->fillRect(Common::Rect(x, y, x + cellSize, y + cellSize), fill);

			if (cell.wallType[Goldbox::Data::DaxBlockGeo::NORTH] != 0)
				screen->fillRect(Common::Rect(x, y, x + cellSize, y + wallThickness),
					kColorWall);
			if (cell.wallType[Goldbox::Data::DaxBlockGeo::EAST] != 0)
				screen->fillRect(Common::Rect(x + cellSize - wallThickness, y,
					x + cellSize, y + cellSize), kColorWall);
			if (cell.wallType[Goldbox::Data::DaxBlockGeo::SOUTH] != 0)
				screen->fillRect(Common::Rect(x, y + cellSize - wallThickness,
					x + cellSize, y + cellSize), kColorWall);
			if (cell.wallType[Goldbox::Data::DaxBlockGeo::WEST] != 0)
				screen->fillRect(Common::Rect(x, y, x + wallThickness, y + cellSize),
					kColorWall);

			for (int dir = 0; dir < 4; ++dir) {
				const uint8 doorState = cell.doorState[dir];
				if (doorState == 0)
					continue;

				switch (dir) {
				case Goldbox::Data::DaxBlockGeo::NORTH:
					screen->fillRect(Common::Rect(x + 2, y, x + cellSize - 2,
						y + wallThickness), kDoorColors[doorState]);
					break;
				case Goldbox::Data::DaxBlockGeo::EAST:
					screen->fillRect(Common::Rect(x + cellSize - wallThickness,
						y + 2, x + cellSize, y + cellSize - 2),
						kDoorColors[doorState]);
					break;
				case Goldbox::Data::DaxBlockGeo::SOUTH:
					screen->fillRect(Common::Rect(x + 2,
						y + cellSize - wallThickness, x + cellSize - 2,
						y + cellSize), kDoorColors[doorState]);
					break;
				case Goldbox::Data::DaxBlockGeo::WEST:
					screen->fillRect(Common::Rect(x, y + 2, x + wallThickness,
						y + cellSize - 2), kDoorColors[doorState]);
					break;
				}
			}
		}
	}

	for (int i = 0; i <= Goldbox::Data::DaxBlockGeo::GRID_SIZE; ++i) {
		const int x = mapLeft + i * cellSize;
		const int y = mapTop + i * cellSize;
		screen->drawLine(x, mapTop, x, mapTop + mapSizePx, kColorGrid);
		screen->drawLine(mapLeft, y, mapLeft + mapSizePx, y, kColorGrid);
	}

	if (cursorX < Goldbox::Data::DaxBlockGeo::GRID_SIZE
			&& cursorY < Goldbox::Data::DaxBlockGeo::GRID_SIZE) {
		const int cx = mapLeft + cursorX * cellSize + cellSize / 2;
		const int cy = mapTop + cursorY * cellSize + cellSize / 2;
		screen->drawLine(cx - 3, cy, cx + 3, cy, kColorCursor);
		screen->drawLine(cx, cy - 3, cx, cy + 3, kColorCursor);

		switch ((cursorDir / 2) & 0x03) {
		case 0:
			screen->drawLine(cx, cy, cx, cy - 5, kColorCursor);
			break;
		case 1:
			screen->drawLine(cx, cy, cx + 5, cy, kColorCursor);
			break;
		case 2:
			screen->drawLine(cx, cy, cx, cy + 5, kColorCursor);
			break;
		default:
			screen->drawLine(cx, cy, cx - 5, cy, kColorCursor);
			break;
		}
	}

	surface.writeStringC(0, 0, 15,
		Common::String::format("GEO map %u", (unsigned)mapId));
	surface.writeStringC(infoCharX, 1, 15,
		Common::String::format("pos %u,%u dir %u",
			(unsigned)cursorX, (unsigned)cursorY, (unsigned)cursorDir));
	if (cursorX < Goldbox::Data::DaxBlockGeo::GRID_SIZE
			&& cursorY < Goldbox::Data::DaxBlockGeo::GRID_SIZE) {
		const Goldbox::Data::DaxBlockGeo::MapCell cell =
			geo.cellAt(cursorY, cursorX);
		surface.writeStringC(infoCharX, 3, 10,
			Common::String::format("N:%u E:%u S:%u W:%u",
				(unsigned)cell.wallType[0], (unsigned)cell.wallType[1],
				(unsigned)cell.wallType[2], (unsigned)cell.wallType[3]));
		surface.writeStringC(infoCharX, 4, 10,
			Common::String::format("doors %u %u %u %u",
				(unsigned)cell.doorState[0], (unsigned)cell.doorState[1],
				(unsigned)cell.doorState[2], (unsigned)cell.doorState[3]));
		surface.writeStringC(infoCharX, 5, 10,
			Common::String::format("event %u", (unsigned)cell.event));
	}
	surface.writeStringC(infoCharX, 7, 14,
		"door colors: open/lock/wiz");
	const int legendX = infoCharX * 8;
	screen->fillRect(Common::Rect(legendX, 72, legendX + 12, 80), kDoorColors[1]);
	screen->fillRect(Common::Rect(legendX + 18, 72, legendX + 30, 80),
		kDoorColors[2]);
	screen->fillRect(Common::Rect(legendX + 36, 72, legendX + 48, 80),
		kDoorColors[3]);
}

static void renderWalldefAtlas(Graphics::Screen *screen,
		Goldbox::Surface &surface,
		const Goldbox::Gfx::WallSurfaceSet &surfaceSet, uint8 wallType) {
	screen->fillRect(Common::Rect(0, 0, screen->w, screen->h), kColorBlack);
	surface.writeStringC(0, 0, 15,
		Common::String::format("Wall type %u", (unsigned)wallType));

	struct RegionPlacement {
		Goldbox::Data::WalldefRegionId id;
		const char *label;
		int x;
		int y;
	};

	static const RegionPlacement kRegions[] = {
		{Goldbox::Data::WalldefRegionId::FAR_FORWARD, "far f", 8, 16},
		{Goldbox::Data::WalldefRegionId::FAR_LEFT, "far l", 32, 16},
		{Goldbox::Data::WalldefRegionId::FAR_RIGHT, "far r", 48, 16},
		{Goldbox::Data::WalldefRegionId::FAR_FILLER, "fill", 72, 16},
		{Goldbox::Data::WalldefRegionId::MED_FORWARD, "med f", 8, 64},
		{Goldbox::Data::WalldefRegionId::MED_LEFT, "med l", 40, 64},
		{Goldbox::Data::WalldefRegionId::MED_RIGHT, "med r", 64, 64},
		{Goldbox::Data::WalldefRegionId::CLOSE_FORWARD, "near f", 8, 136},
		{Goldbox::Data::WalldefRegionId::CLOSE_LEFT, "near l", 72, 136},
		{Goldbox::Data::WalldefRegionId::CLOSE_RIGHT, "near r", 96, 136}
	};

	for (uint i = 0; i < ARRAYSIZE(kRegions); ++i) {
		const Goldbox::Gfx::Pic *pic = surfaceSet.region(kRegions[i].id);
		surface.writeStringC(kRegions[i].x / 8, (kRegions[i].y / 8) - 1, 10,
			kRegions[i].label);
		blitPic(screen, pic, kRegions[i].x, kRegions[i].y);
		if (pic)
			screen->frameRect(Common::Rect(kRegions[i].x, kRegions[i].y,
				kRegions[i].x + pic->w, kRegions[i].y + pic->h), kColorGrid);
	}
}

static void renderFpView(Graphics::Screen *screen, Goldbox::Surface &surface,
		const Goldbox::Data::DaxBlockGeo &geo,
		const Goldbox::Gfx::WalldefSlotCache &wallSlots,
		uint16 x, uint16 y, uint8 dir, uint8 mapId) {
	screen->fillRect(Common::Rect(0, 0, screen->w, screen->h), kColorBlack);
	Goldbox::Gfx::FirstPersonRenderer::draw3dWorld(screen, dir, x, y, geo,
		wallSlots);
	surface.writeStringC(0, 0, 15,
		Common::String::format("FP map %u pos %u,%u dir %u",
			(unsigned)mapId, (unsigned)x, (unsigned)y, (unsigned)dir));
	surface.writeStringC(0, 15, 10,
		"Use geo command for top-down verification");
}

static bool parseUintArg(const char *arg, uint &value) {
	if (!arg)
		return false;
	char *endPtr = nullptr;
	long parsed = strtol(arg, &endPtr, 0);
	if (!endPtr || *endPtr != '\0' || parsed < 0)
		return false;
	value = static_cast<uint>(parsed);
	return true;
}

static uint32 calcPicSignature(const Goldbox::Gfx::Pic *pic) {
	if (!pic)
		return 0;

	// FNV-1a over indexed pixels; stable and cheap for diagnostics.
	uint32 hash = 2166136261u;
	for (int y = 0; y < pic->h; ++y) {
		for (int x = 0; x < pic->w; ++x) {
			hash ^= static_cast<uint32>(pic->getPixel(x, y));
			hash *= 16777619u;
		}
	}

	return hash;
}

} // namespace

namespace Goldbox {
namespace Classic {

Console::Console() : Goldbox::Console() {
	registerCmd("font", WRAP_METHOD(Console, cmdFont));
	registerCmd("geo", WRAP_METHOD(Console, cmdGeo));
	registerCmd("walldef", WRAP_METHOD(Console, cmdWalldef));
	registerCmd("fpview", WRAP_METHOD(Console, cmdFpview));
	registerCmd("walldefstate", WRAP_METHOD(Console, cmdWalldefstate));
	registerCmd("dumpPic", WRAP_METHOD(Console, cmdDumpPic));
	registerCmd("dumpIconStore", WRAP_METHOD(Console, cmdDumpIconStore));
	registerCmd("dumpBattlefield", WRAP_METHOD(Console, cmdDumpBattlefield));
	registerCmd("saveasAmiga", WRAP_METHOD(Console, cmdSaveAsAmiga));
	registerCmd("saveasPC", WRAP_METHOD(Console, cmdSaveAsPC));
	registerCmd("saveasPC98", WRAP_METHOD(Console, cmdSaveAsPC98));
}

bool Console::cmdSaveAsAmiga(int argc, const char **argv) {
	return saveAs(argc, argv, Common::kPlatformAmiga);
}

bool Console::cmdSaveAsPC(int argc, const char **argv) {
	return saveAs(argc, argv, Common::kPlatformDOS);
}

bool Console::cmdSaveAsPC98(int argc, const char **argv) {
	return saveAs(argc, argv, Common::kPlatformPC98);
}

bool Console::saveAs(int argc, const char **argv, Common::Platform platform) {
	const char *version = platform == Common::kPlatformAmiga ? "Amiga"
		: platform == Common::kPlatformPC98 ? "PC-98" : "PC";
	if (argc != 2 || strlen(argv[1]) != 1) {
		debugPrintf("Usage: %s <slot A-J>\n", argv[0]);
		debugPrintf("Saves the current game as an original %s save, whichever "
			"version's data is loaded.\n", version);
		return true;
	}

	Common::Path savePath;
	Common::String error;
	if (!g_engine->saveGameSlotAs(argv[1][0], platform, savePath, error)) {
		debugPrintf("Save failed: %s\n", error.c_str());
		return true;
	}
	debugPrintf("Saved slot %c as a %s save in %s\n",
		toupper((unsigned char)argv[1][0]), version,
		savePath.toString(Common::Path::kNativeSeparator).c_str());
	return true;
}

bool Console::cmdFont(int argc, const char **argv) {
	auto *font = g_engine->_font;
	Graphics::Screen *screen = g_engine->getScreen();

	screen->clear();
	for (uint i = 0; i < 177; ++i) {
		font->drawChar(screen, i, (i % 16) * 16, (i / 16) * 16, 255);
	}

	screen->update();
	return false;
}

bool Console::cmdGeo(int argc, const char **argv) {
	Graphics::Screen *screen = g_engine->getScreen();
	if (!screen) {
		debugPrintf("No screen available\n");
		return true;
	}

	uint mapId = g_engine->getLegacySharedRuntimeState().byteMapId;
	uint x = 8;
	uint y = 8;
	uint dir = 0;
	uint16 activeX = 0;
	uint16 activeY = 0;
	uint8 activeDir = 0;
	if (g_engine->getActiveMapPosition(activeX, activeY, activeDir)) {
		x = activeX;
		y = activeY;
		dir = activeDir;
	} else {
		x = 8;
		y = 8;
		dir = 0;
	}

	if (argc >= 2 && !parseUintArg(argv[1], mapId)) {
		debugPrintf("Usage: geo [mapId] [x y dir]\n");
		return true;
	}
	if (argc >= 5) {
		if (!parseUintArg(argv[2], x) || !parseUintArg(argv[3], y)
				|| !parseUintArg(argv[4], dir)) {
			debugPrintf("Usage: geo [mapId] [x y dir]\n");
			return true;
		}
		dir &= 0x07;
	}

	Data::DaxBlockGeo *geo = g_engine->getGeoBlockById((uint8)mapId);
	if (!geo) {
		debugPrintf("GEO block %u not found\n", (unsigned)mapId);
		return true;
	}

	Surface s(*screen, Common::Rect(0, 0, screen->w, screen->h));
	renderGeoMap(screen, s, *geo, (uint16)x, (uint16)y, (uint8)dir,
		(uint8)mapId);
	screen->update();
	debugPrintf("Rendered GEO map %u at %u,%u dir %u\n",
		(unsigned)mapId, (unsigned)x, (unsigned)y, (unsigned)dir);
	return false;
}

bool Console::cmdWalldef(int argc, const char **argv) {
	Graphics::Screen *screen = g_engine->getScreen();
	if (!screen) {
		debugPrintf("No screen available\n");
		return true;
	}

	uint wallType = 1;
	if (argc >= 2 && !parseUintArg(argv[1], wallType)) {
		debugPrintf("Usage: walldef [wallType]\n");
		return true;
	}
	if (wallType == 0 || wallType > 15) {
		debugPrintf("wallType must be 1..15\n");
		return true;
	}

	const Gfx::WallSurfaceSet *surfaceSet =
		g_engine->getWalldefSlotCache().surfaceSetForWallType((uint8)wallType);
	if (!surfaceSet) {
		debugPrintf("No walldef surfaces loaded for wall type %u\n",
			(unsigned)wallType);
		return true;
	}

	Surface s(*screen, Common::Rect(0, 0, screen->w, screen->h));
	renderWalldefAtlas(screen, s, *surfaceSet, (uint8)wallType);
	screen->update();
	debugPrintf("Rendered walldef atlas for wall type %u\n",
		(unsigned)wallType);
	return false;
}

bool Console::cmdFpview(int argc, const char **argv) {
	Graphics::Screen *screen = g_engine->getScreen();
	if (!screen) {
		debugPrintf("No screen available\n");
		return true;
	}

	uint mapId = g_engine->getLegacySharedRuntimeState().byteMapId;
	uint x = 8;
	uint y = 8;
	uint dir = 0;
	uint16 activeX = 0;
	uint16 activeY = 0;
	uint8 activeDir = 0;
	if (g_engine->getActiveMapPosition(activeX, activeY, activeDir)) {
		x = activeX;
		y = activeY;
		dir = activeDir;
	} else {
		x = 8;
		y = 8;
		dir = 0;
	}

	if (argc >= 2 && !parseUintArg(argv[1], mapId)) {
		debugPrintf("Usage: fpview [mapId] [x y dir]\n");
		return true;
	}
	if (argc >= 5) {
		if (!parseUintArg(argv[2], x) || !parseUintArg(argv[3], y)
				|| !parseUintArg(argv[4], dir)) {
			debugPrintf("Usage: fpview [mapId] [x y dir]\n");
			return true;
		}
		if (dir <= 3)
			dir *= 2;
		else
			dir &= 0x07;
	}

	Data::DaxBlockGeo *geo = g_engine->getGeoBlockById((uint8)mapId);
	if (!geo) {
		debugPrintf("GEO block %u not found\n", (unsigned)mapId);
		return true;
	}

	Surface s(*screen, Common::Rect(0, 0, screen->w, screen->h));
	renderFpView(screen, s, *geo, g_engine->getWalldefSlotCache(),
		(uint16)x, (uint16)y, (uint8)dir, (uint8)mapId);
	screen->update();
	debugPrintf("Rendered first-person preview for map %u at %u,%u dir %u\n",
		(unsigned)mapId, (unsigned)x, (unsigned)y, (unsigned)dir);
	return false;
}

bool Console::cmdWalldefstate(int argc, const char **argv) {
	const Gfx::Tile8x8Cache &tileCache = g_engine->getTileCache();
	uint32 totalLoadedTiles = 0;
	uint loadedTileSlots = 0;

	debugPrintf("Tile cache slot state (slots 0 and 4 are fixed):\n");
	for (int slot = 0; slot < Gfx::Tile8x8Cache::kSlotCount; ++slot) {
		const Gfx::DaxTile *tiles = tileCache.getSlot(slot);
		const bool fixedSlot = (slot == 0 || slot == 4);
		const uint16 firstId =
			Gfx::Tile8x8Cache::firstGlobalTileIdForSlot(slot);
		const uint16 lastId =
			Gfx::Tile8x8Cache::lastGlobalTileIdForSlot(slot);

		if (!tiles) {
			debugPrintf("  tile slot %d%s: empty (global %u-%u)\n",
				slot, fixedSlot ? " [fixed]" : "",
				(unsigned)firstId, (unsigned)lastId);
			continue;
		}

		const uint32 tileCount = tiles->getTileCount();
		totalLoadedTiles += tileCount;
		++loadedTileSlots;
		debugPrintf("  tile slot %d%s: loaded (%u tiles, global %u-%u)\n",
			slot, fixedSlot ? " [fixed]" : "", (unsigned)tileCount,
			(unsigned)firstId, (unsigned)lastId);
	}

	debugPrintf("  tile totals: %u/%u slots loaded, %u tiles loaded\n",
		(unsigned)loadedTileSlots,
		(unsigned)Gfx::Tile8x8Cache::kSlotCount,
		(unsigned)totalLoadedTiles);

	debugPrintf("Runtime walldef slot state:\n");
	for (int slot = 1; slot <= 3; ++slot) {
		DebugWallSetState state;
		if (!g_engine->getDebugWallSetState(slot, state)) {
			debugPrintf("  slot %d: unavailable\n", slot);
			continue;
		}

		if (!state.loaded) {
			debugPrintf("  slot %d: empty\n", slot);
			continue;
		}

		const Gfx::DaxTile *slotTiles = tileCache.getSlot(slot);
		const uint32 slotTileCount = slotTiles ? slotTiles->getTileCount() : 0;

		debugPrintf("  slot %d: walldef=%u tile8x8=%u chunk=%u tiles=%u\n",
			slot,
			(unsigned)state.walldefBlockId,
			(unsigned)state.tileBlockId,
			(unsigned)state.chunkIndex,
			(unsigned)slotTileCount);
	}

	return true;
}

bool Console::cmdDumpPic(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Usage: dumpPic <blockId> [container]\n");
		debugPrintf("  container: PIC (default), HEAD, BODY, CPIC, TITLE,\n");
		debugPrintf("  CBODY, CHEAD, COMSPR, 8X8D, SQRPACI, WILDCOM\n");
		return true;
	}

	uint blockId = 0;
	if (!parseUintArg(argv[1], blockId)) {
		debugPrintf("Invalid block ID\n");
		return true;
	}

	Common::String containerName = "PIC";
	if (argc >= 3)
		containerName = argv[2];
	containerName.toUppercase();

	::Goldbox::Data::DaxBlockContainer *container = nullptr;
	if (containerName == "PIC")
		container = &g_engine->getDaxPic();
	else if (containerName == "HEAD")
		container = &g_engine->getDaxHead();
	else if (containerName == "BODY")
		container = &g_engine->getDaxBody();
	else if (containerName == "CPIC")
		container = &g_engine->getDaxCPic();
	else if (containerName == "TITLE")
		container = &g_engine->getDaxTitle();
	else if (containerName == "CBODY")
		container = &g_engine->getDaxCBody();
	else if (containerName == "CHEAD")
		container = &g_engine->getDaxCHead();
	else if (containerName == "COMSPR")
		container = &g_engine->getDaxComSpr();
	else if (containerName == "8X8D")
		container = &g_engine->getDax8x8d();
	else if (containerName == "SQRPACI")
		container = &g_engine->getDaxSqrpaci();
	else if (containerName == "WILDCOM")
		container = &g_engine->getDaxWildcom();
	else {
		debugPrintf("Unknown container: %s\n", containerName.c_str());
		return true;
	}

	::Goldbox::Data::DaxBlock *rawBlock = container->getBlockById((uint8)blockId);
	if (!rawBlock) {
		debugPrintf("Block %u not found in %s\n", blockId, containerName.c_str());
		return true;
	}

	if (containerName == "PIC") {
		// PIC container uses EGAPIC (DaxBlockSprit with XOR decode).
		::Goldbox::Data::DaxBlockSprit *spritBlock =
			dynamic_cast< ::Goldbox::Data::DaxBlockSprit *>(rawBlock);
		if (!spritBlock || spritBlock->frameCount() < 1) {
			debugPrintf("Block %u: failed to decode as EGAPIC\n", blockId);
			return true;
		}

		const ::Goldbox::Data::DaxBlockSprit::FrameInfo *f0 = spritBlock->frameInfo(0);
		debugPrintf("%s block %u: %dx%d frameCount=%d (EGAPIC)\n",
			containerName.c_str(), blockId,
			f0 ? (int)f0->width : 0, f0 ? (int)f0->height : 0,
			spritBlock->frameCount());

		for (int f = 0; f < spritBlock->frameCount(); ++f) {
			::Goldbox::Gfx::Pic *pic = ::Goldbox::Gfx::Pic::readEgaPicFrame(spritBlock, f);
			if (!pic) {
				debugPrintf("  frame %d: decode failed\n", f);
				continue;
			}

			Common::String filename = Common::String::format("%s_%u_frame%d.bmp",
				containerName.c_str(), blockId, f);
			Common::DumpFile outFile;
			if (outFile.open(Common::Path(filename))) {
				writePicBMP(outFile, *pic);
				outFile.close();
				debugPrintf("  frame %d: saved %s (%dx%d)\n", f, filename.c_str(),
					pic->w, pic->h);
			} else {
				debugPrintf("  frame %d: failed to open %s\n", f, filename.c_str());
			}
			delete pic;
		}
	} else {
		// HEAD, BODY, CPIC, TITLE use old DaxBlockPic format.
		::Goldbox::Data::DaxBlockPic *picBlock =
			dynamic_cast< ::Goldbox::Data::DaxBlockPic *>(rawBlock);
		if (!picBlock) {
			debugPrintf("Block %u is not a PIC block\n", blockId);
			return true;
		}

		const int width = picBlock->width;
		const int height = picBlock->height;
		const int dataSize = (int)picBlock->_data.size();
		debugPrintf("%s block %u: %dx%d frameCount=%d dataSize=%d\n",
			containerName.c_str(), blockId, width, height,
			picBlock->frameCount, dataSize);

		if (width <= 0 || height <= 0) {
			debugPrintf("Invalid dimensions\n");
			return true;
		}

		const int frames = dataSize / ((width * height) / 2);
		for (int f = 0; f < frames && f < 16; ++f) {
			::Goldbox::Gfx::Pic *pic = ::Goldbox::Gfx::Pic::readFrame(picBlock, f);
			if (!pic) {
				debugPrintf("  frame %d: decode failed\n", f);
				continue;
			}

			Common::String filename = Common::String::format("%s_%u_frame%d.bmp",
				containerName.c_str(), blockId, f);
			Common::DumpFile outFile;
			if (outFile.open(Common::Path(filename))) {
				writePicBMP(outFile, *pic);
				outFile.close();
				debugPrintf("  frame %d: saved %s (%dx%d)\n", f, filename.c_str(),
					pic->w, pic->h);
			} else {
				debugPrintf("  frame %d: failed to open %s\n", f, filename.c_str());
			}
			delete pic;
		}
	}

	return true;
}

bool Console::cmdDumpIconStore(int argc, const char **argv) {
	(void)argc; (void)argv;

	Gfx::IconManager *mgr = VmInterface::getIconManager();
	if (!mgr) {
		debugPrintf("IconManager not available\n");
		return true;
	}

	// Layout: 16 columns x 8 rows = 128 slots, each icon 24x24 px
	// Plus 1px border between icons for visibility
	const int kCols = 16;
	const int kRows = 8;
	const int kIconW = 24;
	const int kIconH = 24;
	const int kPad = 1;
	const int gridW = kCols * (kIconW + kPad) + kPad;
	const int gridH = kRows * (kIconH + kPad) + kPad;

	Graphics::ManagedSurface grid(gridW, gridH);
	grid.clear(0);

	int populated = 0;
	for (int slot = 0; slot < 128; ++slot) {
		const Gfx::Pic *pic = mgr->getPic(static_cast<uint8>(slot));
		if (!pic)
			continue;

		int col = slot % kCols;
		int row = slot / kCols;
		int px = kPad + col * (kIconW + kPad);
		int py = kPad + row * (kIconH + kPad);
		pic->draw(&grid, px, py);
		++populated;
	}

	Common::DumpFile outFile;
	Common::String filename("icon_store_dump.bmp");
	if (outFile.open(Common::Path(filename))) {
		Image::writeBMP(outFile, grid, kEgaPalette, 16);
		outFile.close();
		debugPrintf("Dumped %d icons to %s (%dx%d)\n",
			populated, filename.c_str(), gridW, gridH);
	} else {
		debugPrintf("Failed to open %s for writing\n", filename.c_str());
	}

	return true;
}

bool Console::cmdDumpBattlefield(int argc, const char **argv) {
	Common::String baseName = "battlefield_dump";
	if (argc >= 2 && argv[1] && *argv[1])
		baseName = argv[1];

	UIElement *combatElem = g_engine->findView("Combat");
	Views::CombatView *combatView =
		dynamic_cast<Views::CombatView *>(combatElem);

	// Prefer live combat view tilemap. Fallback to legacy engine cache.
	const Gfx::BattlefieldTilemap *tilemap = nullptr;
	if (combatView)
		tilemap = &combatView->debugTilemap();
	else
		tilemap = &g_engine->getBattlefield();

	if (!tilemap || !tilemap->isBuilt()) {
		debugPrintf("No active battlefield render. Enter combat first.\n");
		return true;
	}

	const Graphics::ManagedSurface *surface = tilemap->getSurface();
	Common::DumpFile outFile;
	Common::String filename = baseName + ".bmp";
	if (outFile.open(Common::Path(filename))) {
		Image::writeBMP(outFile, *surface, kEgaPalette, 16);
		outFile.close();
		debugPrintf("Dumped battlefield to %s (%dx%d)\n",
			filename.c_str(), surface->w, surface->h);
	} else {
		debugPrintf("Failed to open %s for writing\n", filename.c_str());
	}

	if (!combatView) {
		debugPrintf("Combat view not available; skipped map data dump.\n");
		return true;
	}

	const Combat::BattlefieldMap &map = combatView->debugBattlefieldMap();
	const Gfx::CombatTileCache &tileCache = combatView->debugTileCache();
	const Combat::TilePropertyProvider *tileProps =
		map.getTilePropertyProvider();

	int gfxRefCount[Gfx::CombatTileCache::MAX_TILES];
	memset(gfxRefCount, 0, sizeof(gfxRefCount));

	Common::String textName = baseName + ".txt";
	Common::DumpFile textFile;
	if (!textFile.open(Common::Path(textName))) {
		debugPrintf("Failed to open %s for writing\n", textName.c_str());
		return true;
	}

	auto writeLine = [&](const Common::String &line) {
		textFile.write(line.c_str(), line.size());
		textFile.write("\n", 1);
	};

	writeLine("Battlefield data dump");
	writeLine(Common::String::format("size: %dx%d",
		Combat::BattlefieldMap::kPlayfieldCols,
		Combat::BattlefieldMap::kPlayfieldRows));
	writeLine(Common::String::format(
		"viewportStart: %u,%u  viewportSizeFlag: %u",
		(unsigned)map.getViewportStart().col,
		(unsigned)map.getViewportStart().row,
		(unsigned)map.getSize()));
	writeLine(Common::String::format(
		"center: %d,%d  isDungeon: %s  targetCursor: %s  ignoreWalls: %s",
		(int)map.getCenter().x, (int)map.getCenter().y,
		map.isDungeon() ? "yes" : "no",
		map.getTargetCursor() ? "yes" : "no",
		map.getIgnoreWalls() ? "yes" : "no"));
	writeLine(Common::String::format("dirtyCount: %d", map.getDirtyCount()));
	writeLine("");

	writeLine("RAW TILE MAP (00 = empty, values are 1-based raw map bytes)");
	for (int row = 0; row < Combat::BattlefieldMap::kPlayfieldRows; ++row) {
		Common::String line = Common::String::format("r%02d:", row);
		for (int col = 0; col < Combat::BattlefieldMap::kPlayfieldCols; ++col) {
			const uint8 raw = map.getRawTile(TilePos((uint8)col, (uint8)row));
			line += Common::String::format(" %02X", (unsigned)raw);
		}
		writeLine(line);
	}

	writeLine("");
	writeLine("GFX SLOT MAP (-- = empty, values are icon slot IDs)");
	for (int row = 0; row < Combat::BattlefieldMap::kPlayfieldRows; ++row) {
		Common::String line = Common::String::format("r%02d:", row);
		for (int col = 0; col < Combat::BattlefieldMap::kPlayfieldCols; ++col) {
			const uint8 raw = map.getRawTile(TilePos((uint8)col, (uint8)row));
			if (raw == 0) {
				line += " --";
				continue;
			}

			const uint8 tileId = static_cast<uint8>(raw - 1);
			uint8 gfxId = tileId;
			if (tileProps && tileId < tileProps->getTilePropCount())
				gfxId = tileProps->getGfxID(tileId);

			if (gfxId < Gfx::CombatTileCache::MAX_TILES)
				gfxRefCount[gfxId]++;

			line += Common::String::format(" %02X", (unsigned)gfxId);
		}
		writeLine(line);
	}

	writeLine("");
	writeLine("CACHE SLOT SIGNATURES (slot: refs present sig)");

	uint32 slotSig[Gfx::CombatTileCache::MAX_TILES];
	bool slotHasPic[Gfx::CombatTileCache::MAX_TILES];
	for (int slot = 0; slot < Gfx::CombatTileCache::MAX_TILES; ++slot) {
		const Gfx::Pic *pic = tileCache.getTile(static_cast<uint8>(slot));
		slotHasPic[slot] = (pic != nullptr);
		slotSig[slot] = calcPicSignature(pic);

		if (!slotHasPic[slot] && gfxRefCount[slot] == 0)
			continue;

		writeLine(Common::String::format("slot %02d: refs=%3d %s sig=%08X",
			slot,
			gfxRefCount[slot],
			slotHasPic[slot] ? "present" : "missing",
			(unsigned)slotSig[slot]));
	}

	int referencedSlots = 0;
	int referencedPresent = 0;
	int referencedUnique = 0;
	uint32 uniqueSig[Gfx::CombatTileCache::MAX_TILES];

	for (int slot = 0; slot < Gfx::CombatTileCache::MAX_TILES; ++slot) {
		if (gfxRefCount[slot] <= 0)
			continue;

		referencedSlots++;
		if (!slotHasPic[slot])
			continue;

		referencedPresent++;
		bool seen = false;
		for (int i = 0; i < referencedUnique; ++i) {
			if (uniqueSig[i] == slotSig[slot]) {
				seen = true;
				break;
			}
		}
		if (!seen)
			uniqueSig[referencedUnique++] = slotSig[slot];
	}

	writeLine("");
	writeLine(Common::String::format(
		"cache summary: referencedSlots=%d referencedPresent=%d "
		"uniqueReferencedSignatures=%d",
		referencedSlots, referencedPresent, referencedUnique));

	// --- Occupation map ---
	const Combat::CombatantTable &table = combatView->debugCombatantTable();
	const int partyCount = combatView->debugPartyCount();
	const int combatantCount = table.getCount();

	static const int OCC_ROWS = 25;
	static const int OCC_COLS = 50;
	char occGrid[OCC_ROWS][OCC_COLS][4];
	for (int r = 0; r < OCC_ROWS; r++)
		for (int c = 0; c < OCC_COLS; c++)
			Common::strlcpy(occGrid[r][c], "  ", sizeof(occGrid[r][c]));

	int enemySeq = 0;
	for (int i = 0; i < combatantCount; i++) {
		uint8 oCol = table.getTileCol(i);
		uint8 oRow = table.getTileRow(i);
		Common::String label;
		if (i < partyCount)
			label = Common::String::format("p%d", i + 1);
		else
			label = Common::String::format("%02d", ++enemySeq);
		if (table.getSize(i) == 0) {
			// Failed/downed placement — log but don't put on map
			writeLine(Common::String::format(
				"  %s: placement failed (size=0)", label.c_str()));
			continue;
		}
		if (oCol >= OCC_COLS || oRow >= OCC_ROWS)
			continue;
		if (occGrid[oRow][oCol][0] != ' ' || occGrid[oRow][oCol][1] != ' ') {
			writeLine(Common::String::format(
				"  BASE TILE COLLISION at (%d,%d): %s overwritten by %s",
				(int)oCol, (int)oRow, occGrid[oRow][oCol], label.c_str()));
		}
		Common::strlcpy(occGrid[oRow][oCol], label.c_str(),
			sizeof(occGrid[oRow][oCol]));
	}

	int placedParty = 0, placedEnemy = 0;
	for (int i = 0; i < combatantCount; i++) {
		if (table.getSize(i) == 0) continue;
		if (i < partyCount) placedParty++; else placedEnemy++;
	}
	writeLine("");
	writeLine(Common::String::format(
		"OCCUPATION MAP (p1..p8=party, 01..63=enemy) "
		"placed: party=%d/%d enemies=%d/%d total=%d",
		placedParty, partyCount,
		placedEnemy, combatantCount - partyCount,
		combatantCount));
	writeLine("  (total = table entries added by placeAll = roster size passed to combat)");
	Common::String occHeader = "     ";
	for (int c = 0; c < OCC_COLS; c++)
		occHeader += Common::String::format("%02d ", c);
	writeLine(occHeader);
	for (int r = 0; r < OCC_ROWS; r++) {
		Common::String line = Common::String::format("r%02d: ", r);
		for (int c = 0; c < OCC_COLS; c++) {
			line += occGrid[r][c];
			line += ' ';
		}
		writeLine(line);
	}

	textFile.close();
	debugPrintf("Dumped battlefield data to %s\n", textName.c_str());

	return true;
}

} // namespace Classic
} // namespace Goldbox
