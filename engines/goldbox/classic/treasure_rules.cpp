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

#include "goldbox/classic/treasure_rules.h"
#include "common/random.h"

namespace Goldbox {
namespace Classic {

uint16 TreasureRules::rollGemValue(Common::RandomSource &rnd) {
	const uint roll = rnd.getRandomNumberRng(1, 100);
	if (roll <= 25)
		return 10;
	if (roll <= 50)
		return 50;
	if (roll <= 70)
		return 100;
	if (roll <= 90)
		return 500;
	if (roll <= 99)
		return 1000;
	return 5000;
}

uint16 TreasureRules::rollJewelryValue(Common::RandomSource &rnd) {
	// Base + Random(range), Random(n) being 0..n-1.
	uint base;
	uint range;
	const uint roll = rnd.getRandomNumberRng(1, 100);
	if (roll <= 10) {
		base = 100;
		range = 900;
	} else if (roll <= 20) {
		base = 200;
		range = 1000;
	} else if (roll <= 40) {
		base = 300;
		range = 1500;
	} else if (roll <= 50) {
		base = 500;
		range = 2500;
	} else if (roll <= 70) {
		base = 1000;
		range = 5000;
	} else if (roll <= 90) {
		base = 2000;
		range = 6000;
	} else {
		base = 2000;
		range = 10000;
	}
	return (uint16)(base + rnd.getRandomNumber(range - 1));
}

} // namespace Classic
} // namespace Goldbox
