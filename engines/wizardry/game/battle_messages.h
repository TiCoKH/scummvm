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

#ifndef WIZARDRY_GAME_BATTLE_MESSAGES_H
#define WIZARDRY_GAME_BATTLE_MESSAGES_H

namespace Wizardry {

/**
 * Messages of the fights that have the same number in every game that has
 * them. Others, such as those of sleep and silence, differ in Wizardry V
 * and stand with the fight they belong to.
 */
enum {
	kMsgSlaughtered = 510,
	kMsgLeaveCemetery = 511,
	kMsgFriendly = 1000,
	kMsgFightOrLeave = 1001,
	kMsgFightKey = 1002,
	kMsgLeaveKey = 1003,
	kMsgItemOnPerson = 1011,
	kMsgItemOnGroup = 1012,
	kMsgUseWhich = 1013,
	kMsgUseLeave = 1014,
	kMsgExhausted = 1015,
	kMsgUnknownSpell = 1016,
	kMsgCastOnPerson = 1017,   // '#' stands for the party's size
	kMsgCastOnGroup = 1018,
	kMsgSpellName = 1019,
	kMsgPartySurprises = 1020,
	kMsgMonstersSurprise = 1021,
	kMsgOptFight = 1022,       // "f)IGHT/"
	kMsgOptDispel = 1023,      // "D)ISPELL/"
	kMsgOptSpell = 1024,       // "S)PELL/"
	kMsgOptRest = 1025,        // "U)SE ITEM/p)ARRY/R)UN", in I to III and V also "/T)AKE BACK"
	kMsgDispelWhich = 1028,
	kMsgOrderDispel = 1029,
	kMsgFightWhich = 1030,     // '$' stands for the last group
	kMsgOrderFight = 1031,
	kMsgOrderParry = 1032,
	kMsgPressToFight = 1035,
	kMsgTakeBackOrders = 1036,
	kMsgTakeBackKey = 1037,
	kMsgGodsDoNotHear = 1063,
	kMsgDrainedOne = 1100,
	kMsgDrainedMany = 1101,    // '#' levels
	kMsgBlowIs = 1102,         // "^ IS &", what a blow does besides; the words follow
	kMsgPoisoned = 1103,
	kMsgBlowParalyzed = 1104,
	kMsgBlowStoned = 1105,
	kMsgDecapitatedWord = 1106,
	kMsgMisses = 1107,         // "^ ? % AND MISSES"
	kMsgHitsOnce = 1108,
	kMsgHitsTimes = 1109,
	kMsgIsKilled = 1110,       // "^ IS KILLED!"
	kMsgDecapitated = 1111,
	kMsgNoHelpComes = 1112,
	kMsgHelpAppears = 1113,
	kMsgRunsAway = 1114,
	kMsgDispelFails = 1115,
	kMsgDispelsOne = 1116,
	kMsgDispelsMany = 1117,
	kMsgResists = 1118,        // "^ RESISTS THE SPELL"
	kMsgSpellKilled = 1119,
	kMsgTakesDamage = 1120,
	kMsgIs = 1121,             // "^ IS &", what a spell does
	kMsgIsNot = 1122,
	kMsgRestored = 1123,       // "# HIT POINTS ARE RESTORED TO ^"
	kMsgHealed = 1124,
	kMsgDoesNotWork = 1127,
	kMsgCured = 1131,
	kMsgNotCured = 1132,
	kMsgCannotSpeak = 1133,
	kMsgFizzles = 1134,
	kMsgBreathes = 1135,
	kMsgCasts = 1136,          // "^ CASTS A ?"
	kMsgMonsterVerbs = 1150,   // five of them
	kMsgPartyVerbs = 1155,     // five of them
	kMsgCountAndName = 1300,   // "# ^"

	// Wizardry I to IV: "AN ^" with "A ^" after it, or "THE ^"
	kMsgAttacker = 1330,
	kMsgAttacked = 1370,
	kMsgFallen = 1380,
	kMsgCaller = 1390,
	kMsgRunner = 1400,
	kMsgResister = 1420,
	kMsgAffected = 1430,
	kMsgDamaged = 1460,
	kMsgCaster = 1500,
	kMsgBreather = 1510
};

} // End of namespace Wizardry

#endif // WIZARDRY_GAME_BATTLE_MESSAGES_H
