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
#include "goldbox/curse/views/views.h"
#include "goldbox/events.h"
#include "goldbox/game_factory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/icon_manager.h"

namespace Goldbox {
namespace Curse {

CurseEngine::CurseEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Classic::ClassicEngine(syst, gameDesc) {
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
	// The symbols: slot 4 from 8X8D block 202, slot 0 from 203.
	initFixedTileCacheSlots(202, 203);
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

	// GAME_Init's values the party menu needs: no party, no picture, the
	// start position and the script start.
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 15);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 1);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 2);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 1);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);
	mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 1);
	mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
	mem.write8(layout.runtimeField(ECL::kEclRuntimeGameState),
		static_cast<uint8>(GS_START_MENU));
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
			static_cast<uint16>(GS_START_MENU), EclVmMessage::VT_UINT8);
	}
	mem.write16LE(layout.runtimeField(ECL::kEclRuntimePc),
		profile().gameConfig().getScriptVmStart());

	_legacySharedState.byteGameState = GS_START_MENU;
	_legacySharedState.boolStateLoaded = false;
	_legacySharedState.byteMapId = 0;
	_legacySharedState.byteMenuStatus = 0;
	_legacySharedState.ptrCharacter = nullptr;
	_legacySharedState.boolSuspendFlag = false;
	_legacySharedState.bool3dRedraw = false;
	_legacySharedState.boolPictureReady = false;
}

Classic::LocationKind CurseEngine::classifyLocation(uint8 eclId,
		uint8 view3dFlag) const {
	// The overland map comes with the scripts.
	(void)eclId;
	(void)view3dFlag;
	return Classic::LocationKind::Dungeon;
}

bool CurseEngine::saveGameSlotX86(char slotLetter, Common::String &errorMessage) {
	(void)slotLetter;
	errorMessage = "Curse saves are not supported yet";
	return false;
}

bool CurseEngine::saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) {
	(void)slotLetter;
	(void)platform;
	(void)savePath;
	errorMessage = "Curse saves are not supported yet";
	return false;
}

bool CurseEngine::loadGameSlotX86(char slotLetter, Common::String &errorMessage) {
	(void)slotLetter;
	errorMessage = "Curse saves are not supported yet";
	return false;
}

bool CurseEngine::isSaveSlotUsed(char slotLetter) const {
	(void)slotLetter;
	return false;
}

Common::String CurseEngine::saveFileName(char slotLetter) const {
	return Common::String::format("SAVGAM%c.DAT", slotLetter);
}

Common::String CurseEngine::rosterListFile() const {
	return Common::String();
}

Data::ADnDCharacter *CurseEngine::loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) {
	(void)savePath;
	(void)base;
	errorMessage = "Curse characters are not supported yet";
	return nullptr;
}

bool CurseEngine::saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) {
	(void)character;
	(void)savePath;
	return false;
}

bool CurseEngine::partyCommandAvailable(char command) const {
	// Creating, adding and loading need Curse's characters; changing class
	// needs dual-classing.
	return command != 'C' && command != 'A' && command != 'L' && command != 'H';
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
