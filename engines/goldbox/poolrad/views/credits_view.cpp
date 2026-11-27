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

#include "common/system.h"
#include "graphics/palette.h"
//#include "goldbox/keymapping.h"
#include "goldbox/poolrad/views/credits_view.h"
#include "common/config-manager.h"
#include "goldbox/vm_interface.h"
#include "goldbox/engine.h"
#include "goldbox/events.h"
#include "goldbox/poolrad/views/amiga/amiga_intro_view.h"
#include "goldbox/gfx/backend/gfx_backend.h"

namespace Goldbox {
namespace Poolrad {

using namespace Classic;

namespace Views {

using namespace Classic::Views;

static Common::String cr(const char *key) {
	return VmInterface::getString(Common::String("credits.") + key);
}

static bool optionSet(const char *key) {
	return ConfMan.hasKey(key) && ConfMan.getBool(key);
}

const char *viewAfterCredits() {
	return optionSet("skip_codewheel") ? viewAfterCodewheel() : "Codewheel";
}

const char *viewAfterCodewheel() {
	if (g_engine->getPlatform() == Common::kPlatformAmiga
			&& !optionSet("skip_intro") && g_events) {
		AmigaIntroView *intro = dynamic_cast<AmigaIntroView *>(
			g_events->findView("AmigaIntro"));
		if (intro && intro->loadIntro())
			return "AmigaIntro";
	}
	return "Mainmenu";
}

CreditsView::CreditsView() : View("Credits"){}

bool CreditsView::msgKeypress(const KeypressMessage &msg) {
	replaceView(viewAfterCredits());
	return true;
}

namespace {

/**
 * The PC-98 credits (Intro.Credits 2721:0351, the text at GAME.OVR 0x122):
 * half-width text from the kanji ROM at the 80-column text positions. The
 * text is credits.pc98 in global_strings.yml / japanese_global_strings.yml.
 */
struct Pc98Credit {
	uint8 col;
	uint8 row;
	uint8 color;
	uint8 text;     ///< credits.pc98.<text> in the strings
};

// Text attributes: 0x40 red, 0x80 green, 0xA0 cyan, 0xC0 yellow.
static const Pc98Credit kPc98Credits[] = {
	{ 26,  1, 12,  1 },
	{ 36,  2, 10,  2 },
	{ 22,  3, 10,  3 },
	{ 23,  5, 14,  4 },
	{ 35,  6, 14,  5 },
	{  2,  7, 11,  6 },
	{ 25,  7, 11,  7 },
	{ 44,  7, 11,  8 },
	{ 66,  7, 11,  9 },
	{  3,  8, 10, 10 },
	{ 21,  8, 10, 11 },
	{ 46,  8, 10, 12 },
	{ 63,  8, 10, 13 },
	{ 45,  9, 10, 14 },
	{ 64,  9, 10, 15 },
	{  4, 10, 11, 16 },
	{ 25, 10, 11, 17 },
	{ 43, 10, 10, 18 },
	{ 64, 10, 10, 19 },
	{  3, 11, 10, 20 },
	{ 27, 11, 11, 21 },
	{ 43, 11, 10, 22 },
	{ 65, 11, 10, 23 },
	{  4, 12, 10, 24 },
	{ 24, 12, 10, 25 },
	{ 65, 12, 10, 26 },
	{  4, 13, 10, 27 },
	{ 25, 13, 10, 28 },
	{ 46, 13, 11, 29 },
	{  4, 14, 10, 30 },
	{ 23, 14, 10, 31 },
	{ 44, 14, 11, 32 },
	{ 24, 15, 10, 33 },
	{ 44, 15, 10, 34 },
	{ 45, 16, 10, 35 },
	{ 18, 18, 14, 36 },
	{ 35, 19, 14, 37 },
	{  2, 20, 11, 38 },
	{ 25, 20, 11, 39 },
	{ 47, 20, 11, 40 },
	{ 59, 20, 11, 41 },
	{  2, 21, 10, 42 },
	{ 23, 21, 10, 43 },
	{ 43, 21, 10, 44 },
	{ 59, 21, 10, 45 },
	{  4, 22, 10, 46 },
	{ 22, 22, 10, 47 },
	{ 60, 22, 10, 48 },
	{ 22, 23, 10, 49 },
};

} // namespace

void CreditsView::drawPc98() {
	Surface s = getSurface();
	s.clear(0);
	drawWindow(1, 1, 38, 3);
	drawWindow(1, 5, 38, 16);
	drawWindow(1, 18, 38, 23);

	Gfx::GfxBackend &gfx = g_engine->getGfx();
	for (const Pc98Credit &credit : kPc98Credits) {
		const Common::String text = VmInterface::getString(
			Common::String::format("credits.pc98.%u", credit.text));
		int px = credit.col * FONT_W / 2;
		for (uint i = 0; i < text.size(); ++i) {
			const int w = gfx.drawSjisChar(s, (uint8)text[i], px, credit.row * FONT_H, credit.color);
			px += w > 0 ? w : FONT_W / 2;
		}
	}
	s.addDirtyRect(Common::Rect(0, 0, s.w, s.h));
}

void CreditsView::draw() {
	if (g_engine->getGfx().hasSjisText()) {
		drawPc98();
		delaySeconds(10);
		return;
	}
	Surface s = getSurface();

	drawWindow(1, 1, 38, 3);
	drawWindow(1, 5, 38, 23);
    s.writeStringC(5, 1, 10, cr("scenario"));
    s.writeStringC(26, 1, 14, cr("tsr"));
    s.writeStringC(15, 2, 10, cr("jimward"));
    s.writeStringC(2, 3, 10, cr("scenarioteam"));
    s.writeStringC(1, 5, 10, cr("game"));
    s.writeStringC(18, 5, 14, cr("ssi"));
    s.writeStringC(14, 6, 11, cr("version"));
    s.writeStringC(2, 7, 14, cr("programming"));
    s.writeStringC(20, 7, 14, cr("original"));
    s.writeStringC(2, 8, 11, cr("scotbayless"));
    s.writeStringC(20, 8, 14, cr("programming"));
    s.writeStringC(2, 9, 11, cr("bradmyers"));
    s.writeStringC(20, 9, 11, cr("keithbrors"));
    s.writeStringC(2, 10, 11, cr("russbrown"));
    s.writeStringC(20, 10, 11, cr("bradmyers"));
    s.writeStringC(2, 11, 11, cr("tedgreer"));
    s.writeStringC(2, 13, 14, cr("graphicarts"));
    s.writeStringC(20, 13, 14, cr("encountercoding"));
    s.writeStringC(2, 14, 11, cr("tomwahl"));
    s.writeStringC(20, 14, 11, cr("paulmurray"));
    s.writeStringC(2, 15, 11, cr("fredbutts"));
    s.writeStringC(20, 15, 11, cr("russbrown"));
    s.writeStringC(2, 16, 11, cr("darlamarasco"));
    s.writeStringC(20, 16, 11, cr("victorpenman"));
    s.writeStringC(2, 17, 11, cr("susanhalbleib"));
    s.writeStringC(20, 17, 11, cr("daveshelley"));
    s.writeStringC(2, 19, 14, cr("projectmanager"));
    s.writeStringC(20, 19, 14, cr("developer"));
    s.writeStringC(2, 20, 11, cr("victorpenman"));
    s.writeStringC(20, 20, 11, cr("georgemacdonald"));
    s.writeStringC(2, 22, 14, cr("testing"));
    s.writeStringC(11, 22, 11, cr("testers1"));
    s.writeStringC(2, 23, 11, cr("testers2"));
	delaySeconds(10);

}

bool CreditsView::msgFocus(const FocusMessage &msg) {
	return true;
}

bool CreditsView::msgUnfocus(const UnfocusMessage &msg) {
	return true;
}

void CreditsView::timeout() {
	replaceView(viewAfterCredits());
}

} // namespace Views
} // namespace Poolrad
} // namespace Goldbox
