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

#ifndef GOLDBOX_POOLRAD_VIEWS_CREDITS_VIEW_H
#define GOLDBOX_POOLRAD_VIEWS_CREDITS_VIEW_H

#include "goldbox/classic/views/view.h"

namespace Goldbox {
namespace Poolrad {
namespace Views {

/**
 * The view after the credits: the code wheel, unless it is skipped. The
 * Amiga has no credits view (they are in its intro) and comes here from
 * the title.
 */
const char *viewAfterCredits();

/**
 * The view after the code wheel: the Amiga intro when present and not
 * skipped, otherwise the main menu.
 */
const char *viewAfterCodewheel();

class CreditsView : public Classic::Views::View {
private:

public:
	CreditsView();
	virtual ~CreditsView() {}

	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	void draw() override;
	void timeout() override;

private:
	/** The PC-98 credits: SSI's staff and Pony Canyon's conversion team. */
	void drawPc98();
};

} // namespace Views
} // namespace Poolrad
} // namespace Goldbox

#endif
