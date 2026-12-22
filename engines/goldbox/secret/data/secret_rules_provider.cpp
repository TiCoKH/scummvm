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

#include "goldbox/secret/data/secret_rules_provider.h"
#include "goldbox/data/effects/effect_ids.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Secret {

using namespace Goldbox::Data;
using namespace Goldbox::Data::Rules;
namespace Spells = Goldbox::Data::Spells;

namespace {

const uint8 kMaxLevel = SecretRulesProvider::kMaxLevel;

// Cleric .. Thief; there is no monk.
const uint8 kClassCount = 7;

// Alignments per class: count, then the alignment ids.
const ClassAlignmentDef kClassAlignment[] = {
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric
	{5, {1, 3, 4, 5, 7, 0, 0, 0, 0}}, // Druid
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Fighter
	{1, {0, 0, 0, 0, 0, 0, 0, 0, 0}}, // Paladin
	{3, {0, 3, 6, 0, 0, 0, 0, 0, 0}}, // Ranger
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Magic-User
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Thief
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Monk
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Fighter
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Fighter/Magic-User
	{3, {0, 3, 6, 0, 0, 0, 0, 0, 0}}, // Cleric/Ranger
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Magic-User
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Thief
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Fighter/Magic-User
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Fighter/Thief
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Fighter/Magic-User/Thief
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Magic-User/Thief
};

// Classes per race (race 0 is the monster).
const RaceClassDef kRaceClasses[] = {
	{0, {}}, // Monster
	{3, {2, 6, 14}}, // Dwarf
	{7, {2, 5, 6, 13, 14, 15, 16}}, // Elf
	{3, {2, 6, 14}}, // Gnome
	{13, {0, 2, 5, 6, 4, 8, 10, 9, 11, 13, 14, 15, 16}}, // Half-Elf
	{3, {2, 6, 14}}, // Halfling
	{0, {}}, // Half-Orc: not in this game
	{6, {0, 2, 5, 6, 3, 4}}, // Human
};

// THAC0 by class and level 0-18.
const thac0Bases kThac0ByClass[BASE_CLASS_NUM] = {
	{ {40, 40, 40, 40, 42, 42, 42, 44, 44, 44, 46, 46, 46, 48, 48, 48, 50, 50, 50} }, // Cleric
	{ {40, 40, 40, 40, 42, 42, 42, 44, 44, 44, 46, 46, 46, 48, 48, 48, 50, 50, 50} }, // Druid
	{ {39, 40, 40, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57} }, // Fighter
	{ {40, 40, 40, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57} }, // Paladin
	{ {40, 40, 40, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57} }, // Ranger
	{ {39, 39, 39, 39, 39, 39, 41, 41, 41, 41, 41, 43, 43, 43, 43, 43, 46, 46, 46} }, // Magic-User
	{ {40, 40, 40, 40, 40, 41, 41, 41, 41, 44, 44, 44, 44, 46, 46, 46, 46, 48, 48} }, // Thief
	{ {0} } // Monk: not in this game
};

// Starting age per race and base class (Cleric .. Thief): base + dice.
const Common::Array< Common::Array<AgeDefEntry> > kAgeDefs = {
	{ {250, 2, 20}, {0, 0, 0}, {40, 5, 4}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {75, 3, 6} }, // Dwarf
	{ {650, 10, 10}, {0, 0, 0}, {130, 5, 6}, {0, 0, 0}, {0, 0, 0}, {150, 5, 6}, {100, 5, 6} }, // Elf
	{ {300, 3, 12}, {0, 0, 0}, {60, 5, 4}, {0, 0, 0}, {0, 0, 0}, {100, 2, 12}, {80, 5, 4} }, // Gnome
	{ {40, 2, 4}, {0, 0, 0}, {22, 3, 4}, {0, 0, 0}, {0, 0, 0}, {30, 2, 8}, {22, 3, 8} }, // Half-Elf
	{ {0, 0, 0}, {0, 0, 0}, {20, 3, 4}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {40, 2, 4} }, // Halfling
	{ {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0} }, // Half-Orc
	{ {18, 1, 4}, {18, 1, 4}, {15, 1, 4}, {17, 1, 4}, {20, 1, 4}, {24, 2, 4}, {18, 1, 4} }, // Human
};

// Thief base chances, levels 1-18: PP, OL, FT, MS, HS, HN, CW, RL.
const ThiefSkills kThiefSkills[] = {
	{ 30, 25, 20, 15, 10, 10, 85,  0 }, // Level 1
	{ 35, 29, 25, 21, 15, 10, 86,  0 }, // Level 2
	{ 40, 33, 30, 27, 20, 15, 87,  0 }, // Level 3
	{ 45, 37, 35, 33, 25, 15, 88, 20 }, // Level 4
	{ 50, 42, 40, 40, 31, 20, 90, 25 }, // Level 5
	{ 55, 47, 45, 47, 37, 20, 92, 30 }, // Level 6
	{ 60, 52, 50, 55, 43, 25, 94, 35 }, // Level 7
	{ 65, 57, 55, 62, 49, 25, 96, 40 }, // Level 8
	{ 70, 62, 60, 70, 56, 30, 98, 45 }, // Level 9
	{ 80, 67, 65, 78, 63, 30, 99, 50 }, // Level 10
	{ 90, 72, 70, 86, 70, 35, 99, 55 }, // Level 11
	{ 100, 77, 75, 94, 77, 35, 99, 60 }, // Level 12
	{ 105, 82, 80, 99, 85, 40, 99, 65 }, // Level 13
	{ 110, 87, 85, 99, 93, 40, 99, 70 }, // Level 14
	{ 115, 92, 90, 99, 99, 50, 100, 75 }, // Level 15
	{ 125, 97, 95, 99, 99, 50, 100, 80 }, // Level 16
	{ 125, 99, 99, 99, 99, 55, 100, 80 }, // Level 17
	{ 130, 99, 99, 99, 99, 55, 100, 85 }, // Level 18
};

// The original has the half-orc row last and reads it for human thieves.
const ThiefRaceAdjustments kThiefRaceAdjustments[] = {
	{   0,  10,  15,   0,   0,   0, -10,  -5 }, // Dwarf
	{   5,  -5,   0,   5,  10,   5,   0,   0 }, // Elf
	{   0,   5,  10,   5,   5,  10, -15,   0 }, // Gnome
	{  10,   0,   0,   0,   5,   0,   0,   0 }, // Half-Elf
	{   5,   5,   5,  10,  15,   5, -15,  -5 }, // Halfling
	{   0,   0,   0,   0,   0,   0,   0,   0 }, // Half-Orc
	{  -5,   5,   5,   0,   0,   5,   5, -10 }, // Human
};

// Dexterity 9-19: PP, OL, FT, MS, HS (climbing has none).
const ThiefDexterityAdjustments kThiefDexterityAdjustments[] = {
	{ -15, -10, -10, -20, -10, 0 }, // 9
	{ -19,  -5, -10, -15,  -5, 0 }, // 10
	{  -5,   0,  -5, -10,   0, 0 }, // 11
	{   0,   0,   0,  -5,   0, 0 }, // 12
	{   0,   0,   0,   0,   0, 0 }, // 13
	{   0,   0,   0,   0,   0, 0 }, // 14
	{   0,   0,   0,   0,   0, 0 }, // 15
	{   0,  -5,   0,   0,   0, 0 }, // 16
	{   5,  10,   0,   5,   5, 0 }, // 17
	{  10,  15,   5,  10,  10, 0 }, // 18
	{  15,  20,  10,  12,  12, 0 }, // 19
};

// strMinM, strMinF, strMaxM, strMaxF, extStrMaxM, extStrMaxF,
// intMin, intMax, wisMin, wisMax, dexMin, dexMax, conMin, conMax, chaMin, chaMax
const RaceStatMinMax kRaceStatMinMax[] = {
	{   8,   8,  18,  17,  99,   0,   3,  18,   3,  18,   3,  17,  12,  19,   3,  16 }, // Dwarf
	{   3,   3,  18,  16,  75,   0,   8,  18,   3,  18,   7,  19,   6,  18,   8,  18 }, // Elf
	{   6,   6,  18,  15,  50,   0,   7,  18,   3,  18,   3,  18,   8,  18,   3,  18 }, // Gnome
	{   3,   3,  18,  17,  90,   0,   4,  18,   3,  18,   6,  18,   6,  18,   3,  18 }, // Half-Elf
	{   6,   6,  17,  14,   0,   0,   6,  18,   3,  17,   8,  18,  10,  19,   3,  18 }, // Halfling
	{   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 }, // Half-Orc
	{   3,   3,  18,  18, 100,  50,   3,  18,   3,  18,   3,  18,   3,  18,   3,  18 }, // Human
};

// Young, adult, middle, old, venerable.
const AgeCategories kAgeCategories[] = {
	{ 50, 150, 250, 350, 450 }, // Dwarf
	{ 175, 550, 875, 1200, 1600 }, // Elf
	{ 90, 300, 450, 600, 750 }, // Gnome
	{ 40, 100, 175, 250, 325 }, // Half-Elf
	{ 33, 68, 101, 144, 199 }, // Halfling
	{ 0, 0, 0, 0, 0 }, // Half-Orc
	{ 20, 40, 60, 90, 120 }, // Human
};

// Str, Int, Wis, Dex, Con, Cha.
const ClassMinStats kClassMinStats[] = {
	{  6,  6,  9,  0,  0,  0 }, // Cleric
	{  0,  0, 12,  0,  0, 15 }, // Druid
	{  9,  0,  6,  6,  7,  0 }, // Fighter
	{ 12,  9, 13,  0,  9, 17 }, // Paladin
	{ 13, 13, 14,  0, 14,  0 }, // Ranger
	{  0,  9,  6,  6,  0,  0 }, // Magic-User
	{  6,  6,  0,  9,  0,  0 }, // Thief
	{ 15,  0, 15, 15, 11,  0 }, // Monk
	{  9,  0,  9,  0,  0,  0 }, // Cleric/Fighter
	{  9,  9,  9,  0,  0,  0 }, // Cleric/Fighter/Magic-User
	{  0, 13, 14,  0, 14,  0 }, // Cleric/Ranger
	{  0,  9,  9,  0,  0,  0 }, // Cleric/Magic-User
	{  0,  0,  9,  9,  0,  0 }, // Cleric/Thief
	{  9,  9,  0,  0,  0,  0 }, // Fighter/Magic-User
	{  9,  0,  0,  9,  0,  0 }, // Fighter/Thief
	{  9,  9,  0,  9,  0,  0 }, // Fighter/Magic-User/Thief
	{  0,  9,  0,  9,  0,  0 }, // Magic-User/Thief
};

// One class: the experience to leave levels 1-17 (-1: the class stops
// there) and the spell slots of levels 1-7 it gains on reaching 2-18.
struct ClassExperience {
	int32 thresholds[kMaxLevel - 1];
	SpellSlots slots[kMaxLevel - 1];
};

const ClassExperience kClassExperience[kClassCount] = {
	{ // Cleric
		{
			1501, 3001, 6001, 13001, 27501, 55001, 110001, 225001, 450001,
			675001, 900001, 1125001, 1350001, 1575001, -1, -1, -1
		},
		{
			{ { 1, 0, 0, 0, 0, 0, 0 } }, { { 0, 1, 0, 0, 0, 0, 0 } }, { { 1, 1, 0, 0, 0, 0, 0 } },
			{ { 0, 1, 1, 0, 0, 0, 0 } }, { { 0, 0, 1, 0, 0, 0, 0 } }, { { 0, 0, 0, 1, 0, 0, 0 } },
			{ { 0, 0, 1, 1, 0, 0, 0 } }, { { 1, 1, 0, 0, 1, 0, 0 } }, { { 0, 0, 0, 1, 1, 0, 0 } },
			{ { 1, 0, 1, 0, 0, 1, 0 } }, { { 1, 1, 1, 0, 0, 1, 0 } }, { { 0, 1, 1, 1, 0, 0, 0 } },
			{ { 0, 0, 0, 1, 1, 0, 0 } }, { { 1, 1, 1, 0, 1, 0, 0 } }, { { 0, 0, 0, 1, 1, 1, 1 } },
			{ { 1, 1, 1, 0, 0, 0, 0 } }, { { 0, 0, 0, 1, 1, 1, 0 } }
		}
	},
	{ // Druid
		{
			-1, -1, -1, -1, -1, -1, -1, -1, -1,
			-1, -1, -1, -1, -1, -1, -1, -1
		},
		{
			{ { 0 } }
		}
	},
	{ // Fighter
		{
			2001, 4001, 8001, 18001, 35001, 70001, 125001, 250001, 500001,
			750001, 1000001, 1250001, 1500001, 1750001, -1, -1, -1
		},
		{
			{ { 0 } }
		}
	},
	{ // Paladin
		{
			2751, 5501, 12001, 24001, 45001, 95001, 175001, 350001, 700001,
			1050001, 1400001, 1750001, 2100001, 2460001, -1, -1, -1
		},
		{
			{ { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } },
			{ { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } },
			{ { 0, 0, 0, 0, 0, 0, 0 } }, { { 1, 0, 0, 0, 0, 0, 0 } }, { { 1, 0, 0, 0, 0, 0, 0 } },
			{ { 0, 1, 0, 0, 0, 0, 0 } }, { { 0, 1, 0, 0, 0, 0, 0 } }, { { 0, 0, 1, 0, 0, 0, 0 } },
			{ { 1, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 1, 0, 0, 0 } }, { { 0, 0, 0, 1, 0, 0, 0 } },
			{ { 0, 0, 1, 0, 0, 0, 0 } }, { { 0, 0, 0, 1, 0, 0, 0 } }
		}
	},
	{ // Ranger
		{
			2251, 4501, 10001, 20001, 40001, 90001, 150001, 225001, 325001,
			650001, 975001, 1300001, 1625001, 1950001, -1, -1, -1
		},
		{
			{ { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } },
			{ { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } },
			{ { 1, 0, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 1, 0, 0, 0 } }, { { 1, 0, 0, 0, 0, 0, 0 } },
			{ { 0, 0, 0, 1, 0, 0, 0 } }, { { 0, 1, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 1, 0, 0 } },
			{ { 0, 1, 0, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 1, 0, 0 } }, { { 0, 0, 1, 0, 0, 0, 0 } },
			{ { 0, 0, 1, 0, 0, 0, 0 } }, { { 0, 0, 0, 0, 0, 0, 0 } }
		}
	},
	{ // Magic-User
		{
			2501, 5001, 10001, 22501, 40001, 60001, 90001, 135001, 250001,
			375001, 750001, 1125001, 1500001, 1875001, -1, -1, -1
		},
		{
			{ { 1, 0, 0, 0, 0, 0, 0 } }, { { 0, 1, 0, 0, 0, 0, 0 } }, { { 1, 1, 0, 0, 0, 0, 0 } },
			{ { 1, 0, 1, 0, 0, 0, 0 } }, { { 0, 0, 1, 0, 0, 0, 0 } }, { { 0, 1, 0, 1, 0, 0, 0 } },
			{ { 0, 0, 1, 1, 0, 0, 0 } }, { { 0, 0, 0, 0, 1, 0, 0 } }, { { 0, 1, 0, 0, 1, 0, 0 } },
			{ { 0, 0, 1, 1, 1, 0, 0 } }, { { 0, 0, 0, 1, 1, 1, 0 } }, { { 1, 1, 1, 0, 0, 1, 0 } },
			{ { 0, 0, 0, 0, 0, 0, 1 } }, { { 0, 0, 0, 1, 1, 0, 0 } }, { { 0, 0, 0, 0, 0, 1, 1 } },
			{ { 0, 0, 0, 0, 0, 0, 1 } }, { { 0, 0, 0, 0, 0, 0, 0 } }
		}
	},
	{ // Thief
		{
			1251, 2501, 5001, 10001, 20001, 42501, 70001, 110001, 160001,
			220001, 440001, 660001, 880001, 1100001, 1320001, 1540001, 1760001
		},
		{
			{ { 0 } }
		}
	},
};

// What a first-level thief starts with; other classes get nothing.
const DiceRoll kThiefGoldRoll = { 2, 6 };

const DiceRoll kInitGoldRolls[kClassCount] = {
	{ 3, 6 }, // Cleric
	{ 3, 6 }, // Druid
	{ 5, 4 }, // Fighter
	{ 5, 4 }, // Paladin
	{ 5, 4 }, // Ranger
	{ 2, 4 }, // Magic-User
	{ 2, 6 }, // Thief
};

// First-level hit dice; the cleric really rolls two.
const DiceRoll kHPRolls[kClassCount] = {
	{ 2, 8 }, // Cleric
	{ 1, 8 }, // Druid
	{ 1, 10 }, // Fighter
	{ 1, 10 }, // Paladin
	{ 2, 8 }, // Ranger
	{ 1, 4 }, // Magic-User
	{ 1, 6 }, // Thief
};

// Paralysis, petrification, rod/staff/wand, breath, spell; levels 1-18.
const SavingThrows kSavingThrows[kClassCount][kMaxLevel] = {
	{ // Cleric
		{ 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 },
		{  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 },
		{  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 },
		{  6,  9, 10, 12, 11 }, {  6,  9, 10, 12, 11 }, {  6,  9, 10, 12, 11 },
		{  5,  8,  9, 11, 10 }, {  5,  8,  9, 11, 10 }, {  5,  8,  9, 11, 10 },
		{  4,  7,  8, 10,  9 }, {  4,  7,  8, 10,  9 }, {  4,  7,  8, 10,  9 }
	},
	{ // Druid
		{ 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 },
		{  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 },
		{  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 },
		{  6,  9, 10, 12, 11 }, {  6,  9, 10, 12, 11 }, {  6,  9, 10, 12, 11 },
		{  5,  8,  9, 11, 10 }, {  5,  8,  9, 11, 10 }, {  5,  8,  9, 11, 10 },
		{  4,  7,  8, 10,  9 }, {  4,  7,  8, 10,  9 }, {  4,  7,  8, 10,  9 }
	},
	{ // Fighter
		{ 14, 15, 16, 17, 17 }, { 14, 15, 16, 17, 17 }, { 13, 14, 15, 16, 16 },
		{ 13, 14, 15, 16, 16 }, { 11, 12, 13, 13, 14 }, { 11, 12, 13, 13, 14 },
		{ 10, 11, 12, 12, 13 }, { 10, 11, 12, 12, 13 }, {  8,  9, 10,  9, 11 },
		{  8,  9, 10,  9, 11 }, {  7,  8,  9,  8, 10 }, {  7,  8,  9,  8, 10 },
		{  5,  6,  7,  5,  8 }, {  5,  6,  7,  5,  8 }, {  4,  5,  6,  4,  7 },
		{  4,  5,  6,  4,  7 }, {  3,  4,  5,  4,  6 }, {  3,  4,  5,  4,  6 }
	},
	{ // Paladin
		{ 12, 13, 14, 15, 15 }, { 12, 13, 14, 15, 15 }, { 11, 12, 13, 14, 14 },
		{ 11, 12, 13, 14, 14 }, {  9,  9, 11, 11, 12 }, {  9,  9, 11, 11, 12 },
		{  8,  9, 10, 10, 11 }, {  9,  9, 10, 10, 11 }, {  6,  7,  8,  7,  9 },
		{  6,  7,  8,  7,  9 }, {  5,  6,  7,  6,  8 }, {  5,  6,  7,  6,  8 },
		{  3,  4,  5,  3,  6 }, {  3,  4,  5,  3,  6 }, {  2,  3,  4,  2,  5 },
		{  2,  3,  4,  2,  5 }, {  1,  2,  3,  2,  4 }, {  1,  2,  3,  2,  4 }
	},
	{ // Ranger
		{ 14, 15, 16, 17, 17 }, { 14, 15, 16, 17, 17 }, { 13, 14, 15, 16, 16 },
		{ 13, 14, 15, 16, 16 }, { 11, 12, 13, 13, 14 }, { 11, 12, 13, 13, 14 },
		{ 10, 11, 12, 12, 13 }, { 10, 11, 12, 12, 13 }, {  8,  9, 10,  9, 11 },
		{  8,  9, 10,  9, 11 }, {  7,  8,  9,  8, 10 }, {  7,  8,  9,  8, 10 },
		{  5,  6,  7,  5,  8 }, {  5,  6,  7,  5,  8 }, {  4,  5,  6,  4,  7 },
		{  4,  5,  6,  4,  7 }, {  3,  4,  5,  4,  6 }, {  3,  4,  5,  4,  6 }
	},
	{ // Magic-User
		{ 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 },
		{ 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 }, { 13, 11,  9, 13, 10 },
		{ 13, 11,  9, 13, 10 }, { 13, 11,  9, 13, 10 }, { 13, 11,  9, 13, 10 },
		{ 13, 11,  9, 13, 10 }, { 11,  9,  7, 11,  8 }, { 11,  9,  7, 11,  8 },
		{ 11,  9,  7, 11,  8 }, { 11,  9,  7, 11,  8 }, { 11,  9,  7, 11,  8 },
		{ 10,  7,  5,  9,  6 }, { 10,  7,  5,  9,  6 }, { 10,  7,  5,  9,  6 }
	},
	{ // Thief
		{ 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 },
		{ 13, 12, 14, 16, 15 }, { 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 },
		{ 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 }, { 11, 10, 10, 14, 11 },
		{ 11, 10, 10, 14, 11 }, { 11, 10, 10, 14, 11 }, { 11, 10, 10, 14, 11 },
		{ 10,  9,  8, 13,  9 }, { 10,  9,  8, 13,  9 }, { 10,  9,  8, 13,  9 },
		{ 10,  9,  8, 13,  9 }, {  9,  8,  6, 12,  7 }, {  9,  8,  6, 12,  7 }
	},
};

const uint8 kClassItemLimitBits[kClassCount] = {
	0x02, 0x10, 0x08, 0x40, 0x40, 0x01, 0x04
};

// The last level that still adds the Constitution bonus.
const uint8 kConBonusLevelCaps[kClassCount] = {
	10, 15, 10, 10, 11, 12, 11
};

// Constitution 3-25.
const int8 kConHPModifier[] = {
	-2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
};

// Spells 1-117. The unnamed ones are item powers.
// spellClass, spellLevel, fixedRange, perLvlRange, fixedDuration, perLvlDuration,
// areaOfEffect, targetType, damageOnSave, saveVerse, effectId, whenCast, castTime,
// priority, isOffensive, minAITargets
const Common::Array<Spells::SpellEntry> kSpellEntries = {
	Spells::SpellEntry(), // spell ids start at 1
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 6, 0, 6, 0, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 1, Spells::IN_BOTH, 10, 1, 0, 0), // Bless
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 6, 0, 6, 0, Spells::AREA_DIAMETER_5, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 2, Spells::IN_COMBAT, 10, 1, 1, 0), // Curse
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 5, 0, 0, 0), // Cure Light Wounds
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 5, 1, 1, 0), // Cause Light Wounds
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 3, 0, 10, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 5, Spells::IN_BOTH, 1, 0, 0, 0), // Detect Magic
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 0, 0, 0, 3, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 8, Spells::IN_BOTH, 4, 1, 0, 0), // Protection From Evil
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 0, 0, 0, 3, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 9, Spells::IN_BOTH, 4, 1, 0, 0), // Protection from Good
	Spells::SpellEntry(Spells::SC_CLERIC, 1, 0, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 10, Spells::IN_BOTH, 10, 0, 0, 0), // Resist Cold
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 2, 1, 0), // Burning Hands
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 12, 0, 60, 60, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 11, Spells::IN_COMBAT, 1, 5, 1, 0), // Charm Person
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 2, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 5, Spells::IN_BOTH, 1, 0, 0, 0), // Detect Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 2, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 12, Spells::IN_BOTH, 1, 0, 0, 0), // Enlarge
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 2, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NEGATES, Spells::SVS_SPELL, 12, Spells::IN_BOTH, 1, 0, 1, 0), // Reduce
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 14, Spells::IN_CAMP, 1, 0, 0, 0), // Friends
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 6, 4, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 5, 1, 0), // Magic Missile
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 8, Spells::IN_BOTH, 1, 1, 0, 0), // Protection From Evil
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 9, Spells::IN_BOTH, 1, 1, 0, 0), // Protection From Good
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 2, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 16, Spells::IN_CAMP, 10, 0, 0, 0), // Read Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0, 0, 0, 5, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 17, Spells::IN_BOTH, 1, 2, 0, 0), // Shield
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 2, 1, 0), // Shocking Grasp
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 3, 4, 0, 5, Spells::AREA_SPECIAL, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 53, Spells::IN_COMBAT, 1, 4, 1, 1), // Sleep
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 0, 0, 30, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 19, Spells::IN_CAMP, 5, 0, 0, 0), // Find Traps
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 6, 0, 4, 1, Spells::AREA_TARGET_3, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 52, Spells::IN_COMBAT, 5, 7, 1, 0), // Hold Person
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 0, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 20, Spells::IN_BOTH, 5, 0, 0, 0), // Resist Fire
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 12, 0, 0, 2, Spells::AREA_DIAMETER_U, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 21, Spells::IN_COMBAT, 5, 2, 1, 1), // Silence, 15' Radius
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 0, 0, 0, 60, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 22, Spells::IN_CAMP, 1, 0, 0, 0), // Slow Poison
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 3, 0, 0, 0, Spells::AREA_LVL_SCALE, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 51, Spells::IN_COMBAT, 5, 0, 1, 0), // Snake Charm
	Spells::SpellEntry(Spells::SC_CLERIC, 2, 3, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 23, Spells::IN_BOTH, 5, 1, 0, 0), // Spiritual Hammer
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0, 4, 0, 5, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 24, Spells::IN_BOTH, 2, 1, 0, 0), // Detect Invisibility
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 25, Spells::IN_BOTH, 2, 2, 0, 0), // Invisibility
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_CAMP, 1, 0, 0, 0), // Knock
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0, 0, 0, 2, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 28, Spells::IN_BOTH, 2, 3, 0, 0), // Mirror Image
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 1, 1, 0, 1, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 29, Spells::IN_COMBAT, 2, 1, 1, 0), // Ray of Enfeeblement
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 3, 0, 0, 1, Spells::AREA_SPECIAL, Spells::ST_COMBAT, Spells::DMG_UNKNOWN_3, Spells::SVS_POISON, 30, Spells::IN_COMBAT, 2, 4, 1, 1), // Stinking Cloud
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0, 0, 0, 60, Spells::AREA_CASTER, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 38, Spells::IN_CAMP, 10, 0, 0, 0), // Strength
	Spells::SpellEntry(Spells::SC_CLERIC, 6, 5, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 0, 2, 0, 0), // Heal
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 10, 0, 0, 0), // Cure Blindness
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 33, Spells::IN_COMBAT, 10, 3, 1, 0), // Cause Blindness
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_CAMP, 100, 0, 0, 0), // Cure Disease
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 34, Spells::IN_COMBAT, 100, 4, 1, 0), // Cause Disease
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 6, 0, 0, 0, Spells::AREA_SPECIAL, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 4, 1, 1, 1), // Dispel Magic
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 0, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 49, Spells::IN_BOTH, 6, 5, 0, 0), // Prayer
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 6, 0, 0, 0), // Remove Curse
	Spells::SpellEntry(Spells::SC_CLERIC, 3, 255, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 36, Spells::IN_COMBAT, 6, 2, 1, 0), // Bestow Curse
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 37, Spells::IN_COMBAT, 1, 4, 0, 0), // Blink
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 12, 0, 0, 1, Spells::AREA_SPECIAL, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 3, 1, 1, 1), // Dispel Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 10, 4, 0, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 3, 7, 1, 3), // Fireball
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 6, 0, 3, 1, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 39, Spells::IN_BOTH, 3, 5, 0, 0), // Haste
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 12, 0, 0, 2, Spells::AREA_TARGET_4, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 52, Spells::IN_COMBAT, 3, 6, 1, 0), // Hold Person
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0, 0, 0, 0, Spells::AREA_SPECIAL, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 25, Spells::IN_BOTH, 3, 1, 0, 0), // Invisibility, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 4, 4, 0, 0, Spells::AREA_LOS_TILE, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 3, 7, 1, 0), // Lightning Bolt
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 45, Spells::IN_BOTH, 3, 1, 0, 0), // Protection From Evil, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 46, Spells::IN_BOTH, 3, 2, 0, 0), // Protection From Good, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 41, Spells::IN_BOTH, 3, 3, 0, 0), // Protection From Normal Missiles
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 9, 4, 3, 1, Spells::AREA_DIAMETER_5, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 42, Spells::IN_COMBAT, 3, 4, 1, 0), // Slow
	Spells::SpellEntry(Spells::SC_CLERIC, 6, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 10, 0, 1, 0), // Harm
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 39, Spells::IN_BOTH, 0, 3, 0, 0), // 57
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 7, 0, 0, 0), // Cure Serious Wounds
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 113, Spells::IN_BOTH, 0, 2, 0, 0), // 59
	Spells::SpellEntry(Spells::SC_ITEM, 6, 9, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 0, 7, 1, 0), // 60
	Spells::SpellEntry(Spells::SC_ITEM, 6, 6, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_POISON, 52, Spells::IN_COMBAT, 0, 6, 1, 0), // 61
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 0, 0, 0, 0), // 62
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_TARGET_4, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 0, 0, 0, 0), // 63
	Spells::SpellEntry(Spells::SC_ITEM, 6, 7, 0, 0, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 0, 7, 1, 3), // 64
	Spells::SpellEntry(Spells::SC_ITEM, 6, 12, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 0, 5, 1, 0), // 65
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 7, 3, 1, 0), // Cause Serious Wounds
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_CAMP, 7, 0, 0, 0), // Neutralize Poison
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_POISON, 0, Spells::IN_COMBAT, 7, 6, 1, 0), // Poison
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 3, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 45, Spells::IN_BOTH, 7, 1, 0, 0), // Protection Evil, 10' Radius
	Spells::SpellEntry(Spells::SC_CLERIC, 4, 3, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 3, Spells::IN_COMBAT, 7, 4, 1, 0), // Sticks to Snakes
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 8, 2, 0, 0), // Cure Critical Wounds
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 8, 4, 1, 0), // Cause Critical Wounds
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 0, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 32, Spells::IN_COMBAT, 8, 5, 0, 0), // Dispel Evil
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 6, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 8, 6, 1, 0), // Flame Strike
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_CAMP, 10, 0, 0, 0), // Raise Dead
	Spells::SpellEntry(Spells::SC_CLERIC, 5, 3, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 10, 7, 1, 0), // Slay Living
	Spells::SpellEntry(Spells::SC_DRUID, 1, 3, 0, 12, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 5, Spells::IN_BOTH, 3, 1, 0, 0), // Detect Magic
	Spells::SpellEntry(Spells::SC_DRUID, 1, 8, 0, 10, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 3, 1, 1, 0), // Entangle
	Spells::SpellEntry(Spells::SC_DRUID, 1, 8, 0, 0, 4, Spells::AREA_TARGET_2, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 71, Spells::IN_COMBAT, 3, 1, 1, 0), // Faerie Fire
	Spells::SpellEntry(Spells::SC_DRUID, 1, 255, 0, 10, 1, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 69, Spells::IN_BOTH, 4, 1, 1, 0), // Invisibility to Animals
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 6, 0, 0, 0, Spells::AREA_TARGET_2, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 11, Spells::IN_COMBAT, 4, 6, 1, 0), // Charm Monsters
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 12, 0, 2, 1, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 35, Spells::IN_COMBAT, 4, 7, 1, 0), // Confusion
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 12, 0, 0, Spells::AREA_LOS_TILE, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 0, 1, 0), // Dimension Door
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 6, 0, 0, 1, Spells::AREA_LOS_TILE, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 111, Spells::IN_COMBAT, 4, 6, 1, 0), // Fear
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 0, 2, 1, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 4, 7, 0, 0), // Fire Shield
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 4, 0, 1, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 27, Spells::IN_COMBAT, 4, 4, 1, 0), // Fumble
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 4, 0, 0, Spells::AREA_DIAMETER_5, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 4, 7, 1, 0), // Ice Storm
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 16, 0, 1, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 63, Spells::IN_BOTH, 4, 6, 0, 0), // Minor Globe Of Invulnerability
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 4, 0, 0, 0), // Remove Curse
	Spells::SpellEntry(Spells::SC_DRUID, 2, 1, 0, 0, 0, Spells::AREA_LVL_SCALE, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 13, Spells::IN_BOTH, 3, 0, 0, 0), // Barkskin
	Spells::SpellEntry(Spells::SC_MAGICUSER, 5, 2, 0, 0, 1, Spells::AREA_SPECIAL, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 5, 5, 1, 0), // Cloud Kill
	Spells::SpellEntry(Spells::SC_MAGICUSER, 5, 6, 0, 0, 0, Spells::AREA_LOS_TILE, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 5, 6, 1, 0), // Cone of Cold
	Spells::SpellEntry(Spells::SC_MAGICUSER, 5, 16, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 68, Spells::IN_COMBAT, 5, 5, 1, 0), // Feeblemind
	Spells::SpellEntry(Spells::SC_MAGICUSER, 5, 0, 2, 0, 1, Spells::AREA_TARGET_4, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 52, Spells::IN_COMBAT, 5, 7, 1, 0), // Hold Monsters
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 1, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 73, Spells::IN_BOTH, 10, 1, 0, 0), // 95
	Spells::SpellEntry(Spells::SC_DRUID, 2, 8, 0, 60, 60, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 11, Spells::IN_COMBAT, 4, 5, 1, 0), // Charm Person Or Mammal
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 25, Spells::IN_BOTH, 0, 1, 0, 0), // 97
	Spells::SpellEntry(Spells::SC_DRUID, 2, 255, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 4, 2, 0, 0), // Cure Light Wounds
	Spells::SpellEntry(Spells::SC_ITEM, 6, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 0, 1, 0, 0), // 99
	Spells::SpellEntry(Spells::SC_MAGICUSER, 4, 0, 0, 0, 10, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 36, Spells::IN_COMBAT, 4, 4, 1, 0), // Bestow Curse
	Spells::SpellEntry(Spells::SC_ITEM, 0, 0, 0, 0, 2, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 3, 1, 0, 0), // 101
	Spells::SpellEntry(Spells::SC_ITEM, 0, 12, 0, 0, 2, Spells::AREA_DIAMETER_U, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 5, 2, 1, 1), // 102
	Spells::SpellEntry(Spells::SC_ITEM, 0, 0, 0, 10, 0, Spells::AREA_CASTER, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 0, 1, 0, 0), // 103
	Spells::SpellEntry(Spells::SC_ITEM, 0, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 6, 0, 0, 0), // 104
	Spells::SpellEntry(Spells::SC_ITEM, 0, 6, 0, 6, 0, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 10, 1, 0, 0), // 105
	Spells::SpellEntry(Spells::SC_ITEM, 0, 12, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 4, 1, 0), // 106
	Spells::SpellEntry(Spells::SC_ITEM, 0, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 3, 1, 0), // 107
	Spells::SpellEntry(Spells::SC_DRUID, 9, 0, 0, 0, 0, Spells::AREA_CASTER, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 0, 0, 0, 0), // 108
	Spells::SpellEntry(Spells::SC_MAGICUSER, 0, 0, 0, 0, 0, Spells::AREA_TARGET_1, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 3, 1, 0), // 109
	Spells::SpellEntry(Spells::SC_MAGICUSER, 6, 0, 4, 0, 0, Spells::AREA_SPECIAL, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 6, 3, 1, 0), // Death Spell
	Spells::SpellEntry(Spells::SC_MAGICUSER, 6, 0, 2, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 6, 8, 1, 0), // Disintegrate
	Spells::SpellEntry(Spells::SC_MAGICUSER, 6, 0, 0, 0, 1, Spells::AREA_TARGET_1, Spells::ST_CASTER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 57, Spells::IN_BOTH, 1, 3, 0, 0), // Globe of Invulnerability
	Spells::SpellEntry(Spells::SC_MAGICUSER, 6, 0, 4, 0, 0, Spells::AREA_TARGET_1, Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 0, Spells::IN_BOTH, 6, 2, 0, 0), // Stone to Flesh
	Spells::SpellEntry(Spells::SC_MAGICUSER, 6, 0, 4, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NEGATES, Spells::SVS_SPELL, 65, Spells::IN_COMBAT, 6, 7, 1, 0), // Flesh to Stone
	Spells::SpellEntry(Spells::SC_MAGICUSER, 7, 10, 4, 0, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT, Spells::DMG_HALF, Spells::SVS_SPELL, 0, Spells::IN_COMBAT, 1, 9, 1, 0), // Delayed Blast Fireball
	Spells::SpellEntry(Spells::SC_MAGICUSER, 7, 0, 4, 0, 0, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 25, Spells::IN_BOTH, 7, 3, 0, 0), // Mass Invisibility
	Spells::SpellEntry(Spells::SC_MAGICUSER, 7, 0, 2, 0, 0, Spells::AREA_TARGET_1, Spells::ST_COMBAT, Spells::DMG_NO_SAVE, Spells::SVS_SPELL, 106, Spells::IN_COMBAT, 1, 3, 1, 0) // Power Word Stun
};

// Added on reaching each age category.
const Common::Array<AgeingEffects> kStatAgeingEffects = {
	{  0, 1, -1, -2, -1 }, // Strength
	{  0, 0,  0,  0,  0 }, // Exceptional strength
	{  0, 0,  1,  0,  1 }, // Intelligence
	{ -1, 1,  1,  1,  1 }, // Wisdom
	{  0, 0,  0, -2, -1 }, // Dexterity
	{  0, 0, -1, -1, -1 }, // Constitution
	{  0, 0,  0,  0,  0 }  // Charisma
};

uint8 raceIndex(uint8 race) {
	// Dwarf (1) .. Human (7) -> 0..6; anything else as a dwarf.
	return (race >= 1 && race <= 7) ? race - 1 : 0;
}

} // namespace

uint8 SecretRulesProvider::constitutionBonusLevelCap(uint8 baseClassIndex) const {
	return baseClassIndex < kClassCount ? kConBonusLevelCaps[baseClassIndex] : 0;
}

bool SecretRulesProvider::isClassAllowed(uint8 race, uint8 classId) const {
	if (race >= ARRAYSIZE(kRaceClasses))
		return false;
	const RaceClassDef &rc = kRaceClasses[race];
	for (uint8 i = 0; i < rc.class_count; ++i) {
		if (rc.class_ids[i] == classId)
			return true;
	}
	return false;
}

bool SecretRulesProvider::isAlignmentAllowed(uint8 classId, uint8 alignmentId) const {
	if (classId >= ARRAYSIZE(kClassAlignment))
		return false;
	const ClassAlignmentDef &ca = kClassAlignment[classId];
	for (uint8 i = 0; i < ca.align_count; ++i) {
		if (ca.align_ids[i] == alignmentId)
			return true;
	}
	return false;
}

int SecretRulesProvider::thac0AtLevel(uint8 classId, uint8 level) const {
	if (classId >= BASE_CLASS_NUM)
		return 20;
	return kThac0ByClass[classId].thac0[MIN(level, kMaxLevel)];
}

const AgeDefEntry &SecretRulesProvider::getAgeDef(uint8 race, uint8 baseClassIndex) const {
	const Common::Array<AgeDefEntry> &row = kAgeDefs[raceIndex(race)];
	return row[baseClassIndex < row.size() ? baseClassIndex : 0];
}

const ClassAlignmentDef *SecretRulesProvider::getAlignmentTable() const {
	return kClassAlignment;
}

const RaceClassDef *SecretRulesProvider::getRaceClassTable() const {
	return kRaceClasses;
}

const thac0Bases *SecretRulesProvider::getThac0Table() const {
	return kThac0ByClass;
}

const Common::Array< Common::Array<AgeDefEntry> > &SecretRulesProvider::getAgeDefs() const {
	return kAgeDefs;
}

const Common::Array<Spells::SpellEntry> &SecretRulesProvider::getSpellEntries() const {
	return kSpellEntries;
}

const DiceRoll &SecretRulesProvider::getInitGoldRoll(uint8 baseClassIndex) const {
	return kInitGoldRolls[baseClassIndex < kClassCount ? baseClassIndex : 0];
}

const DiceRoll &SecretRulesProvider::getHPRoll(uint8 baseClassIndex) const {
	return kHPRolls[baseClassIndex < kClassCount ? baseClassIndex : 0];
}

int8 SecretRulesProvider::conHPModifier(uint8 constitution) const {
	const int idx = CLIP<int>((int)constitution - 3, 0, ARRAYSIZE(kConHPModifier) - 1);
	return kConHPModifier[idx];
}

const AgeCategories &SecretRulesProvider::getAgeCategoriesForRace(uint8 race) const {
	return kAgeCategories[raceIndex(race)];
}

const Common::Array<AgeingEffects> &SecretRulesProvider::getStatAgeingEffects() const {
	return kStatAgeingEffects;
}

const RaceStatMinMax &SecretRulesProvider::getRaceStatMinMaxForRace(uint8 race) const {
	return kRaceStatMinMax[raceIndex(race)];
}

const ClassMinStats &SecretRulesProvider::getClassMinStats(uint8 classId) const {
	return kClassMinStats[classId < ARRAYSIZE(kClassMinStats) ? classId : 0];
}

uint8 SecretRulesProvider::classEnumCount() const {
	return 18;
}

uint8 SecretRulesProvider::alignmentEnumCount() const {
	return 9;
}

const ThiefSkills &SecretRulesProvider::getThiefSkillsForLevel(uint8 level) const {
	return kThiefSkills[CLIP<uint8>(level, 1, kMaxLevel) - 1];
}

ThiefSkills SecretRulesProvider::computeThiefSkills(uint8 race, uint8 dexterity,
		uint8 thiefLevel) const {
	ThiefSkills out;
	if (thiefLevel == 0)
		return out;
	const ThiefSkills &base = getThiefSkillsForLevel(thiefLevel);
	const ThiefRaceAdjustments &raceAdj = kThiefRaceAdjustments[raceIndex(race)];
	const ThiefDexterityAdjustments &dexAdj = kThiefDexterityAdjustments[CLIP<uint8>(dexterity, 9, 19) - 9];
	for (int s = 0; s < THIEF_SKILL_COUNT; ++s) {
		const ThiefSkill skill = (ThiefSkill)s;
		const int baseValue = base.get(skill);
		const int raceMod = raceAdj.get(skill);
		const int dexMod = skill <= SK_HIDE_IN_SHADOWS ? dexAdj.get(skill) : 0;
		if (raceMod < 0 && -raceMod > baseValue)
			out.set(skill, 0);
		else
			out.set(skill, (uint8)CLIP(baseValue + raceMod + dexMod, 0, 255));
	}
	return out;
}

uint8 SecretRulesProvider::classItemLimitBit(uint8 baseClassIndex) const {
	return baseClassIndex < kClassCount ? kClassItemLimitBits[baseClassIndex] : 0;
}

const SavingThrows &SecretRulesProvider::savingThrowsAt(uint8 baseClassIndex,
		uint8 level) const {
	if (baseClassIndex >= kClassCount)
		baseClassIndex = 0;
	return kSavingThrows[baseClassIndex][CLIP<uint8>(level, 1, kMaxLevel) - 1];
}

const SpellSlots &SecretRulesProvider::getSpellSlotsForClassAtRow(uint8 baseClassIndex,
		uint8 row) const {
	static const SpellSlots kNone = { { 0 } };
	if (baseClassIndex >= kClassCount || row >= kMaxLevel - 1)
		return kNone;
	return kClassExperience[baseClassIndex].slots[row];
}

uint8 SecretRulesProvider::maxSpellLevel() const {
	return kMaxSpellLevel;
}

int32 SecretRulesProvider::xpForClassAtLevel(uint8 baseClassIndex, uint8 level) const {
	if (baseClassIndex >= kClassCount || level == 0 || level >= kMaxLevel)
		return -1;
	return kClassExperience[baseClassIndex].thresholds[level - 1];
}

uint8 SecretRulesProvider::forcedBaseIndexForMulticlass(uint8 classId) const {
	// A cleric/ranger takes the cleric's age, the oldest it can roll.
	if (classId == C_CLERIC_RANGER)
		return (uint8)C_CLERIC;
	return RulesProvider::forcedBaseIndexForMulticlass(classId);
}

bool SecretRulesProvider::isTrainingLimited(uint8 race, uint8 baseClassIndex,
		uint8 level, uint8 strength, uint8 intelligence) const {
	// TrainingMenu's racial level limits, by Strength or Intelligence.
	const bool cleric = baseClassIndex == C_CLERIC;
	const bool fighter = baseClassIndex == C_FIGHTER;
	switch (race) {
	case R_DWARF:
		if (cleric)
			return level >= 8;
		return fighter && (level == 9 || (level == 8 && strength == 17)
			|| (level == 7 && strength < 17));
	case R_ELF:
		if (cleric)
			return level >= 7;
		if (fighter)
			return level == 7 || (level == 6 && strength == 17)
				|| (level == 5 && strength < 17);
		if (baseClassIndex == C_MAGICUSER)
			return level == 11 || (level == 9 && intelligence < 17)
				|| (level == 10 && intelligence == 17);
		return false;
	case R_GNOME:
		if (cleric)
			return level >= 7;
		return fighter && (level == 6 || (level == 5 && strength < 18));
	case R_HALF_ELF:
		if (cleric)
			return level == 5;
		if (fighter || baseClassIndex == C_RANGER)
			return level == 8 || (level == 7 && strength == 17)
				|| (level == 6 && strength < 17);
		if (baseClassIndex == C_MAGICUSER)
			return level == 8 || (level == 7 && intelligence == 17)
				|| (level == 6 && intelligence < 17);
		return false;
	case R_HALFLING:
		return fighter && (level == 6 || (level == 5 && strength == 17)
			|| (level == 4 && strength < 17));
	default:
		return false;
	}
}

uint16 SecretRulesProvider::rollInitialGold(const LevelData &levels) const {
	if (!g_engine || levels[C_THIEF] == 0)
		return 0;
	return (uint16)g_engine->rollDice(kThiefGoldRoll.diceNum, kThiefGoldRoll.diceSides);
}

uint8 SecretRulesProvider::getBlurEffectId() const {
	return (uint8)Data::Effects::E_INVISIBLE;
}

uint8 SecretRulesProvider::getEndlessRegenEffectId() const {
	// The id for this is not mapped yet.
	return EFFECT_ID_NONE;
}

SecretRulesProvider &SecretRulesProvider::instance() {
	static SecretRulesProvider inst;
	return inst;
}

} // namespace Secret
} // namespace Goldbox
