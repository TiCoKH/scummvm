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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_INTRO_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_INTRO_H

#include "graphics/surface.h"
#include "ultima/shared/engine/view.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/ultima1/views/fmt/intro_towns_port.h"

namespace Ultima {

namespace Shared {
class TownsSjisRasterizer;
}

namespace Ultima1 {
namespace Views {

using namespace Graphics::Views;

/**
 * FM Towns intro (UT1DEMO), which goes on to the title of the game
 */
class TownsIntro : public Shared::View, public IntroKeyboardBuffer {
private:
	Graphics::Surface _header;
	Graphics::Surface _slides[4];
	Common::String _introText[IntroAssets::kTextCount];
	IntroAssets _introAssets;
	Shared::FMTownsResources *_fmtRes = nullptr;
	Shared::TownsSjisRasterizer *_rasterizer = nullptr;
	Shared::TextBox *_box0 = nullptr;
	IntroTownsGraphics *_graphics = nullptr;
	IntroTownsPort *_introPort = nullptr;
	IntroView *_intro = nullptr;
	bool _startPending = false;
	Common::String _headerTitle;

	bool loadResources();
	void freeResources();
	void setIntroStrings();
	void startIntro();
	void finishIntro();

	void clearPendingKeyPresses() override;

public:
	TownsIntro();
	~TownsIntro() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;
	void draw() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
