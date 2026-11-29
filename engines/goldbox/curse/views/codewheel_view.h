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

#ifndef GOLDBOX_CURSE_VIEWS_CODEWHEEL_VIEW_H
#define GOLDBOX_CURSE_VIEWS_CODEWHEEL_VIEW_H

#include "goldbox/classic/views/view.h"
#include "goldbox/classic/views/dialogs/horizontal_input.h"
#include "goldbox/curse/copy_protection.h"
#include "goldbox/gfx/pic.h"

namespace Goldbox {
namespace Curse {
namespace Views {

/**
 * CopyProtection: an espruar and a dethek rune, a path and a box number;
 * the player types the character the translation wheel shows there. Three
 * wrong answers end the game.
 */
class CodewheelView : public Classic::Views::View {
public:
	CodewheelView();
	~CodewheelView() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	void draw() override;
	void timeout() override;
	void handleMenuResult(const MenuResultMessage &result) override;

private:
	enum Stage {
		kAsk,
		kIncorrect,
		kAbyss
	};

	void newQuestion();
	void freeRunes();

	Classic::Views::Dialogs::HorizontalInput *_input = nullptr;
	Goldbox::Gfx::Pic *_espruar = nullptr;
	Goldbox::Gfx::Pic *_dethek = nullptr;
	WheelQuestion _question;
	Stage _stage = kAsk;
	uint8 _attempts = 0;
};

} // namespace Views
} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_VIEWS_CODEWHEEL_VIEW_H
