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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_SPELL_TARGET_PICKER_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_SPELL_TARGET_PICKER_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/spells/spell_context.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

class PartySelector;

/**
 * NoncombatCastTargetMenu target pick: SelectChar('Cast Spell on whom'),
 * run modally because the spell service asks synchronously. The pick is
 * remembered as castTarget for the next cast of the same cast menu.
 */
class SpellTargetPicker : public Dialog,
		public Goldbox::Spells::ISpellTargetPicker {
public:
	explicit SpellTargetPicker(const Common::String &name);
	~SpellTargetPicker() override;

	/** NoncombatCastMenu entry: castTarget := nil. */
	void resetCastTarget() { _castTarget = nullptr; }
	/** Whether the game screen was shown for a target since the reset. */
	bool wasShown() const { return _shown; }
	void resetShown() { _shown = false; }

	bool pickSingleTarget(
		const Common::Array<Goldbox::Data::PlayerCharacter *> &candidates,
		Goldbox::Data::PlayerCharacter *&picked) override;

	void deactivate() override;
	void draw() override;
	bool msgKeypress(const KeypressMessage &msg) override;
	void handleMenuResult(const MenuResultMessage &result) override;

private:
	PartySelector *_selector;
	Goldbox::Data::PlayerCharacter *_castTarget;
	bool _done;
	bool _shown = false;
	bool _picked;
	int _partyIndex;
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_SPELL_TARGET_PICKER_H
