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

#include "goldbox/secret/secret.h"
#include "common/translation.h"
#include "goldbox/classic/views/mainmenu_view.h"
#include "goldbox/console.h"
#include "goldbox/game_factory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/secret/secret_frames.h"
#include "goldbox/secret/views/views.h"

namespace Goldbox {
namespace Secret {

namespace {

const char *const kNoSaves = "Saved games are not supported yet";
const uint16 kDifficultyAddr = 0x4CF4;

} // namespace

SecretEngine::SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Classic::ClassicEngine(syst, gameDesc) {
	setProfile(&_secretProfile);
}

SecretEngine::~SecretEngine() {
	delete _views;
}

bool SecretEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

bool SecretEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	if (msg)
		*msg = _("Loading is not supported in this engine.");
	return false;
}

bool SecretEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	if (msg)
		*msg = _("Saving is not yet supported in this engine.");
	return false;
}

GUI::Debugger *SecretEngine::getConsole() {
	return new Goldbox::Console();
}

bool SecretEngine::initializeGameData() {
	if (!_strings.load(profile().stringsFile()))
		error("Failed to open %s", profile().stringsFile());
	return true;
}

bool SecretEngine::loadGameAssets() {
	Surface::setupPalette();

	// DAX families by file number, a bit each. Areas 1-6 share files 1-3 two
	// by two, and a block number is almost always in one file only.
	static const uint16 kFile1 = 0x02;
	static const uint16 kFiles1To3 = 0x0E;
	static const Data::DaxFileManager::Family kFamilies[] = {
		{ Data::DaxFamily::k8x8d, 0x2E }, // 1-3, and 5 with the font
		{ Data::DaxFamily::kDungcom, 0 },
		{ Data::DaxFamily::kSky, 0 },
		{ Data::DaxFamily::kGeo, kFiles1To3 },
		{ Data::DaxFamily::kPic, 0x3E }, // 1-5
		{ Data::DaxFamily::kBigpic, kFiles1To3 },
		{ Data::DaxFamily::kCPic, kFile1 },
		{ Data::DaxFamily::kMonCha, kFile1 },
		{ Data::DaxFamily::kMonItm, kFile1 },
		{ Data::DaxFamily::kMonSpc, kFile1 },
		{ Data::DaxFamily::kItem, kFiles1To3 },
		{ Data::DaxFamily::kSprit, kFile1 },
		{ Data::DaxFamily::kWalldef, kFiles1To3 },
		{ Data::DaxFamily::kEcl, kFiles1To3 },
		{ Data::DaxFamily::kTitle, 0 },
		{ Data::DaxFamily::kCBody, 0 },
		{ Data::DaxFamily::kCHead, 0 },
		{ Data::DaxFamily::kComSpr, 0 }
	};
	getDaxManager().setFamilies(kFamilies, ARRAYSIZE(kFamilies));

	_iconManager = new Gfx::IconManager();
	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();
	// The symbols: slot 4 from 8X8D block 202 (101 symbols from 256), slot 0
	// from 203.
	initFixedTileCacheSlots(202, 203, 356);
	return true;
}

void SecretEngine::createViews() {
	_views = new Views::Views();
}

void SecretEngine::initGameDefaults() {
	if (!_eclVm)
		return;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// InitializeGame: no party, no picture, the start position (7,13 facing
	// north), delay 4 and the middle difficulty.
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 7);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 13);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);
	mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 4);
	mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
	mem.write8(kDifficultyAddr, 2);
	resetToStartMenu();
}

Classic::LocationKind SecretEngine::classifyLocation(uint8 eclId,
		uint8 view3dFlag) const {
	// The overland map comes with the scripts.
	(void)eclId;
	(void)view3dFlag;
	return Classic::LocationKind::Dungeon;
}

bool SecretEngine::saveGameSlotX86(char slotLetter, Common::String &errorMessage) {
	(void)slotLetter;
	errorMessage = kNoSaves;
	return false;
}

bool SecretEngine::saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) {
	(void)platform;
	(void)savePath;
	return saveGameSlotX86(slotLetter, errorMessage);
}

bool SecretEngine::loadGameSlotX86(char slotLetter, Common::String &errorMessage) {
	(void)slotLetter;
	errorMessage = kNoSaves;
	return false;
}

bool SecretEngine::isSaveSlotUsed(char slotLetter) const {
	(void)slotLetter;
	return false;
}

Common::String SecretEngine::saveFileName(char slotLetter) const {
	return Common::String::format("SAVGAM%c.DAT", slotLetter);
}

Common::String SecretEngine::rosterListFile() const {
	return Common::String();
}

Data::ADnDCharacter *SecretEngine::loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) {
	(void)savePath;
	(void)base;
	errorMessage = kNoSaves;
	return nullptr;
}

bool SecretEngine::saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) {
	(void)character;
	(void)savePath;
	return false;
}

bool SecretEngine::listRoster(const Common::Path &dir,
		Common::StringArray &names) const {
	(void)dir;
	names.clear();
	return true;
}

bool SecretEngine::partyCommandAvailable(char command) const {
	// Everything else needs characters.
	return command == Classic::Views::MainmenuView::kPartyExit;
}

bool SecretEngine::drawGameFrame(Surface &s, int startX, int startY, int endX,
		int endY, uint32 bgColor, uint32 tpColorIndex) {
	drawFrame(s, startX, startY, endX, endY, bgColor, tpColorIndex);
	return true;
}

int kForceLinkSecret = 0;

namespace {
GameFactory::Registrar<SecretEngine> sSecretRegistrar(GAMETYPE_SECRET);
} // End of anonymous namespace

} // namespace Secret
} // namespace Goldbox
