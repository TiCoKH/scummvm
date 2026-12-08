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

#include "wizardry/game/rules.h"

namespace Wizardry {

Rules makeRules(const Profile &profile) {
	Rules rules;
	const GameType game = (GameType)profile.game;
	const bool pc98 = profile.platform == Common::kPlatformPC98;

	rules.scenario = game - kWizardry1 + 1;

	// The 1985 program, older than the IBM-PC re-release. Its scenario
	// records are those of the Apple II.
	const bool japanese = game == kWizardry1 && pc98;
	rules.japaneseScreens = japanese;
	rules.fewerPartnerGroups = japanese || game == kWizardry2;
	rules.trapDice = (japanese || game == kWizardry2) ? 7 : 0;
	rules.spellByFirstFit = japanese;
	rules.anyItemWithSpellInFight = japanese;
	rules.restAges = !japanese;
	rules.tavernIdentifies = !japanese;
	rules.sellEquippedAsks = !japanese;

	// PC-98 Wizardry II and III keep some of Wizardry I's ways
	rules.spellsSkipDead = rules.scenario >= 2 && !pc98;
	rules.asleepStillStand = rules.scenario >= 2 && pc98;
	rules.doorEdgeGlyph = rules.spellsSkipDead ? 0 : 0x80;

	return rules;
}

} // End of namespace Wizardry
