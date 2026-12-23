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

#include "common/util.h"
#include "goldbox/classic/views/dialogs/vertical_menu.h"
#include "goldbox/gfx/mouse_pointer.h"
#include "vertical_menu.h"
#include "goldbox/events.h"
#include "goldbox/game_profile.h"
#include "goldbox/vm_interface.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;

VerticalMenu::VerticalMenu(const String &name, const VerticalMenuConfig &config)
    : Dialog(name),
      _promptTxt(config.promptTxt),
      _promptOptions(config.promptOptions),
      _headColor(config.headColor),
      _textColor(config.textColor),
      _selectColor(config.selectColor),
      _xStart(config.xStart),
      _yStart(config.yStart),
      _xEnd(config.xEnd),
      _yEnd(config.yEnd),
      _menuItems(config.menuItemList),
      _title(config.title),
      _addExit(config.addExit),
      _horizontalMenu(nullptr) {
	// Restrict this dialog's drawing to the vertical list area.
	setBounds(Window(_xStart, _yStart, _xEnd, _yEnd));

    // Total vertical span including possible title/header line
    int totalHeight = _yEnd - _yStart + 1;
    if (!_title.empty()) {
        // Reserve first line for title (non-selectable)
        _menuHeight = MAX(0, totalHeight - 1);
    } else {
        _menuHeight = totalHeight;
    }
    _itemNums = static_cast<int>(_menuItems->items.size());
    if (_itemNums > _menuHeight)
        _linesBelow = _itemNums - _menuHeight;

    // Count leading consecutive separator (inactive) rows so Prev-page
    // navigation never scrolls above the first level-header.
    _selectMin = 0;
    for (int i = 0; i < _itemNums; ++i) {
        if (!_menuItems->items[i].active)
            _selectMin++;
        else
            break;
    }

    if (_promptOptions) {
        _hMenuList.generateMenuItems(*_promptOptions, true);
    }

    updateHorizontalMenu();

    HorizontalMenuConfig hMenuConfig = {
        _promptTxt,
        &_hMenuList,
        _textColor,
        _selectColor,
        _headColor,
        true,
        true, 0, false
    };

    _horizontalMenu = new HorizontalMenu(name + "_Horizontal", hMenuConfig);
    subView(_horizontalMenu);
    // Its menu closes on an action and is reopened only on navigation, but
    // keys still reach it through this dialog; clicks must as well.
    setMouseOwner(true);
}

VerticalMenu::~VerticalMenu() {
    if (_horizontalMenu) {
        // Detach from parent's child list before deleting to avoid issues
        // when parent destructor tries to clean up children
        _horizontalMenu->setParent(nullptr);
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }
}

void VerticalMenu::activate() {
    debug(7, "VerticalMenu::activate() - itemNums=%d, menuHeight=%d", _itemNums, _menuHeight);
    Dialog::activate();

    // Sync _currentVisibleIndex with externally pre-set currentSelection and
    // skip past any inactive (separator) items at the start of the visible page.
    if (_menuItems && !_menuItems->items.empty()) {
        const int visOnPage = MIN(_menuHeight, _itemNums - _linesAbove);
        _currentVisibleIndex = _menuItems->currentSelection - _linesAbove;
        _currentVisibleIndex = CLIP(_currentVisibleIndex, 0, MAX(0, visOnPage - 1));
        int tries = visOnPage;
        while (tries > 0 && _currentVisibleIndex < visOnPage &&
                !_menuItems->items[_linesAbove + _currentVisibleIndex].active) {
            _currentVisibleIndex++;
            tries--;
        }
        // If all visible items are inactive, keep at 0
        if (tries == 0 || _currentVisibleIndex >= visOnPage) {
            _currentVisibleIndex = 0;
        }
        _menuItems->currentSelection = _linesAbove + _currentVisibleIndex;
    }

    activateHorizontalMenu();
}

void VerticalMenu::deactivate() {
    deactivateHorizontalMenu();
    Dialog::deactivate();
}

void VerticalMenu::draw() {
    if (!isActive() || !isVisible()) {
        debug(7, "VerticalMenu::draw() - NOT ACTIVE, skipping");
        return;
    }
    debug(7, "VerticalMenu::draw() - drawing %d items", MIN(_menuHeight, _itemNums - _linesAbove));
    drawText();

    if (_horizontalMenu) {
        _horizontalMenu->draw();
    }
}

void VerticalMenu::drawText() {
    Surface s = getSurface();
    const int localWidth = _xEnd - _xStart + 1;
    const int localHeight = _yEnd - _yStart + 1;
    s.clearBox(0, 0, localWidth - 1, localHeight - 1, 0);

    const int linesToRender = MIN(_menuHeight, _itemNums - _linesAbove);
    debug(7, "VerticalMenu::drawText() - clearing box (%d,%d) to (%d,%d), rendering %d items",
          _xStart, _yStart, _xEnd, _yEnd, linesToRender);

    // Optional fixed title line (not part of selectable list)
    int titleOffset = 0;
    if (!_title.empty()) {
        s.writeStringC(0, 0, _headColor, _title);
        titleOffset = 1;
    }
    // Indent items by 2 spaces if a title is present
    int itemX = (_title.empty()) ? 0 : 2;

    for (int i = 0; i < linesToRender; i++) {
        int menuIndex = i + _linesAbove;
        if (menuIndex >= _itemNums) {
            break;
        }
        const auto &item = _menuItems->items[menuIndex];
        int color;
        if (!item.active) {
            // Separator / level-header rows use the heading colour.
            color = _headColor;
        } else {
            color = (menuIndex == _menuItems->currentSelection) ? _selectColor : _textColor;
        }
        if (item.active && menuIndex == _menuItems->currentSelection)
            drawSelectedLine(s, itemX, titleOffset + i, item.text);
        else
            s.writeStringC(itemX, titleOffset + i, color, item.text);
    }
}

int VerticalMenu::lineAt(const Common::Point &pos) const {
    if (!_menuItems || !_bounds.contains(pos))
        return -1;
    const int titleOffset = _title.empty() ? 0 : 1;
    const int row = (pos.y - _bounds.top) / FONT_H - titleOffset;
    const int linesShown = MIN(_menuHeight, _itemNums - _linesAbove);
    if (row < 0 || row >= linesShown)
        return -1;
    return _linesAbove + row;
}

void VerticalMenu::redrawLine(int index) {
    if (!_menuItems || index < 0 || index >= _itemNums)
        return;

    Surface s = getSurface();

    int relativeIndex = index - _linesAbove;
    if (relativeIndex < 0 || relativeIndex >= _menuHeight)
        return;

    int titleOffset = _title.empty() ? 0 : 1;
    int itemX = (_title.empty()) ? 0 : 2;
    const int localWidth = _xEnd - _xStart + 1;
    // Clear that line
    s.clearBox(0, titleOffset + relativeIndex,
        localWidth - 1, titleOffset + relativeIndex, 0);

    // Draw the text
    const auto &item = _menuItems->items[index];
    if (index == _menuItems->currentSelection) {
        drawSelectedLine(s, itemX, titleOffset + relativeIndex, item.text);
        return;
    }
    s.writeStringC(itemX, titleOffset + relativeIndex, _textColor, item.text);
}

void VerticalMenu::drawSelectedLine(Surface &s, int x, int y, const Common::String &text) {
    if (!HorizontalMenu::inverseHighlight()) {
        s.writeStringC(x, y, _selectColor, text);
        return;
    }
    // HighlightLine: the text without its outer blanks, inverse.
    uint first = 0;
    while (first < text.size() && text[first] == ' ')
        ++first;
    uint last = text.size();
    while (last > first && text[last - 1] == ' ')
        --last;
    if (first < last)
        s.writeStringInverse(x + (int)first, y, _selectColor, Common::String(text.c_str() + first, last - first));
}

void VerticalMenu::updateHorizontalMenu() {
    // Remove any previously inserted dynamic items (Next/Prev, and Exit if auto-managed).
    for (int i = (int)_hMenuList.items.size() - 1; i >= 0; --i) {
        char sc = _hMenuList.items[i].shortcut;
        if (sc == 'N' || sc == 'P' || (_addExit && sc == 'E'))
            _hMenuList.items.remove_at(i);
    }

    // Append Next/Prev if needed
    if (_linesBelow > 0) {
        _hMenuList.items.push_back(MenuItem());
        int idx = (int)_hMenuList.items.size() - 1;
        _hMenuList.items[idx].text = VmInterface::getString("labels.next");
        _hMenuList.items[idx].active = true;
        _hMenuList.items[idx].shortcutFirst = true;
        _hMenuList.generateShortcut(idx);
    }
    if (_selectMin < _linesAbove) {
        _hMenuList.items.push_back(MenuItem());
        int idx = (int)_hMenuList.items.size() - 1;
        _hMenuList.items[idx].text = VmInterface::getString("labels.prev");
        _hMenuList.items[idx].active = true;
        _hMenuList.items[idx].shortcutFirst = true;
        _hMenuList.generateShortcut(idx);
    }

    // Always append Exit last when _addExit is set
    if (_addExit) {
        _hMenuList.items.push_back(MenuItem());
        int idx = (int)_hMenuList.items.size() - 1;
        _hMenuList.items[idx].text = VmInterface::getString("labels.exit");
        _hMenuList.items[idx].active = true;
        _hMenuList.items[idx].shortcutFirst = true;
        _hMenuList.generateShortcut(idx);
    }

    if (_horizontalMenu) {
        _horizontalMenu->setRedraw();
        _horizontalMenu->draw();
    }
}

void VerticalMenu::handleMenuResult(const MenuResultMessage &result) {
	bool success = result._success;
	KeyCode key = result._keyCode;
    switch (key) {
        case Common::KEYCODE_END:
            selectionDown();
            break;

        case Common::KEYCODE_HOME:
            selectionUp();
            break;

        case Common::KEYCODE_PAGEDOWN:
        case Common::KEYCODE_n:
            nextPage();
            break;

        case Common::KEYCODE_PAGEUP:
        case Common::KEYCODE_p:
            prevPage();
            break;

        case Common::KEYCODE_UP:
            if (Goldbox::g_engine->profile().arrowKeysMoveLists())
                selectionUp();
            break;

        case Common::KEYCODE_DOWN:
            if (Goldbox::g_engine->profile().arrowKeysMoveLists())
                selectionDown();
            break;

        // MenuVertical ignores the other extended keys.
        case Common::KEYCODE_LEFT:
        case Common::KEYCODE_RIGHT:
            break;

        default:
            if (_parent) {
				g_events->postMenuResult(_parent->getName(), success,
					key, _menuItems->currentSelection,
					Common::String(), true, false);
            }
			return;
    }

    // Navigation was handled — reactivate horizontal menu for next input.
    activateHorizontalMenu();

    if (_redraw) {
        drawText();
    }
}

bool VerticalMenu::msgMouseDown(const MouseDownMessage &msg) {
    if (!_isActive)
        return false;
    if (_horizontalMenu && !_horizontalMenu->isActive())
        _horizontalMenu->send(msg);
    return true;
}

bool VerticalMenu::msgMouseUp(const MouseUpMessage &msg) {
    if (!_isActive)
        return false;
    // An active menu got the click first; an inactive one only through here.
    if (_horizontalMenu && !_horizontalMenu->isActive() && _horizontalMenu->send(msg))
        return true;
    if (msg._button != MouseMessage::MB_LEFT)
        return true;

    const int line = lineAt(msg._pos);
    if (line < 0 || !_menuItems->items[line].active)
        return true;

    if (line == _menuItems->currentSelection) {
        g_events->queueKey(Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN));
        return true;
    }

    const int oldLine = _menuItems->currentSelection;
    _menuItems->currentSelection = line;
    _currentVisibleIndex = line - _linesAbove;
    redrawLine(oldLine);
    redrawLine(line);
    return true;
}

bool VerticalMenu::msgMouseMove(const MouseMoveMessage &msg) {
    if (!_isActive)
        return false;
    g_events->setCursor(Gfx::kPointerDefault);
    return true;
}

void VerticalMenu::nextPage() {
    if (_linesBelow > 0) {
        int moveLines = MIN(_linesBelow, _menuHeight);
        _linesAbove += moveLines;
        _linesBelow -= moveLines;
        // Advance cursor past any separator row at the top of the new page.
        _currentVisibleIndex = 0;
        const int visOnPage = MIN(_menuHeight, _itemNums - _linesAbove);
        while (_currentVisibleIndex < visOnPage &&
                !_menuItems->items[_linesAbove + _currentVisibleIndex].active) {
            _currentVisibleIndex++;
        }
        if (_currentVisibleIndex >= visOnPage)
            _currentVisibleIndex = 0;
        _menuItems->currentSelection = _linesAbove + _currentVisibleIndex;
        _redraw = true;
    }
    updateHorizontalMenu();
}

void VerticalMenu::prevPage() {
    // Can only scroll back above _selectMin (the leading separator floor).
    const int canGoBack = _linesAbove - _selectMin;
    if (canGoBack > 0) {
        int moveLines = MIN(canGoBack, _menuHeight);
        _linesAbove -= moveLines;
        _linesBelow += moveLines;
        // Advance cursor past any separator row at the top of the revealed page.
        _currentVisibleIndex = 0;
        const int visOnPage = MIN(_menuHeight, _itemNums - _linesAbove);
        while (_currentVisibleIndex < visOnPage &&
                !_menuItems->items[_linesAbove + _currentVisibleIndex].active) {
            _currentVisibleIndex++;
        }
        if (_currentVisibleIndex >= visOnPage)
            _currentVisibleIndex = 0;
        _menuItems->currentSelection = _linesAbove + _currentVisibleIndex;
        _redraw = true;
    }
    updateHorizontalMenu();
}

void VerticalMenu::selectionDown() {
    int visibleCount = MIN(_menuHeight, _itemNums - _linesAbove);
    if (visibleCount <= 0) {
        return;
    }
    int maxVisibleIndex = visibleCount - 1;
    int oldScreenIndex = _currentVisibleIndex;

    // Advance within the visible page, skipping over inactive (separator) items.
    int nextIndex = _currentVisibleIndex;
    int tries = visibleCount;
    do {
        nextIndex = (nextIndex < maxVisibleIndex) ? nextIndex + 1 : 0;
        tries--;
    } while (tries > 0 && !_menuItems->items[_linesAbove + nextIndex].active);

    _menuItems->currentSelection = _linesAbove + nextIndex;
    _currentVisibleIndex = nextIndex;

    redrawLine(_linesAbove + oldScreenIndex);
    redrawLine(_linesAbove + _currentVisibleIndex);
}

void VerticalMenu::selectionUp() {
    int visibleCount = MIN(_menuHeight, _itemNums - _linesAbove);
    if (visibleCount <= 0) {
        return;
    }
    int maxVisibleIndex = visibleCount - 1;
    int oldScreenIndex = _currentVisibleIndex;

    // Retreat within the visible page, skipping over inactive (separator) items.
    int nextIndex = _currentVisibleIndex;
    int tries = visibleCount;
    do {
        nextIndex = (nextIndex > 0) ? nextIndex - 1 : maxVisibleIndex;
        tries--;
    } while (tries > 0 && !_menuItems->items[_linesAbove + nextIndex].active);

    _menuItems->currentSelection = _linesAbove + nextIndex;
    _currentVisibleIndex = nextIndex;

    redrawLine(_linesAbove + oldScreenIndex);
    redrawLine(_linesAbove + _currentVisibleIndex);
}

void VerticalMenu::activateHorizontalMenu() {
    if (_horizontalMenu) {
        _horizontalMenu->activate();
    }
}

void VerticalMenu::deactivateHorizontalMenu() {
    if (_horizontalMenu) {
        _horizontalMenu->deactivate();
    }
}

void VerticalMenu::fillMenuItemsFromYml(Goldbox::MenuItemList *list,
        const Common::String &baseKey, const int *indices, int count) {
    if (!list || !indices || count <= 0)
        return;

    for (int i = 0; i < count; ++i) {
        Common::String key = Common::String::format("%s.%d", baseKey.c_str(), indices[i]);
        Common::String text = Goldbox::VmInterface::getString(key);
        list->push_back(text);
    }
}

void VerticalMenu::setBottomRow(int yEnd) {
    _yEnd = yEnd;
    setBounds(Window(_xStart, _yStart, _xEnd, _yEnd));
}

void VerticalMenu::rebuild(Goldbox::MenuItemList *newItems, const String &newTitle) {
    _menuItems = newItems;
    _title = newTitle;
    _linesAbove = 0;
    _linesBelow = 0;
    _currentVisibleIndex = 0;
    _itemNums = _menuItems ? (int)_menuItems->items.size() : 0;
    int totalHeight = _yEnd - _yStart + 1;
    if (!_title.empty()) {
        _menuHeight = MAX(0, totalHeight - 1);
    } else {
        _menuHeight = totalHeight;
    }
    if (_itemNums > _menuHeight)
        _linesBelow = _itemNums - _menuHeight;
    // Recompute leading separator floor after new item list is wired in.
    _selectMin = 0;
    for (int i = 0; i < _itemNums; ++i) {
        if (_menuItems && !_menuItems->items[i].active)
            _selectMin++;
        else
            break;
    }
    if (_menuItems)
        _menuItems->currentSelection = 0;
    _redraw = true;
    updateHorizontalMenu();
}

void VerticalMenu::refreshItems() {
    _itemNums = _menuItems ? (int)_menuItems->items.size() : 0;
    _selectMin = 0;
    for (int i = 0; i < _itemNums; ++i) {
        if (!_menuItems->items[i].active)
            _selectMin++;
        else
            break;
    }

    if (_itemNums == 0 || _menuHeight <= 0) {
        _linesAbove = 0;
        _linesBelow = 0;
        _currentVisibleIndex = 0;
        if (_menuItems)
            _menuItems->currentSelection = 0;
        _redraw = true;
        return;
    }

    const int sel = CLIP(_menuItems->currentSelection, 0, _itemNums - 1);
    if (sel < _linesAbove || sel >= _linesAbove + _menuHeight)
        _linesAbove = sel;
    _linesAbove = CLIP(_linesAbove, 0, MAX(0, _itemNums - _menuHeight));
    _linesBelow = MAX(0, _itemNums - _menuHeight - _linesAbove);
    _currentVisibleIndex = sel - _linesAbove;
    _menuItems->currentSelection = sel;
    _redraw = true;
}

void VerticalMenu::setPromptOptions(Common::Array<Common::String> *options) {
    _promptOptions = options;
    _hMenuList.items.clear();
    _hMenuList.currentSelection = 0;
    if (_promptOptions)
        _hMenuList.generateMenuItems(*_promptOptions, true);
    updateHorizontalMenu();
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

