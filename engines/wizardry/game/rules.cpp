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
#include "wizardry/game/werdna.h"

namespace Wizardry {

static Goal goalOf(GameType game) {
	switch (game) {
	case kWizardry1:
		return kGoalAmulet;
	case kWizardry2:
		return kGoalStaff;
	case kWizardry3:
		return kGoalOrb;
	case kWizardry5:
		return kGoalSorn;
	default:
		return kGoalNone;
	}
}

Rules makeRules(const Profile &profile) {
	Rules rules;
	const GameType game = (GameType)profile.game;
	const bool pc98 = profile.platform == Common::kPlatformPC98;
	const bool c64 = profile.platform == Common::kPlatformC64;

	rules.scenario = game - kWizardry1 + 1;
	rules.program = game == kWizardry4 ? Rules::kProgramWerdna :
		(game == kWizardry5 ? Rules::kProgramBlock : Rules::kProgramMaze);

	rules.goal = goalOf(game);
	rules.town = !rules.isWerdna();
	rules.createsCharacters = game != kWizardry2 && game != kWizardry3;
	rules.legacies = game == kWizardry3;
	rules.knightPieces = game == kWizardry2;
	rules.galleryRecords = !rules.isBlockMaze();
	rules.linesOf24 = rules.isWerdna() && Werdna::linesOf24();

	// The 1985 program, older than the IBM-PC re-release, with Apple II records
	const bool japanese = game == kWizardry1 && pc98;
	rules.japaneseScreens = japanese;
	rules.fewerPartnerGroups = japanese || game == kWizardry2;
	rules.trapDice = (japanese || game == kWizardry2) ? 7 : 0;
	rules.spellByFirstFit = japanese;
	rules.anyItemWithSpellInFight = japanese;
	rules.poisonEveryStep = japanese;
	rules.restAges = !japanese;
	rules.tavernIdentifies = !japanese;
	rules.sellEquippedAsks = !japanese;

	// PC-98 Wizardry II and III keep some of Wizardry I's ways
	// The C64 has the later program in Wizardry I too
	rules.spellsSkipDead = (rules.scenario >= 2 && !pc98) || c64;
	rules.asleepStillStand = rules.scenario >= 2 && pc98;

	// DOS II and III ask for glyph 0, which their driver leaves out; the C64 driver draws it.
	// The C64 driver draws Wizardry V's glyph 0x80 in black
	const bool noDoorEdge = rules.isBlockMaze() ? c64 : (rules.scenario >= 2 && !pc98 && !c64);
	rules.doorEdgeGlyph = noDoorEdge ? 0 : 0x80;

	rules.moreFightAreas = rules.isBlockMaze() && (pc98 || c64);
	rules.sornGroupsGrow = rules.isBlockMaze() && (pc98 || c64);
	rules.fightPictures = c64 ? 1 : 2;

	return rules;
}

} // End of namespace Wizardry
