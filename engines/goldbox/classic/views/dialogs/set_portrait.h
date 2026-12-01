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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_SET_PORTRAIT_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_SET_PORTRAIT_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/data/adnd_character.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

class CharacterProfile;

class SetPortrait : public Dialog {
public:
    SetPortrait(const Common::String &name,
            Goldbox::Data::ADnDCharacter *pc,
            CharacterProfile *profile);
    ~SetPortrait() override;

    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * Clicks go to the menu the same way keys do, also while it is closed
     * after a choice (the dialog keeps using it).
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    void draw() override;
    void handleMenuResult(const MenuResultMessage &result) override;
    void clear();
    void refresh();
    void setRedraw() { _redraw = true; }

private:
    Goldbox::Data::ADnDCharacter *_pc;
    HorizontalMenu *_menu;
    CharacterProfile *_characterProfile;
    Goldbox::MenuItemList _menuItems;
    bool _redraw = true;

    static const uint8 kMinHead = 1;
    static const uint8 kMinBody = 1;
    static const uint8 kMaxHead = 14;
    static const uint8 kMaxBody = 12;

    void cycleHead();
    void cycleBody();
    void handleSelection(int selection);
    void drawText();
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_SET_PORTRAIT_H
