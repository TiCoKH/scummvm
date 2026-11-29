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

#include "goldbox/curse/copy_protection.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Curse {

namespace {

// GDConsts.wheel: the six rings of the translation wheel.
const char *const kWheel[6] = {
	"CWLNRTESSCEDCSHSISERRRNSHSSTSSNNHSHN",
	"LAASRDAIILIDSUGADAEEOEGRLSELIITESOIO",
	"LRUNIMMORIIGRRIUPTIIUELIMLHMIXACGRIL",
	"Z0LIOHEUVNODSGEOGXYWISIOCRARLRARRHOI",
	"AMTELRLUIYNAEOOITOUELRREREUIMADPPFAB",
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890"
};

const char *const kPaths[3] = {
	"-..-..-..",
	"- - - - -",
	"........."
};

} // namespace

WheelQuestion rollWheelQuestion() {
	WheelQuestion q;
	q.espruar = (uint8)g_engine->getRandomNumber(kEspruarRunes - 1);
	q.dethek = (uint8)g_engine->getRandomNumber(kDethekRunes - 1);
	q.pathStyle = (uint8)g_engine->getRandomNumber(2);
	const int row = (int)g_engine->getRandomNumber(5);
	q.box = (uint8)(6 - row);

	int idx = q.espruar + 34 - q.dethek + q.pathStyle * 12 + (5 - row) * 2;
	while (idx < 0)
		idx += 36;
	while (idx > 35)
		idx -= 36;
	q.answer = kWheel[row][idx];
	return q;
}

const char *wheelPath(uint8 pathStyle) {
	return kPaths[pathStyle < 3 ? pathStyle : 0];
}

} // namespace Curse
} // namespace Goldbox
