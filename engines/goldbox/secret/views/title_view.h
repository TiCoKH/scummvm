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

#ifndef GOLDBOX_SECRET_VIEWS_TITLE_VIEW_H
#define GOLDBOX_SECRET_VIEWS_TITLE_VIEW_H

#include "goldbox/classic/views/view.h"
#include "goldbox/gfx/pic.h"

namespace Goldbox {
namespace Secret {

class TitleMusic;

namespace Views {

/**
 * The four title pictures; the credits follow. A key ends the whole
 * introduction.
 */
class TitleView : public Classic::Views::View {
public:
	explicit TitleView(TitleMusic &music) : View("Title"), _music(music) {}
	~TitleView() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	void draw() override;
	void timeout() override;

private:
	void freePictures();
	void startMusic();

	TitleMusic &_music;
	Goldbox::Gfx::Pic *_pics[4] = { nullptr, nullptr, nullptr, nullptr };
	uint8 _step = 0;
};

} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_TITLE_VIEW_H
