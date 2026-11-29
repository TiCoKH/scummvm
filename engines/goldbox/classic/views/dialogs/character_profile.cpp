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

#include "goldbox/classic/views/dialogs/character_profile.h"
#include "goldbox/events.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/vm_interface.h"
#include "common/keyboard.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

namespace {

const Window kPaneIdentity(1, 1, 27, 5);
const Window kPaneStats(1, 7, 10, 12);
const Window kPaneValuables(11, 7, 24, 14);
const Window kPaneLevelExp(1, 15, 38, 15);
const Window kPaneCombat(1, 17, 38, 18);
const Window kPaneItems(1, 20, 38, 21);
const Window kPaneStatus(1, 22, 38, 22);

} // namespace

using Common::String;

CharacterProfile::CharacterProfile(const Common::String &name)
    : Dialog(name), _adnd(nullptr), _highlightedStat(-1) {
    // Pane rendering uses getSurface(Window), which relies on initialized
    // inner bounds. Set full text-screen bounds for this dialog.
    setBounds(Window(0, 0, 39, 24));
}

void CharacterProfile::activate() {
    _adnd = static_cast<Goldbox::Data::ADnDCharacter *>(VmInterface::getSelectedCharacter());
    Dialog::activate();
}

void CharacterProfile::draw() {
    if (!_adnd)
        return;
	// DisplayChar: the character sheet and portrait use the normal palette,
	// also during character creation.
	::Goldbox::g_engine->getGfx().setPaletteMode(::Goldbox::Gfx::GfxBackend::kPaletteNormal);
	drawWindow(1, 1, 38, 22);

	drawIdentity();
    drawStats();
    drawValuables();
    drawLevelExp();
    drawCombat();
    drawItems();
    drawStatus();
    drawPortrait();
}

void CharacterProfile::handleMenuResult(const MenuResultMessage &result) {
    if (_parent) {
        short value = result._hasIntValue ? (short)result._intValue : 0;
        g_events->postMenuResult(_parent->getName(), result._success,
            result._keyCode, value, Common::String(), true, false);
    }
}

// Clear and redraw only the stats area (rows 7..12, left block)
void CharacterProfile::redrawStats() {
    if (!_adnd)
        return;
    Surface s = getSurface(kPaneStats);
    s.clearBox(0, 0, kPaneStats.width(), kPaneStats.height(), 0);
    drawStats();
}

// Clear and redraw only the valuables/currencies area (rows 7..14, mid-right block)
void CharacterProfile::redrawValuables() {
    if (!_adnd)
        return;
    Surface s = getSurface(kPaneValuables);
    s.clearBox(0, 0, kPaneValuables.width(), kPaneValuables.height(), 0);
    drawValuables();
}

// Clear and redraw only the combat area (rows 17..18, full width of content area)
void CharacterProfile::redrawCombat() {
    if (!_adnd)
        return;
    Surface s = getSurface(kPaneCombat);
    s.clearBox(0, 0, kPaneCombat.width(), kPaneCombat.height(), 0);
    drawCombat();
}

void CharacterProfile::setHighlightedStat(int index) {
    if (index < -1 || index > 6)
        return;
    if (_highlightedStat == index)
        return;

    _highlightedStat = index;
    redrawStats();
    redrawCombat();
}

// Clear and redraw only the name area (row 1, name and NPC indicator)
void CharacterProfile::redrawName() {
    if (!_adnd)
        return;
    Surface s = getSurface(kPaneIdentity);
    s.clearBox(0, 0, kPaneIdentity.width(), 0, 0);
    drawName();
}

void CharacterProfile::drawName() {
    Surface s = getSurface(kPaneIdentity);
	s.writeStringC(0, 0, _adnd->getNameColor(), _adnd->name);
    if (_adnd->isNpc())
        s.writeStringC(_adnd->name.size() + 3, 0, 10, VmInterface::getString("profile.npc"));
}

void CharacterProfile::drawIdentity() {
    Surface s = getSurface(kPaneIdentity);
    drawName();
	String raceClass = VmInterface::getString(String::format("stats.gender.%d", _adnd->gender));
    raceClass += " ";
    raceClass += VmInterface::getString(String::format("stats.races.%d", _adnd->race));
    raceClass += VmInterface::getString("profile.age");
    raceClass += String::format("%d", _adnd->age);
    s.writeStringC(0, 2, 15, raceClass);
    s.writeStringC(0, 3, 15, VmInterface::getString(String::format("stats.alignments.%d", _adnd->alignment)));
    s.writeStringC(0, 4, 15, VmInterface::getString(String::format("stats.classes.%d", _adnd->classType)));
}

void CharacterProfile::drawStats() {
    Surface s = getSurface(kPaneStats);
    static const char *const kLabels[6] = {
        "profile.str", "profile.int", "profile.wis",
        "profile.dex", "profile.con", "profile.cha"
    };
    const uint8 values[6] = {
        _adnd->abilities.strength.current,
        _adnd->abilities.intelligence.current,
        _adnd->abilities.wisdom.current,
        _adnd->abilities.dexterity.current,
        _adnd->abilities.constitution.current,
        _adnd->abilities.charisma.current
    };
    for (int i = 0; i < 6; ++i) {
        const int color = _highlightedStat == i ? 15 : 10;
        s.writeStringC(0, i, color, VmInterface::getString(kLabels[i]));
        // PrintStat: a value below 10 moves one column right.
        s.writeStringC(values[i] < 10 ? 5 : 4, i, color,
            String::format("%d", values[i]));
    }

    const uint8 strEx = _adnd->abilities.strException.current;
    if (values[0] == 18 && strEx > 0 && strEx <= 100) {
        const int color = _highlightedStat == 0 ? 15 : 10;
        s.writeStringC(6, 0, color, strEx == 100 ? String("(00)")
            : String::format("(%02d)", strEx));
    }
}

void CharacterProfile::drawValuables() {
    Surface s = getSurface(kPaneValuables);
    int y = 0;
    int nameRAlign = 9;
    for (int i = Goldbox::Data::VALUABLE_COUNT - 1; i >= 0; --i) {
        uint16 count = _adnd->valuableItems[static_cast<Goldbox::Data::ValuableType>(i)];
        if (count != 0) {
            String name = VmInterface::getString(String::format("stats.currencies.%d", i));
            s.writeStringC(nameRAlign-name.size(), y, 10, name);
            s.writeStringC(10, y, 10, String::format("%d", count));
            y++;
        }
    }
}

void CharacterProfile::drawLevelExp() {
    const String levelStr = levelText();
    Surface s = getSurface(kPaneLevelExp);
    s.writeStringC(0, 0, 15, VmInterface::getString("profile.level"));
    if (!levelStr.empty())
        s.writeStringC(6, 0, 15, levelStr);

    s.writeStringC(16, 0, 15, VmInterface::getString("profile.exp"));
    s.writeStringC(20, 0, 15, String::format("%u", _adnd->experiencePoints));
}

String CharacterProfile::levelText() const {
    String text;
    for (int i = 0; i < 8; ++i) {
        const int level = _adnd->levels.levels[i];
        if (level > 0) {
            if (!text.empty())
                text += "/";
            text += String::format("%d", level);
        }
    }
    return text;
}

void CharacterProfile::drawCombat() {
    Surface s = getSurface(kPaneCombat);
    s.writeStringC(0, 0, 15, "AC");
    s.writeStringC(3, 0, 10, String::format("%d", _adnd->armorClass.getCurrent()));
    const int hpColor = _highlightedStat == 6 ? 15 : 10;
    s.writeStringC(0, 1, hpColor, "HP");
    s.writeStringC(3, 1, hpColor, String::format("%d", _adnd->hitPoints.current));
    s.writeStringC(8, 0, 15, VmInterface::getString("profile.thac0"));
    s.writeStringC(14, 0, 10, String::format("%d", _adnd->thac0.getCurrent()));
	s.writeStringC(7, 1, 15, VmInterface::getString("profile.damage"));
    s.writeStringC(14, 1, 10, formatDamageText());
    s.writeStringC(21, 0, 15, VmInterface::getString("profile.encumbrance"));
    s.writeStringC(33, 0, 10, String::format("%d", _adnd->encumbrance));
    s.writeStringC(24, 1, 15, VmInterface::getString("profile.movement"));
    s.writeStringC(33, 1, 10, String::format("%d", _adnd->movement.base));
}

void CharacterProfile::drawItems() {
    Surface s = getSurface(kPaneItems);
    using Goldbox::Data::Items::Slot;
    const Goldbox::Data::Items::CharacterItem *weapon = _adnd->getEquippedItem(Slot::S_MAIN_HAND);
    if (weapon) {
        s.writeStringC(0, 0, 15, VmInterface::getString("profile.weapon"));
        s.writeStringC(7, 0, 10, weapon->getDisplayName());
    }

    const Goldbox::Data::Items::CharacterItem *armor = _adnd->getEquippedItem(Slot::S_BODY_ARMOR);
    if (armor) {
        s.writeStringC(1, 1, 15, VmInterface::getString("profile.armor"));
        s.writeStringC(7, 1, 10, armor->getDisplayName());
    }
}

void CharacterProfile::drawStatus() {
    Surface s = getSurface(kPaneStatus);
    s.writeStringC(0, 0, 15, VmInterface::getString("profile.status"));
    s.writeStringC(7, 0, 10, VmInterface::getString(String::format("stats.conditions.%d", _adnd->healthStatus)));
}

Common::String CharacterProfile::formatDamageText() const {
    if (!_adnd)
        return "";

    // Base "X d Y" format with optional modifier
	Common::String text = Common::String::format("%d", static_cast<int>(_adnd->curPrimaryRoll.action.roll.diceNum)) +
                          "d" +
                          Common::String::format("%d", static_cast<int>(_adnd->curPrimaryRoll.action.roll.diceSides));

    if (_adnd->curPrimaryRoll.action.modifier != 0) {
        text += Common::String::format("%+d", static_cast<int>(_adnd->curPrimaryRoll.action.modifier));
    }

    return text;
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
