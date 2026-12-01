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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_PARTY_LIST_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_PARTY_LIST_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/data/player_character.h"
#include "common/list.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

class PartyList : public Dialog {
public:
    PartyList(const Common::String &name = "PartyList")
        : Dialog(name), _xName(1), _xAC(33), _yStart(2),
          _selectedCharIndex(1), _party(nullptr),
                    _syncVmSelection(true), _excludedCharacter(nullptr),
                    _hasCustomLayout(false) {}
    virtual ~PartyList() {}

    void activate() override;
    void draw() override;
    bool msgKeypress(const KeypressMessage &msg) override;
    bool handleKeypressDirect(const KeypressMessage &msg);
    bool dispatchKeypress(const KeypressMessage &msg) { return handleKeypressDirect(msg); }
    void setLayout(uint xName, uint xAC, uint yStart) {
        _xName = xName; _xAC = xAC; _yStart = yStart;
        _hasCustomLayout = true;
    }
    void setSyncVmSelection(bool syncVmSelection) { _syncVmSelection = syncVmSelection; }
    void setExcludedCharacter(Goldbox::Data::PlayerCharacter *excludedCharacter) { _excludedCharacter = excludedCharacter; }
    void setSelectedCharIndex(uint selectedCharIndex) { _selectedCharIndex = selectedCharIndex; }
    uint getSelectedCharIndex() const { return _selectedCharIndex; }
    void nextChar();
    void prevChar();

    /**
     * PARTY_iterator: select the member on the clicked row, pos in screen
     * pixels. True if pos is on a member's row, even an excluded one.
     */
    bool selectAt(const Common::Point &pos);

    /** Whether the running menu lets a click select a member. */
    static bool clickAllowed();

private:
    uint _xName, _xAC, _yStart;
    uint _selectedCharIndex;
    Common::List<Goldbox::Data::PlayerCharacter *> *_party;
    bool _syncVmSelection;
    Goldbox::Data::PlayerCharacter *_excludedCharacter;
    bool _hasCustomLayout;

    void syncLayoutForGameState();
    void updateSelectedCharacter();
    bool isSelectableIndex(uint index) const;
    bool findNextSelectableFrom(uint startIndex, int direction, uint &outIndex) const;

};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
