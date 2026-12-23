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

#ifndef GOLDBOX_SECRET_VIEWS_START_MENU_VIEW_H
#define GOLDBOX_SECRET_VIEWS_START_MENU_VIEW_H

#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/classic/views/view.h"
#include "goldbox/core/menu_item.h"

namespace Goldbox {
namespace Secret {

class TitleMusic;

namespace Views {

/**
 * The Play Demo menu after the introduction, under the version lines. Demo
 * is taken when the time runs out: 30 seconds, 10 after a demo.
 */
class StartMenuView : public Classic::Views::View {
public:
	explicit StartMenuView(TitleMusic &music);
	~StartMenuView() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	void draw() override;
	void timeout() override;
	void handleMenuResult(const MenuResultMessage &result) override;

private:
	void createMenu();
	void choose(bool demo);

	TitleMusic &_music;
	Goldbox::MenuItemList _menuItems;
	Classic::Views::Dialogs::HorizontalMenu *_menu = nullptr;
	bool _afterDemo = false;
};

} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_START_MENU_VIEW_H
