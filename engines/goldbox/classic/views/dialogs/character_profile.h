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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_CHARACTER_PROFILE_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_CHARACTER_PROFILE_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Data {
    class PlayerCharacter;
    class ADnDCharacter;
}
namespace Classic {
namespace Views {
namespace Dialogs {

/**
 * DisplayChar: the character sheet the games share. A game's subclass adds
 * what its own sheet does differently.
 */
class CharacterProfile : public Dialog {
public:
    Goldbox::Data::ADnDCharacter *_adnd;

    CharacterProfile(const Common::String &name = "CharacterProfile");
    virtual ~CharacterProfile() {}

    void activate() override;
    void draw() override;
    void handleMenuResult(const MenuResultMessage &result) override;

    virtual void redrawStats();
    virtual void redrawValuables();
    virtual void redrawCombat();
    virtual void redrawName();
    void setHighlightedStat(int index);
    void drawIdentity();
    virtual void drawName();
    void drawStats();
    void drawValuables();
    void drawLevelExp();
    void drawCombat();
    void drawItems();
    void drawStatus();

protected:
    /** The portrait beside the sheet; none by default. */
    virtual void drawPortrait() {}
    /** The class levels after "Level", joined with '/'. */
    virtual Common::String levelText() const;

private:
    int _highlightedStat;

    /**
     * Format damage text in "XdY" or "XdY+Z" format.
     * @return Formatted damage string from current primary weapon damage values.
     */
    Common::String formatDamageText() const;
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
