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
#include "goldbox/console.h"
#include "goldbox/game_factory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/secret/views/views.h"

namespace Goldbox {
namespace Secret {

SecretEngine::SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Goldbox::Engine(syst, gameDesc) {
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
	static const char *const kStringsFile = "secret_global_strings.yml";
	if (!_strings.load(kStringsFile))
		error("Failed to open %s", kStringsFile);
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

	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();
	// The symbols: slot 4 from 8X8D block 202 (101 symbols from 256), slot 0
	// from 203.
	initFixedTileCacheSlots(202, 203, 356);
	return true;
}

bool SecretEngine::initializeRuntimeSystems() {
	_views = new Views::Views();
	addView("Title");
	return true;
}

int kForceLinkSecret = 0;

namespace {
GameFactory::Registrar<SecretEngine> sSecretRegistrar(GAMETYPE_SECRET);
} // End of anonymous namespace

} // namespace Secret
} // namespace Goldbox
