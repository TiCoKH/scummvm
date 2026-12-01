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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_VERTICAL_MENU_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_VERTICAL_MENU_H

#include "goldbox/core/menu_item.h"
#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/gfx/surface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

struct VerticalMenuConfig {
    Common::String promptTxt;
    Common::Array<Common::String> *promptOptions;
    Goldbox::MenuItemList *menuItemList;
    int headColor;
    int textColor;
    int selectColor;
    int xStart;
    int yStart;
    int xEnd;
    int yEnd;
    Common::String title;
    bool addExit;
};

class VerticalMenu : public Dialog {
private:
    Goldbox::MenuItemList *_menuItems;
    int _textColor;
    int _selectColor;
    int _headColor;
    Common::String _promptTxt;
    Common::Array<Common::String> *_promptOptions;
    int _xStart, _yStart, _xEnd, _yEnd;
    // Count of leading consecutive inactive (separator) rows at the top of the
    // item list.  This is the minimum value _linesAbove may reach via Prev-page
    // navigation — the first level-header separator must always remain visible.
    int _selectMin = 0;
    int _linesAbove = 0;
    int _linesBelow = 0;
    int _menuHeight;
    int _itemNums;
    int _currentVisibleIndex = 0;
    Common::String _title;
    bool _addExit = false;
    bool _redraw = true;
    HorizontalMenu *_horizontalMenu;
    Goldbox::MenuItemList _hMenuList;

    void selectionDown();
    void selectionUp();
    void nextPage();
    void prevPage();
    void drawText();
    /** The list index of the line at a screen position, -1 for none. */
    int lineAt(const Common::Point &pos) const;
    /** The chosen line, inverse in games that show it so. */
    void drawSelectedLine(Surface &s, int x, int y, const Common::String &text);
    void updateHorizontalMenu();

public:
    VerticalMenu(const Common::String &name, const VerticalMenuConfig &config);
    void setPromptOptions(Common::Array<Common::String> *options);
    ~VerticalMenu();
	bool dispatchKeypress(const KeypressMessage &msg) { return msgKeypress(msg); }

    void activate() override;
    void deactivate() override;
    void draw() override;
    void redrawLine(int lineNum);
	void handleMenuResult(const MenuResultMessage &result) override;
    /**
     * INPUT_VerticalMenu: a click on a line selects it, a click on the
     * selected line confirms it (Return). Other clicks are ignored, also
     * on the party list.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    /**
     * INPUT_VerticalMenu sets the game state to 200 while it runs, so its
     * menu shows the default pointer, also in combat or on the map.
     */
    bool msgMouseMove(const MouseMoveMessage &msg) override;
    void activateHorizontalMenu();
    void deactivateHorizontalMenu();

    static void fillMenuItemsFromYml(Goldbox::MenuItemList *list,
        const Common::String &baseKey, const int *indices, int count);

    // Reinitialize with new items and title without destroying the widget
    void rebuild(Goldbox::MenuItemList *newItems, const Common::String &newTitle);

    /**
     * Resync with the current list after items were added or removed in
     * place, keeping the selection (clamped) and the page where possible.
     */
    void refreshItems();

    // Move the last list row; takes effect on the next rebuild().
    void setBottomRow(int yEnd);
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_VERTICAL_MENU_H

