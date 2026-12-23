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

#include "goldbox/curse/curse.h"
#include "common/file.h"
#include "goldbox/curse/curse_console.h"
#include "goldbox/curse/curse_frames.h"
#include "goldbox/curse/curse_saves.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/views/dialogs/curse_character_profile.h"
#include "goldbox/curse/views/views.h"
#include "goldbox/events.h"
#include "goldbox/game_factory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/icon_manager.h"

namespace Goldbox {
namespace Curse {

CurseEngine::CurseEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Gen2::Gen2Engine(syst, gameDesc) {
	setProfile(&_curseProfile);
}

CurseEngine::~CurseEngine() {
	delete _views;
}

GUI::Debugger *CurseEngine::getConsole() {
	return new Console();
}

bool CurseEngine::initializeGameData() {
	Common::File items;
	if (!items.open("items")) {
		warning("Cannot open the ITEMS file");
		return false;
	}
	Engine::gItemProps.load(items);
	items.close();

	if (!_strings.load(profile().stringsFile()))
		error("Failed to open %s", profile().stringsFile());
	return true;
}

bool CurseEngine::loadGameAssets() {
	Surface::setupPalette();

	// DAX families by data disk.
	static const uint16 kAllAreas = 0x7E;  // areas 1-6
	static const uint16 kTownAreas = 0x7C; // areas 2-6
	static const Data::DaxFileManager::Family kFamilies[] = {
		{ Data::DaxFamily::k8x8d, kAllAreas },
		{ Data::DaxFamily::kDungcom, 0 },
		{ Data::DaxFamily::kRandcom, 0 },
		{ Data::DaxFamily::kWildcom, 0 },
		{ Data::DaxFamily::kTiles, 0 },
		{ Data::DaxFamily::kSky, 0 },
		{ Data::DaxFamily::kGeo, kTownAreas },
		{ Data::DaxFamily::kPic, kAllAreas },
		{ Data::DaxFamily::kBigpic, 0x46 }, // areas 1, 2, 6
		{ Data::DaxFamily::kCPic, kAllAreas },
		{ Data::DaxFamily::kMonCha, kAllAreas },
		{ Data::DaxFamily::kMonItm, kAllAreas },
		{ Data::DaxFamily::kMonSpc, kAllAreas },
		{ Data::DaxFamily::kItem, kAllAreas },
		{ Data::DaxFamily::kSprit, kAllAreas },
		{ Data::DaxFamily::kWalldef, kTownAreas },
		{ Data::DaxFamily::kEcl, kAllAreas },
		{ Data::DaxFamily::kBody, kTownAreas },
		{ Data::DaxFamily::kHead, kTownAreas },
		{ Data::DaxFamily::kTitle, 0 },
		{ Data::DaxFamily::kCBody, 0 },
		{ Data::DaxFamily::kCHead, 0 },
		{ Data::DaxFamily::kComSpr, 0 }
	};
	getDaxManager().setFamilies(kFamilies, ARRAYSIZE(kFamilies));

	_iconManager = new Gfx::IconManager();
	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();
	// The symbols: slot 4 from 8X8D block 202 (up to symbol 295, the border
	// glyphs), slot 0 from 203.
	initFixedTileCacheSlots(202, 203, 295);
	return true;
}

void CurseEngine::createViews() {
	_views = new Views::Views();
}

void CurseEngine::initGameDefaults() {
	if (!_eclVm)
		return;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// InitializeGame's values the party menu needs: no party, no picture,
	// the start position (7,13 facing north) and the script start.
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 7);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 13);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 1);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);
	mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 1);
	mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
	resetToStartMenu();
}

Classic::LocationKind CurseEngine::classifyLocation(uint8 eclId,
		uint8 view3dFlag) const {
	// The overland map comes with the scripts.
	(void)eclId;
	(void)view3dFlag;
	return Classic::LocationKind::Dungeon;
}

namespace {

// FixMain's data disk for play (the demo plays from disk 1, script 82).
const uint8 kPlayDisk = 2;
const uint8 kFirstScript = 1;

} // namespace

const Gen2::SaveFormat &CurseEngine::saveFormat() const {
	// A new game: no interface state, the first wall set in slot 1 and the
	// other two empty.
	static const Gen2::SaveFormat kFormat = {
		kPartyExt, kRosterExt, Gen2::kScriptSize, {
			7, 13, 0, 0, 0, 0, 0, 0, 0, 1, 0,
			0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
		}
	};
	return kFormat;
}

Common::String CurseEngine::characterFileBase(const Common::String &name) const {
	return Curse::characterFileBase(name);
}

Data::ADnDCharacter *CurseEngine::loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext, Common::String &errorMessage) const {
	return Curse::loadCharacterFiles(dir, base, ext, errorMessage);
}

bool CurseEngine::saveCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext,
		Data::ADnDCharacter &character) const {
	CurseCharacter *pc = dynamic_cast<CurseCharacter *>(&character);
	return pc && Curse::saveCharacterFiles(dir, base, ext, *pc);
}

void CurseEngine::removeSideFiles(const Common::Path &dir,
		const Common::String &base) const {
	Gen2::removeFile(dir, base + kItemsExt);
	Gen2::removeFile(dir, base + kEffectsExt);
}

Classic::Views::Dialogs::CharacterProfile *CurseEngine::createCharacterProfile(
		const Common::String &name) const {
	return new Views::Dialogs::CurseCharacterProfile(name);
}

void CurseEngine::drawViewBackdrop(Surface &s, uint8 dir) {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		ClassicEngine::drawViewBackdrop(s, dir);
		return;
	}
	_backdrop.draw(s, *mem, profile().gameConfig().getLayoutAccess(), dir);
}

uint8 CurseEngine::startScriptId(uint8 savedId) {
	if (savedId != 0)
		return savedId;
	// FixMain plays from disk 2; GameLoop starts a new game with script 1.
	getDaxManager().setGameArea(kPlayDisk);
	return kFirstScript;
}

bool CurseEngine::drawGameFrame(Surface &s, int startX, int startY, int endX,
		int endY, uint32 bgColor, uint32 tpColorIndex) {
	drawFrame(s, startX, startY, endX, endY, bgColor, tpColorIndex);
	return true;
}

int kForceLinkCurse = 0;

namespace {
GameFactory::Registrar<CurseEngine> sCurseRegistrar(GAMETYPE_CURSE);
} // End of anonymous namespace

} // namespace Curse
} // namespace Goldbox
