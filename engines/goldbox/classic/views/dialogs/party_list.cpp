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

#include "goldbox/classic/views/dialogs/party_list.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/vm_interface.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "common/keyboard.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

namespace {

// Name, AC and HP colors come from GfxBackend::partyColors(): the Amiga
// port passes its own pens to DisplayCreatureName/PrintArmorClass.

static int acColumnOffset(int acCurrent) {
    if (acCurrent < -9)
        return 0;  // 3 chars: "-99" fits at 0x20
    if (acCurrent < 0)
        return 1;  // 2 chars: "-9" right-aligns at 0x21
    if (acCurrent < 10)
        return 2;  // 1 char: right-aligns at 0x22
    if (acCurrent <= 69)
        return 1;  // 2 chars
    return 0;      // 3 chars
}

static int hpColumnOffset(int hpCurrent) {
    // Right-align HP values to 3 chars at columns 36..38.
    if (hpCurrent < 10)
        return 2;
    if (hpCurrent <= 99)
        return 1;
    return 0;
}

} // namespace

void PartyList::syncLayoutForGameState() {
    if (_hasCustomLayout)
        return;

    const GameState state = Goldbox::VmInterface::getGameStatus();
    if (state == GS_START_MENU)
        _xName = 1;
    else
        _xName = 0x11;

    // Original DIALOG_ShowParty constants.
    _xAC = 0x21;
    _yStart = 2;
}

void PartyList::activate() {
    _party = Goldbox::VmInterface::getParty();
    if (_syncVmSelection && _party && !_party->empty()) {
        Goldbox::Data::PlayerCharacter *vmSelected = Goldbox::VmInterface::getSelectedCharacter();
        if (vmSelected) {
            uint i = 1;
            for (Goldbox::Data::PlayerCharacter *member : *_party) {
                if (member == vmSelected) {
                    _selectedCharIndex = i;
                    break;
                }
                ++i;
            }
        }
    }
    Dialog::activate();
}

bool PartyList::isSelectableIndex(uint index) const {
    if (!_party || index < 1 || index > (uint)_party->size())
        return false;

    Goldbox::Data::PlayerCharacter *candidate = nullptr;
    uint i = 1;
    for (Goldbox::Data::PlayerCharacter *member : *_party) {
        if (i == index) {
            candidate = member;
            break;
        }
        ++i;
    }
    if (!candidate)
        return false;

    if (_excludedCharacter && candidate == _excludedCharacter)
        return false;

    return true;
}

bool PartyList::findNextSelectableFrom(uint startIndex, int direction, uint &outIndex) const {
    if (!_party || _party->empty())
        return false;

    const uint partySize = (uint)_party->size();
    uint idx = (startIndex < 1) ? 1 : ((startIndex > partySize) ? partySize : startIndex);

    for (uint i = 0; i < partySize; ++i) {
        if (isSelectableIndex(idx)) {
            outIndex = idx;
            return true;
        }

        if (direction >= 0)
            idx = (idx < partySize) ? (idx + 1) : 1;
        else
            idx = (idx > 1) ? (idx - 1) : partySize;
    }

    return false;
}

void PartyList::updateSelectedCharacter() {
    if (!_party || _party->empty())
        return;

    // No VM sync here; only update _selectedCharIndex based on navigation

    const uint partySize = (uint)_party->size();
    if (_selectedCharIndex < 1)
        _selectedCharIndex = 1;
    if (_selectedCharIndex > partySize)
        _selectedCharIndex = partySize;

    uint resolvedIndex = _selectedCharIndex;
    if (findNextSelectableFrom(_selectedCharIndex, 1, resolvedIndex))
        _selectedCharIndex = resolvedIndex;

    if (_syncVmSelection && isSelectableIndex(_selectedCharIndex)) {
        Goldbox::Data::PlayerCharacter *selected = nullptr;
        uint i = 1;
        for (Goldbox::Data::PlayerCharacter *member : *_party) {
            if (i == _selectedCharIndex) {
                selected = member;
                break;
            }
            ++i;
        }
        Goldbox::VmInterface::setSelectedCharacter(selected);
    }
}

void PartyList::draw() {
    // A redraw reaches hidden lists too (a closed target picker's).
    if (!isActive() || !isVisible() || !_party || _party->size() == 0)
        return;

    syncLayoutForGameState();
    updateSelectedCharacter();

    Surface s = getSurface();
    // Legacy dialog occupies the right panel up to column 0x26 (38).
    // Keep clear bounds data-driven by layout start row and current party size.
    const int maxY = _yStart + 2 + (int)_party->size();
    s.clearBox(_xName, _yStart, 0x26, maxY, 0);

    int y = _yStart;
	s.writeStringC(_xName, y, 15, VmInterface::getString("party.name"));
	s.writeStringC(0x21,   y, 15, VmInterface::getString("party.achp"));
    y += 2;

    uint _partyIndex = 0;
    for (Data::PlayerCharacter *pc : *_party) {
        if (pc) {
            // Clear row before redrawing to avoid stale wider values.
            s.clearBox(_xName, y, 0x26, y, 0);

            const Gfx::GfxBackend::PartyColors &colors =
                g_engine->getGfx().partyColors();
            const bool isSelected = (_partyIndex == _selectedCharIndex - 1);
            if (isSelected) {
                // DisplayParty: the highlighted creature, whatever its state
                s.writeSelectedName(_xName, y, pc->name);
            } else {
                int color;
                if (!pc->enabled)
                    color = colors.nameDisabled;
                else if (pc->combatSide == Data::CS_ENEMY)
                    color = colors.nameEnemy;
                else
                    color = colors.nameFriendly;
                s.writeStringC(_xName, y, color, pc->name);
            }

            // AC/HP column alignment matches original routine behavior.
            const int ac = pc->armorClass.getCurrent();
            const int hp = (int)pc->hitPoints.current;
            const int acCol = 0x20 + acColumnOffset(ac);
            const int hpCol = 0x24 + hpColumnOffset(hp);

            // PrintArmorClass uses one color; PrintHitPoints marks injuries.
            const int acColor = colors.armorClass;
            const int hpColor = (pc->hitPoints.current < pc->hitPoints.max)
                ? colors.hpInjured : colors.hpFull;
            s.writeStringC(acCol, y, acColor, Common::String::format("%d", ac));
            s.writeStringC(hpCol, y, hpColor, Common::String::format("%d", hp));
            y ++;
        }
        ++_partyIndex;
    }

    // Clear one extra line after the list, matching original trailing clear.
    s.clearBox(_xName, y, 0x26, y, 0);
}

void PartyList::nextChar() {
    if (!_party || _party->size() == 0)
        return;

    const uint partySize = (uint)_party->size();
    const uint start = (_selectedCharIndex < partySize) ? (_selectedCharIndex + 1) : 1;
    uint nextIndex = _selectedCharIndex;
    if (findNextSelectableFrom(start, 1, nextIndex)) {
        _selectedCharIndex = nextIndex;
        updateSelectedCharacter();
    }
}

void PartyList::prevChar() {
    if (!_party || _party->size() == 0)
        return;

    const uint partySize = (uint)_party->size();
    const uint start = (_selectedCharIndex > 1) ? (_selectedCharIndex - 1) : partySize;
    uint prevIndex = _selectedCharIndex;
    if (findNextSelectableFrom(start, -1, prevIndex)) {
        _selectedCharIndex = prevIndex;
        updateSelectedCharacter();
    }
}

bool PartyList::handleKeypressDirect(const KeypressMessage &msg) {
    if (!_party || _party->empty())
        return false;

    switch (msg.keycode) {
        case Common::KEYCODE_END:
        case Common::KEYCODE_KP1:
            nextChar();
            draw();
            return true;

        case Common::KEYCODE_HOME:
        case Common::KEYCODE_KP7:
            prevChar();
            draw();
            return true;

        default:
            break;
    }

    return false;
}

bool PartyList::selectAt(const Common::Point &pos) {
    if (!isActive() || !_party || _party->empty())
        return false;

    syncLayoutForGameState();
    const int col = (pos.x - _bounds.left) / FONT_W;
    const int row = (pos.y - _bounds.top) / FONT_H;
    const int firstRow = (int)_yStart + 2;
    if (col < (int)_xName || row < firstRow || row >= firstRow + (int)_party->size())
        return false;

    const uint index = (uint)(row - firstRow + 1);
    if (isSelectableIndex(index) && index != _selectedCharIndex) {
        _selectedCharIndex = index;
        updateSelectedCharacter();
        draw();
    }
    return true;
}

bool PartyList::clickAllowed() {
    const HorizontalMenu *menu = dynamic_cast<const HorizontalMenu *>(g_events->mouseOwner());
    return menu && menu->partySelect();
}

bool PartyList::msgKeypress(const KeypressMessage &msg) {
    return handleKeypressDirect(msg);
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
