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

#include "wizardry/views/town/castle.h"
#include "wizardry/data/globals.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

enum CastleChoice {
	kTavern,
	kInn,
	kTemple,
	kTradingPost,
	kEdgeOfTown
};

void Castle::drawTown(TownScreens &screens) {
	screens.drawCastleMenu(_menu);
}

void Castle::choose(int result, uint16 ascii) {
	// Wizardry V: only its tavern is done; the other places do nothing yet
	if (g_engine->getGameType() == kWizardry5 && result != kTavern)
		return;

	switch (result) {
	case kTavern:
		addView("Town.Tavern");
		break;

	case kInn:
		// The places below need a party, as in the original
		if (_G(party).size())
			addView("Town.Inn");
		break;

	case kTemple:
		if (_G(party).size())
			addView("Town.Temple");
		break;

	case kTradingPost:
		if (_G(party).size())
			addView("Town.Shop");
		break;

	case kEdgeOfTown:
		addView("Town.Edge");
		break;

	default:
		break;
	}
}

} // End of namespace Town
} // End of namespace Wizardry
