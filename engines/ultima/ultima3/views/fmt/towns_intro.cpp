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

#include "ultima/ultima3/views/fmt/towns_intro.h"

#include "common/util.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

using Shared::INTRO_PICTURE;
using Shared::INTRO_TEXT;
using Shared::INTRO_LINE;
using Shared::INTRO_WAIT;

static const char *const TEXT_KEYS[] = {
	"intro.slide1_1", "intro.slide1_2", "intro.slide1_3", "intro.slide1_4",
	"intro.slide1_5",
	"intro.slide2_1", "intro.slide2_2", "intro.slide2_3", "intro.slide2_4",
	"intro.slide2_5", "intro.slide2_6", "intro.slide2_7",
	"intro.slide3_1", "intro.slide3_2", "intro.slide3_3", "intro.slide3_4",
	"intro.slide3_5", "intro.slide3_6",
	"intro.slide4_1", "intro.slide4_2", "intro.slide4_3", "intro.slide4_4",
	"intro.slide4_5", "intro.slide4_6"
};

static const Shared::IntroStep STEPS[] = {
	{ INTRO_PICTURE, 0 },
	{ INTRO_TEXT, 0 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 1 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 2 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 3 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 4 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 75 },

	{ INTRO_PICTURE, 1 },
	{ INTRO_TEXT, 5 }, { INTRO_WAIT, 30 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 6 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 7 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 8 }, { INTRO_LINE, 2 }, { INTRO_WAIT, 30 },
	{ INTRO_TEXT, 9 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 10 }, { INTRO_LINE, 2 }, { INTRO_WAIT, 25 },
	{ INTRO_TEXT, 11 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 75 },

	{ INTRO_PICTURE, 2 },
	{ INTRO_TEXT, 12 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 13 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 14 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 15 }, { INTRO_LINE, 2 }, { INTRO_WAIT, 30 },
	{ INTRO_TEXT, 16 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 17 }, { INTRO_WAIT, 75 },

	{ INTRO_PICTURE, 3 },
	{ INTRO_TEXT, 18 }, { INTRO_WAIT, 40 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 19 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 20 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 21 }, { INTRO_LINE, 2 }, { INTRO_WAIT, 30 },
	{ INTRO_TEXT, 22 }, { INTRO_WAIT, 30 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 23 }, { INTRO_WAIT, 200 }
};

static const Shared::IntroScript SCRIPT = {
	{ "UT3_A.TIF", "UT3_B.TIF", "UT3_C.TIF", "UT3_D.TIF" },
	TEXT_KEYS, STEPS, ARRAYSIZE(STEPS), kCdTrackTitle
};

Shared::TownsScreen &TownsIntro::screen() const {
	return *g_engine->_townsScreen;
}

Shared::TownsSound &TownsIntro::sound() const {
	return *g_engine->_townsSound;
}

TownsIntro::TownsIntro() : Shared::TownsIntroView(SCRIPT) {
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
