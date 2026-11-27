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
#include "goldbox/curse/curse_profile.h"
#include "goldbox/curse/data/curse_rules_provider.h"
#include "goldbox/game_factory.h"

namespace Goldbox {
namespace Curse {

CurseEngine::CurseEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Goldbox::Engine(syst, gameDesc) {
}

CurseEngine::~CurseEngine() {
}

GUI::Debugger *CurseEngine::getConsole() {
	return new Console();
}

bool CurseEngine::initializeGameData() {
	_profile.reset(new CurseProfile(CurseRulesProvider::instance()));
	setProfile(_profile.get());

	Common::File items;
	if (!items.open("items")) {
		warning("Cannot open the ITEMS file");
		return false;
	}
	Engine::gItemProps.load(items);
	return true;
}

bool CurseEngine::loadGameAssets() {
	// DAX families by data disk; "%d" is the area number.
	static const uint16 kAllAreas = 0x7E; // areas 1-6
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
	return true;
}

int kForceLinkCurse = 0;

namespace {
GameFactory::Registrar<CurseEngine> sCurseRegistrar(GAMETYPE_CURSE);
} // End of anonymous namespace

} // End of namespace Curse
} // End of namespace Goldbox
