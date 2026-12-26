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

#include "ultima/shared/fmt/towns_system.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/engine_data.h"
#include "common/fs.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "engines/util.h"

namespace Ultima {
namespace Shared {

static const int SCREEN_WIDTH = 640;
static const int SCREEN_HEIGHT = 480;

TownsSystem *g_townsSystem = nullptr;

TownsSystem::TownsSystem() {
	assert(!g_townsSystem);
	g_townsSystem = this;
}

TownsSystem::~TownsSystem() {
	g_townsSystem = nullptr;
}

Common::Error TownsSystem::initialize(const char *gameId, Audio::Mixer *mixer) {
#ifdef USE_RGB_COLOR
	// The pictures of the intro have 32768 colors
	const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
	initGraphics(SCREEN_WIDTH, SCREEN_HEIGHT, &format);
	if (g_system->getScreenFormat() != format)
		return Common::kUnsupportedColorMode;

	// The game folder is the one of the trilogy, with the font. The detector
	// has already added the folder with the maps.
	const Common::FSNode gameDir(ConfMan.getPath("path"));
	for (const char *folder : { "graph", "sound" })
		SearchMan.addSubDirectoryMatching(gameDir, folder, 1);

	Common::U32String errMsg;
	if (!Common::load_engine_data("ultima.dat", gameId, 1, 0, errMsg))
		warning("No FM Towns strings: %s", errMsg.encode().c_str());

	_screen.reset(new TownsScreen(SCREEN_WIDTH, SCREEN_HEIGHT));
	_sound.reset(new TownsSound(mixer));
	return Common::kNoError;
#else
	return Common::kUnsupportedColorMode;
#endif
}

void TownsSystem::updateVolume() {
	if (g_townsSystem && g_townsSystem->_sound)
		g_townsSystem->_sound->updateVolume();
}

} // namespace Shared
} // namespace Ultima
