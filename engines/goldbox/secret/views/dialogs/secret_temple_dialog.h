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
#ifndef GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_TEMPLE_DIALOG_H
#define GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_TEMPLE_DIALOG_H

#include "goldbox/classic/views/dialogs/temple_dialog.h"

namespace Goldbox {

namespace Gen2 {
class Gen2Character;
}

namespace Secret {
namespace Views {
namespace Dialogs {

/** TempleMainMenu: every service is free and done at once. */
class SecretTempleDialog : public Classic::Views::Dialogs::TempleDialog {
public:
	SecretTempleDialog(const Common::String &name) : TempleDialog(name) {}

protected:
	/** In the order of "temple.services". */
	enum Service {
		kCureBlindness = 0,
		kCureDisease,
		kCureLightWounds,
		kCureSeriousWounds,
		kCureCriticalWounds,
		kHeal,
		kNeutralizePoison,
		kRaiseDead,
		kRemoveCurse,
		kStoneToFlesh,
		kServiceCount
	};

	int serviceCount() const override { return kServiceCount; }
	void beginHealService(int index) override;

private:
	// Each returns the string key of its message.
	const char *cureBlindness(Data::ADnDCharacter &pc);
	const char *cureDisease(Data::ADnDCharacter &pc);
	const char *cureWounds(Data::ADnDCharacter &pc, int service);
	const char *neutralizePoison(Data::ADnDCharacter &pc);
	const char *raiseDead(Gen2::Gen2Character &pc);
	const char *removeCurse(Data::ADnDCharacter &pc);
	const char *stoneToFlesh(Data::ADnDCharacter &pc);

	bool removeEffect(Data::ADnDCharacter &pc, uint8 effectId);
	bool removeDiseases(Data::ADnDCharacter &pc);
};

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_TEMPLE_DIALOG_H
