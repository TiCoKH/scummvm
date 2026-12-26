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

#ifndef ULTIMA_SHARED_FMT_TOWNS_SYSTEM_H
#define ULTIMA_SHARED_FMT_TOWNS_SYSTEM_H

#include "common/error.h"
#include "common/ptr.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sound.h"

namespace Ultima {
namespace Shared {

/**
 * Screen and sound of the FM Towns versions. A game makes one when it starts,
 * before its views, and keeps it until it ends.
 */
class TownsSystem {
private:
	Common::ScopedPtr<TownsScreen> _screen;
	Common::ScopedPtr<TownsSound> _sound;

public:
	TownsSystem();
	~TownsSystem();

	/** Set the graphics mode, and find the files and the texts of a game */
	Common::Error initialize(const char *gameId, Audio::Mixer *mixer);

	// Only after initialize()
	TownsScreen &screen() const { return *_screen; }
	TownsSound &sound() const { return *_sound; }

	/** Use the volume settings of ScummVM, if a game is running */
	static void updateVolume();
};

extern TownsSystem *g_townsSystem;

} // namespace Shared
} // namespace Ultima

#endif
