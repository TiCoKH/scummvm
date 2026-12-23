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


#ifndef GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_CHARACTER_PROFILE_H
#define GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_CHARACTER_PROFILE_H

#include "goldbox/classic/views/dialogs/character_profile.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

/** DisplayChar: Silver Blades' character sheet. */
class SecretCharacterProfile : public Classic::Views::Dialogs::CharacterProfile {
public:
	/** What ModifyCharacterMenu can change; 0-5 are the abilities. */
	enum Field {
		kFieldNone = -1,
		kFieldName = 6,
		kFieldHitPoints = 7,
		kFieldCount = 8
	};

	SecretCharacterProfile(const Common::String &name) : CharacterProfile(name) {}

	void draw() override;
	void redrawStats() override;
	void redrawValuables() override;
	void redrawCombat() override;
	void redrawName() override;
	void drawName() override;

	/** Light a field; in the name, the letter at cursor. */
	void setField(int field, uint cursor = 0);

protected:
	Common::String levelText() const override;

private:
	int _field = kFieldNone;
	uint _cursor = 0;

	Common::String classText() const;
	void drawHeader();
};

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_CHARACTER_PROFILE_H
