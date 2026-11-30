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

#ifndef GOLDBOX_CLASSIC_TREASURE_RULES_H
#define GOLDBOX_CLASSIC_TREASURE_RULES_H

#include "common/scummsys.h"

namespace Common {
class RandomSource;
}

namespace Goldbox {
namespace Classic {

/**
 * Gem and jewelry appraisal values (Money.AppraiseMenu).
 */
class TreasureRules {
public:
	/** Value of one gem in gp: 10, 50, 100, 500, 1000 or 5000. */
	static uint16 rollGemValue(Common::RandomSource &rnd);

	/** Value of one piece of jewelry in gp, 100 to 11999. */
	static uint16 rollJewelryValue(Common::RandomSource &rnd);
};

} // namespace Classic
} // namespace Goldbox

#endif
