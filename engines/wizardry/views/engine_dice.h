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

#ifndef WIZARDRY_VIEWS_ENGINE_DICE_H
#define WIZARDRY_VIEWS_ENGINE_DICE_H

#include "wizardry/game/random.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

/**
 * Dice rolled with the engine's generator
 */
class EngineDice : public Dice {
public:
	/** A roll of none gives 0 */
	uint roll(uint count) override {
		return count ? g_engine->getRandomNumber(count - 1) : 0;
	}
};

} // End of namespace Wizardry

#endif
