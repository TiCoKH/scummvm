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
 */

#include "common/array.h"
#include "common/debug.h"
#include "goldbox/poolrad/data/poolrad_rules_provider.h"
#include "goldbox/poolrad/data/poolrad_effects.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/engine.h"

using namespace Goldbox::Data;
using namespace Goldbox::Data::Rules;

namespace Goldbox {
namespace Poolrad {

// Local alias so unqualified "Spells::" below resolves to Goldbox::Data::Spells
// rather than the sibling Goldbox::Spells namespace (spell casting runtime).
namespace Spells = Goldbox::Data::Spells;

namespace {

// Alignment table per class: which alignments are allowed for each class.
// Index by ClassADnD (0..N). Alignments are enum ids (0..8) in align_ids.
const Common::Array<ClassAlignmentDef> kClassAlignment = {
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric
	{5, {1, 3, 4, 5, 7, 0, 0, 0, 0}}, // Druid
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Fighter
	{1, {0, 0, 0, 0, 0, 0, 0, 0, 0}}, // Paladin
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Ranger
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Magic-User
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Thief
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Monk
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Fighter
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Fighter/Magic-User
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Ranger
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Magic-User
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Cleric/Thief
	{9, {0, 1, 2, 3, 4, 5, 6, 7, 8}}, // Fighter/Magic-User
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Fighter/Thief
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}, // Fighter/Magic-User/Thief
	{7, {1, 2, 3, 4, 5, 7, 8, 0, 0}}  // Magic-User/Thief
};

// Race -> allowed classes.
const Common::Array<RaceClassDef> kRaceClasses = {
	{0, { }},                                     // race Monster placeholder not used
	{3, {2, 6, 14}},                              // race Dwarf
	{7, {2, 5, 6, 13, 14, 15, 16}},               // race Elf
	{3, {2, 6, 14}},                              // race Gnome
	{11, {0, 2, 5, 6, 8, 9, 11, 13, 14, 15, 16}}, // race Half-Elf
	{3, {2, 6, 14}},                              // race Halfling
	{0, { }},                                     // race Half-Orc none playable race in Poolrad
	{4, {0, 2, 5, 6}}                             // race Human can't be multiclassed in Poolrad
};

// THAC0 by level per class; 1..10 stored, index 0 unused.
const Common::Array<thac0Bases> kThac0ByClass = {
	{ {40, 40, 40, 40, 42, 42, 42, 44, 44, 44, 46} }, // Class 0 - Cleric
	{ {40, 40, 40, 40, 42, 42, 42, 44, 44, 44, 46} }, // class 1 - Druid
	{ {40, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49} }, // class 2 - Fighter
	{ {40, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49} }, // class 3 - Paladin
	{ {40, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49} }, // class 4 - Rangrer
	{ {40, 40, 40, 40, 40, 40, 41, 41, 41, 41, 41} }, // class 5 - Magic-User
	{ {40, 40, 40, 40, 40, 41, 41, 41, 41, 44, 44} }, // class 6 - Thief
	{ {40, 40, 40, 40, 42, 42, 42, 44, 44, 44, 46} }  // class 7 - Monk
};

// Age definitions
const Common::Array< Common::Array<AgeDefEntry> > kAgeDefs = {
	// race 0..N, base classes 0..6
	// Cleric, Druid, Fighter, Paladin, Ranger, Magic-User, Thief
	// Dwarf
	{ {250, 2, 20}, {0, 0, 0}, {40, 5, 4}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {75, 3, 6} },
	// Elf
	{ {650, 10, 10}, {0, 0, 0}, {130, 5, 6}, {0, 0, 0}, {0, 0, 0}, {150, 5, 6}, {100, 5, 6} },
	// Gnome
	{ {300, 3, 12}, {0, 0, 0}, {60, 5, 4}, {0, 0, 0},  {0, 0, 0}, {100, 2, 12}, {80, 5, 4} },
	// Half-Elf
	{ {40, 2, 4}, {0, 0, 0}, {22, 3, 4}, {0, 0, 0}, {0, 0, 0}, {30, 2, 8}, {22, 3, 8} },
	// Halfling
	{ {0, 0, 0}, {0, 0, 0}, {20, 3, 4}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {40, 2, 4} },
	// Half-Orc none playable
	{ {20, 1, 4}, {0, 0, 0}, {13, 1, 4}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {20, 2, 4} },
	// Human
	{ {18, 1, 4}, {18, 1, 4}, {15, 1, 4}, {17, 1, 4}, {20, 1, 4}, {24, 2, 4}, {18, 1, 4} }
};

const Common::Array<ThiefSkills> kThiefSkills = {
	// ThiefSkills in %
	{ 30, 25, 20, 15, 10, 10, 85, 0 }, // Level 1
	{ 35, 29, 25, 21, 15, 10, 86, 0 }, // Level 2
	{ 40, 33, 30, 27, 20, 15, 87, 0 }, // Level 3
	{ 45, 37, 35, 33, 25, 15, 88, 20 }, // Level 4
	{ 50, 42, 40, 40, 31, 20, 90, 25 }, // Level 5
	{ 55, 47, 45, 47, 37, 20, 92, 30 }, // Level 6
	{ 60, 52, 50, 55, 43, 25, 94, 35 }, // Level 7
	{ 65, 57, 55, 62, 49, 25, 96, 40 }, // Level 8
	{ 70, 62, 60, 70, 56, 30, 98, 45 }  // Level 9
};

const Common::Array<ThiefRaceAdjustments> kThiefRaceAdjustments = {
	{  0, 10, 15,  0,  0,  0, -10,  -5 }, // Dwarf
	{  5, -5,  0,  5, 10,  5,   0,   0 }, // Elf
	{  0,  5, 10,  5,  5, 10, -15,   0 }, // Gnome
	{ 10,  0,  0,  0,  5,  0,   0,   0 }, // Half-Elf
	{  5,  5,  5, 10, 15,  5, -15,  -5 }, // Halfling
	{ -5,  5,  5,  0,  0,  5,   5, -10 }, // Half-Orc
	{  0,  0,  0,  0,  0,  0,   0,   0 }  // Human
};

const Common::Array<ThiefDexterityAdjustments> kThiefDexterityAdjustments = {
	{ -15, -10, -10, -20, -10 }, // 9
	{ -19,  -5, -10, -15,  -5 }, // 10
	{  -5,   0,  -5, -10,   0 }, // 11
	{   0,   0,   0,  -5,   0 }, // 12
	{   0,   0,   0,   0,   0 }, // 13
	{   0,   0,   0,   0,   0 }, // 14
	{   0,   0,   0,   0,   0 }, // 15
	{   0,  -5,   0,   0,   0 }, // 16
	{   5,  10,   0,   5,   5 }, // 17
	{  10,  15,   5,  10,  10 }, // 18
	{  15,  20,  10,  12,  12 }  // 19
};

const Common::Array<RaceStatMinMax> kRaceStatMinMax = {
	// RaceStatMinMax
	// strMinM, strMinF, strMaxM, strMaxF, extStrMaxM, extStrMaxF,
	// intMin, intMax, wisMin, wisMax, dexMin, dexMax, conMin, conMax, chaMin, chaMax
	{ 8, 8, 18, 17,  99,  0, 3, 18, 3, 18, 3, 17, 12, 19, 3, 16 }, // Dwarf
	{ 3, 3, 18, 16,  75,  0, 8, 18, 3, 18, 7, 19,  6, 18, 8, 18 }, // Elf
	{ 6, 6, 18, 15,  50,  0, 7, 18, 3, 18, 3, 18,  8, 18, 3, 18 }, // Gnome
	{ 3, 3, 18, 17,  90,  0, 4, 18, 3, 18, 6, 18,  6, 18, 3, 18 }, // Half-Elf
	{ 6, 6, 17, 14,   0,  0, 6, 18, 3, 17, 8, 18, 10, 19, 3, 18 }, // Halfling
	{ 6, 6, 18, 18,  99, 75, 3, 17, 3, 14, 3, 17, 13, 19, 3, 12 }, // Half-Orc none playable
	{ 3, 3, 18, 18, 100, 50, 3, 18, 3, 18, 3, 18,  3, 18, 3, 18 }  // Human
};

const Common::Array<AgeCategories> kAgeCategories = {
	// AgeCategories
	// young, adult, middle, old, venitiar
	{ 50, 150, 250, 350, 450 },   // Dwarf
	{ 175, 550, 875, 1200, 1600 },// Elf
	{ 90, 300, 450, 600, 750 },   // Gnome
	{ 40, 100, 175, 250, 325 },   // Half-Elf
	{ 33, 68, 101, 144, 199 },    // Halfling
	{ 15, 30, 45, 60, 80 },       // Half-Orc (not playable in Poolrad)
	{ 20, 40, 60, 90, 120 }       // Human
};

const Common::Array<AgeingEffects> kStatAgeingEffects = {
	{  0, 1, -1, -2, -1 }, // Strength
	{  0, 0,  0,  0,  0 }, // Extended Strength
	{  0, 0,  1,  0,  1 }, // Intelligence
	{ -1, 1,  1,  1,  1 }, // Wisdom
	{  0, 0,  0, -2, -1 }, // Dexterity
	{  1, 0, -1, -1, -1 }, // Constitution
	{  0, 0,  0,  0,  0 }  // Charisma
};

const Common::Array<ClassMinStats> kClassMinStats = {
	// ClassMinStats
	// strMin, intMin, wisMin, dexMin, conMin, chaMin
	{  6,  6,  9,  0,  0,  0 }, // Cleric
	{  0,  0, 12,  0,  0, 15 }, // Druid
	{  9,  0,  6,  6,  7,  0 }, // Fighter
	{ 13,  9, 12,  0,  9, 17 }, // Paladin
	{  0, 13, 14,  0, 14,  0 }, // Ranger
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
	{  0,  9,  0,  9,  0,  0 }  // Magic-User/Thief
};

const Common::Array<LevelUpInfo> kExperienceByClassAndLevel = {
	{ { 2, { 1501, 3001, 6001, 13001, 27501, -1, -1, -1 } }, {
		{ 2, 0, 0 }, { 2, 1, 0 }, { 3, 2, 0 }, { 3, 3, 1 },
		{ 3, 3, 2 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Cleric
	{ { 2, { -1, -1, -1, -1, -1, -1, -1, -1 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Druid
	{ { 2, { 2001, 4001, 8001, 18001, 35001, 70001, 125001, -1 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Fighter
	{ { 2, { -1, -1, -1, -1, -1, -1, -1, -1 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Paladin
	{ { 2, { -1, -1, -1, -1, -1, -1, -1, -1 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Ranger
	{ { 2, { 2501, 5001, 10001, 22501, 40001, -1, -1, -1 } }, {
		{ 2, 0, 0 }, { 2, 1, 0 }, { 3, 2, 0 }, { 4, 2, 1 },
		{ 4, 2, 2 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Magic-User
	{ { 2, { 1251, 2501, 5001, 10001, 20001, 42501, 70001, 110001 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} }, //Thief
	{ { 2, { -1, -1, -1, -1, -1, -1, -1, -1 } }, {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
		{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }
	} } //Monk
};

const Common::Array<DiceRoll> kInitGoldRolls = {
	{ 3, 6 }, // Cleric
	{ 3, 6 }, // Druid
	{ 5, 4 }, // Fighter
	{ 5, 4 }, // Paladin
	{ 5, 4 }, // Ranger
	{ 2, 4 }, // Magic-User
	{ 2, 6 }, // Thief
	{ 5, 4 }  // Monk
};

const Common::Array<DiceRoll> kHPRolls = {
	{ 1, 8 }, // Cleric
	{ 1, 8 }, // Druid
	{ 1, 10 }, // Fighter
	{ 1, 10 }, // Paladin
	{ 2, 8 }, // Ranger
	{ 1, 4 }, // Magic-User
	{ 1, 6 }, // Thief
	{ 2, 4 }  // Monk
};

#define SP_ATTACK_ROLL 255

// Pool of Radiance spell
const Common::Array<Spells::SpellEntry> kSpellEntries = {
	//spellClass, spellLevel, fixedRange, perLvlRange, fixedDuration, perLvlDuration, areaOfEffect, targetType, damageOnSave, saveVerse, effectId, whenCast, castTime, priority, isOffensive, minAITargets
	Spells::SpellEntry(Spells::SC_CLERIC,    0, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_POISON, 0, Spells::IN_CAMP, 0, 0, 0, 0),    // Dummy spell indexing start at 1
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 6,              0, 6, 0, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST,  Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 1,  Spells::IN_BOTH, 10, 2, 0, 0),    // Bless
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 6,              0, 6, 0, Spells::AREA_DIAMETER_5, Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 2,  Spells::IN_COMBAT, 10, 3, 1, 0),    // Curse
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 5, 1, 0, 0),    // Cure Light Wounds
	Spells::SpellEntry(Spells::SC_CLERIC,    1, SP_ATTACK_ROLL, 0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 5, 2, 1, 0),    // Cause Light Wounds
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 3,              0, 10, 0,Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 5,  Spells::IN_BOTH, 1, 0, 0, 0),    // Detect Magic
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 0,              0, 0, 3, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 8,  Spells::IN_BOTH, 4, 1, 0, 0),    // Protection From Evil
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 0,              0, 0, 3, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 9,  Spells::IN_BOTH, 4, 2, 0, 0),    // Protection from Good
	Spells::SpellEntry(Spells::SC_CLERIC,    1, 0,              0, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 10, Spells::IN_BOTH, 10, 0, 0, 0),    // Resist Cold
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 1, 4, 1, 0),    // Burning Hands
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 12,             0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 11, Spells::IN_COMBAT, 1, 6, 1, 0),    // Charm Person
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 2, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 5,  Spells::IN_BOTH, 1, 0, 0, 0),    // Detect Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              2, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 12, Spells::IN_BOTH, 1, 0, 0, 0),    // Enlarge
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              2, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NEGATES,   Spells::SVS_SPELL, 13, Spells::IN_BOTH, 1, 0, 1, 0),    // Reduce
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 1, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 14, Spells::IN_CAMP, 1, 0, 0, 0),    // Friends
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 6,              4, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 1, 6, 1, 0),    // Magic Missile
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 2, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 8,  Spells::IN_BOTH, 1, 1, 0, 0),    // Protection From Evil
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 2, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 9,  Spells::IN_BOTH, 1, 2, 0, 0),    // Protection From Good
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 2, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 16, Spells::IN_CAMP, 10, 0, 0, 0),    // Read Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 0,              0, 0, 5, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 17, Spells::IN_BOTH, 1, 3, 0, 0),    // Shield
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, SP_ATTACK_ROLL, 0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 1, 4, 1, 0),    // Shocking Grasp
	Spells::SpellEntry(Spells::SC_MAGICUSER, 1, 3,              4, 0, 5, Spells::AREA_SPECIAL,    Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 53, Spells::IN_COMBAT, 1, 7, 1, 1),    // Sleep
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 0,              0, 30, 0, Spells::AREA_CASTER,    Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 19, Spells::IN_CAMP, 5, 0, 0, 0),    // Find Traps
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 6,              0, 4, 1, Spells::AREA_TARGET_3,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 52, Spells::IN_COMBAT, 5, 7, 1, 0),    // Hold Person
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 0,              0, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 20, Spells::IN_BOTH, 5, 2, 0, 0),    // Resist Fire
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 12,             0, 0, 2, Spells::AREA_DIAMETER_U, Spells::ST_COMBAT,       Spells::DMG_UNKNOWN_3, Spells::SVS_SPELL, 21, Spells::IN_COMBAT, 5, 4, 1, 1),    // Silence, 15' Radius
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 0,              0, 0, 60, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 22, Spells::IN_BOTH, 1, 0, 0, 0),    // Slow Poison
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 3,              0, 0, 0, Spells::AREA_LVL_SCALE,  Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 51, Spells::IN_COMBAT, 5, 0, 1, 0),    // Snake Charm
	Spells::SpellEntry(Spells::SC_CLERIC,    2, 3,              0, 0, 1, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 23, Spells::IN_BOTH, 5, 1, 0, 0),    // Spiritual Hammer
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0,              4, 0, 5, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 24, Spells::IN_BOTH, 2, 1, 0, 0),    // Detect Invisibility
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 25, Spells::IN_BOTH, 2, 2, 0, 0),    // Invisibility
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_CAMP, 1, 0, 0, 0),    // Knock
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0,              0, 0, 2, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 28, Spells::IN_BOTH, 2, 3, 0, 0),    // Mirror Image
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 1,              1, 0, 1, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 29, Spells::IN_COMBAT, 2, 2, 1, 0),    // Ray of Enfeeblement
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 3,              0, 0, 1, Spells::AREA_SPECIAL,    Spells::ST_COMBAT,       Spells::DMG_UNKNOWN_3, Spells::SVS_POISON, 30, Spells::IN_COMBAT, 2, 7, 1, 1),    // Stinking Cloud
	Spells::SpellEntry(Spells::SC_MAGICUSER, 2, 0,              0, 0, 60, Spells::AREA_CASTER,    Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 38, Spells::IN_CAMP, 10, 0, 0, 0),    // Strength
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 1,              0, 0, 0, Spells::AREA_LVL_SCALE,  Spells::ST_TARGET_LIST,  Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 32, Spells::IN_BOTH, 10, 2, 0, 0),    // Animate Dead
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 10, 0, 0, 0),    // Cure Blindness
	Spells::SpellEntry(Spells::SC_CLERIC,    3, SP_ATTACK_ROLL, 0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 33, Spells::IN_COMBAT, 10, 3, 1, 0),    // Cause Blindness
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_CAMP, 100, 0, 0, 0),    // Cure Disease
	Spells::SpellEntry(Spells::SC_CLERIC,    3, SP_ATTACK_ROLL, 0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 34, Spells::IN_COMBAT, 100, 4, 1, 0),    // Cause Disease
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 6,              0, 0, 0, Spells::AREA_SPECIAL,    Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 4, 5, 1, 1),    // Dispel Magic
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 0,              0, 0, 1, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 49, Spells::IN_BOTH, 6, 6, 0, 0),    // Prayer
	Spells::SpellEntry(Spells::SC_CLERIC,    3, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 6, 0, 0, 0),    // Remove Curse
	Spells::SpellEntry(Spells::SC_CLERIC,    3, SP_ATTACK_ROLL, 0, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 36, Spells::IN_COMBAT, 6, 4, 1, 0),    // Bestow Curse
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0,              0, 0, 1, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 37, Spells::IN_COMBAT, 1, 2, 0, 0),    // Blink
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 12,             0, 0, 1, Spells::AREA_SPECIAL,    Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 3, 2, 1, 1),    // Dispel Magic
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 10,             1, 0, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT,       Spells::DMG_HALF,      Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 3, 7, 1, 3),    // Fireball
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 6,              0, 3, 1, Spells::AREA_DIAMETER_5, Spells::ST_TARGET_LIST,  Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 39, Spells::IN_BOTH, 3, 3, 0, 0),    // Haste
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 12,             0, 0, 2, Spells::AREA_TARGET_4,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_SPELL, 52, Spells::IN_COMBAT, 3, 6, 1, 0),    // Hold Person
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0,              0, 0, 0, Spells::AREA_SPECIAL,    Spells::ST_TARGET_LIST,  Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 25, Spells::IN_BOTH, 3, 1, 0, 0),    // Invisibility, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 4,              1, 0, 0, Spells::AREA_LOS_TILE,   Spells::ST_COMBAT,       Spells::DMG_HALF,      Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 3, 7, 1, 0),    // Lightning Bolt
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0,              0, 0, 2, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 45, Spells::IN_BOTH, 3, 1, 0, 0),    // Protection From Evil, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0,              0, 0, 2, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 46, Spells::IN_BOTH, 3, 2, 0, 0),    // Protection From Good, 10' Radius
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 0,              0, 0, 10, Spells::AREA_TARGET_1,  Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 41, Spells::IN_BOTH, 3, 3, 0, 0),    // Protection From Normal Missiles
	Spells::SpellEntry(Spells::SC_MAGICUSER, 3, 9,              1, 3, 1, Spells::AREA_DIAMETER_5, Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 42, Spells::IN_COMBAT, 3, 5, 1, 0),    // Slow
	Spells::SpellEntry(Spells::SC_CLERIC,    7, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 6, 0, 0, 0),    // Restoration
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 39, Spells::IN_BOTH, 0, 3, 0, 0),    // Spell 57
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_PARTY_MEMBER, Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 0, 1, 0, 0),    // Spell 58
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 38, Spells::IN_BOTH, 0, 1, 0, 0),    // Spell 59
	Spells::SpellEntry(Spells::SC_ITEM,      6, 4,              4, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_HALF,      Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 0, 7, 1, 0),    // Spell 60
	Spells::SpellEntry(Spells::SC_ITEM,      6, 6,              0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NEGATES,   Spells::SVS_POISON, 52, Spells::IN_COMBAT, 0, 7, 1, 0),    // Spell 61
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 39, Spells::IN_BOTH, 0, 1, 0, 0),    // Spell 62
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_TARGET_4,   Spells::ST_TARGET_LIST,  Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 71, Spells::IN_BOTH, 0, 2, 0, 0),    // Spell 63
	Spells::SpellEntry(Spells::SC_ITEM,      6, 7,              0, 0, 0, Spells::AREA_DIAMETER_7, Spells::ST_COMBAT,       Spells::DMG_HALF,      Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 0, 7, 1, 3),    // Spell 64
	Spells::SpellEntry(Spells::SC_ITEM,      6, 12,             0, 0, 0, Spells::AREA_TARGET_1,   Spells::ST_COMBAT,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_COMBAT, 0, 6, 1, 0),    // Spell 65
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 0,  Spells::IN_BOTH, 0, 0, 0, 0),    // Spell 66
	Spells::SpellEntry(Spells::SC_ITEM,      6, 0,              0, 0, 0, Spells::AREA_CASTER,     Spells::ST_CASTER,       Spells::DMG_NO_SAVE,   Spells::SVS_SPELL, 4,  Spells::IN_CAMP, 0, 0, 0, 0)    // Spell 67
};

// 8 base classes (0..7) x 9 levels (1..9)
const SavingThrows kSavingThrows[BASE_CLASS_NUM][9] = {
	// Class 0 - Cleric
	{
		{ 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 },
		{  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 },
		{  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }
	},
	// Class 1 - Druid
	{
		{ 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 }, { 10, 13, 14, 16, 15 },
		{  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 }, {  9, 12, 13, 15, 14 },
		{  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }, {  7, 10, 11, 13, 12 }
	},
	// Class 2 - Fighter
	{
		{ 14, 15, 16, 17, 17 }, { 14, 15, 16, 17, 17 }, { 13, 14, 15, 16, 16 },
		{ 13, 14, 15, 16, 16 }, { 11, 12, 13, 13, 14 }, { 11, 12, 13, 13, 14 },
		{ 10, 11, 12, 12, 13 }, { 10, 11, 12, 12, 13 }, {  8,  9, 10,  9, 11 }
	},
	// Class 3 - Paladin
	{
		{ 14, 15, 16, 17, 17 }, { 14, 15, 16, 17, 17 }, { 13, 14, 15, 16, 16 },
		{ 13, 14, 15, 16, 16 }, { 11, 12, 13, 13, 14 }, { 11, 12, 13, 13, 14 },
		{ 10, 11, 12, 12, 13 }, { 10, 11, 12, 12, 13 }, {  8,  9, 10,  9, 11 }
	},
	// Class 4 - Ranger
	{
		{ 14, 15, 16, 17, 17 }, { 14, 15, 16, 17, 17 }, { 13, 14, 15, 16, 16 },
		{ 13, 14, 15, 16, 16 }, { 11, 12, 13, 13, 14 }, { 11, 12, 13, 13, 14 },
		{ 10, 11, 12, 12, 13 }, { 10, 11, 12, 12, 13 }, {  8,  9, 10,  9, 11 }
	},
	// Class 5 - Magic-User
	{
		{ 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 },
		{ 14, 13, 11, 15, 12 }, { 14, 13, 11, 15, 12 }, { 13, 11,  9, 13, 10 },
		{ 13, 11,  9, 13, 10 }, { 13, 11,  9, 13, 10 }, { 13, 11,  9, 13, 10 }
	},
	// Class 6 - Thief
	{
		{ 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 },
		{ 13, 12, 14, 16, 15 }, { 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 },
		{ 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 }, { 11, 10, 10, 14, 11 }
	},
	// Class 7 - Monk
	{
		{ 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 }, { 13, 12, 14, 16, 15 },
		{ 13, 12, 14, 16, 15 }, { 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 },
		{ 12, 11, 12, 15, 13 }, { 12, 11, 12, 15, 13 }, { 11, 10, 10, 14, 11 }
	}
};

// 0 Cleric -> 0x02, 1 Druid -> 0x10, 2 Fighter -> 0x08, 3 Paladin -> 0x40,
// 4 Ranger -> 0x80, 5 Magic-User -> 0x01, 6 Thief -> 0x04, 7 Monk -> 0x20.
const uint8 kClassItemLimitBits[BASE_CLASS_NUM] = {
	0x02, 0x10, 0x08, 0x40, 0x80, 0x01, 0x04, 0x20
};

const int8 kConHPModifier[] = {
	-2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2
};

inline uint8 clampToU8(int v) {
	if (v < 0) return 0;
	if (v > 255) return 255;
	return (uint8)v;
}

} // namespace

bool PoolradRulesProvider::isClassAllowed(uint8 race, uint8 classId) const {
	if (race >= kRaceClasses.size())
		return false;
	const RaceClassDef &rc = kRaceClasses[race];
	for (uint8 i = 0; i < rc.class_count && i < ARRAYSIZE(rc.class_ids); ++i) {
		if (rc.class_ids[i] == classId)
			return true;
	}
	return false;
}

bool PoolradRulesProvider::isAlignmentAllowed(uint8 classId, uint8 alignmentId) const {
	if (classId >= kClassAlignment.size())
		return false;
	const ClassAlignmentDef &ca = kClassAlignment[classId];
	for (uint8 i = 0; i < ca.align_count && i < ARRAYSIZE(ca.align_ids); ++i) {
		if (ca.align_ids[i] == alignmentId)
			return true;
	}
	return false;
}

int PoolradRulesProvider::thac0AtLevel(uint8 classId, uint8 level) const {
	if (classId >= kThac0ByClass.size())
		return 20;
	if (level > 10)
		level = 10;
	return kThac0ByClass[classId].thac0[level];
}

const AgeDefEntry &PoolradRulesProvider::getAgeDef(uint8 race, uint8 baseClassIndex) const {
	// kAgeDefs is laid out for playable races only, starting at Dwarf.
	// RaceADnD enumerates R_MONSTER=0, then Dwarf=1..Human=7.
	// Map: Dwarf->0, Elf->1, ..., Human->6; Monster falls back to 0.
	uint8 raceIdx = (race > 0) ? (race - 1) : 0;
	if (raceIdx >= kAgeDefs.size())
		raceIdx = 0;
	// Clamp baseClassIndex to available entries for the given race
	if (baseClassIndex >= kAgeDefs[raceIdx].size())
		baseClassIndex = 0;
	return kAgeDefs[raceIdx][baseClassIndex];
}

const ClassAlignmentDef *PoolradRulesProvider::getAlignmentTable() const { return kClassAlignment.data(); }
const RaceClassDef *PoolradRulesProvider::getRaceClassTable() const { return kRaceClasses.data(); }
const thac0Bases *PoolradRulesProvider::getThac0Table() const { return kThac0ByClass.data(); }
const Common::Array< Common::Array<AgeDefEntry> > &PoolradRulesProvider::getAgeDefs() const { return kAgeDefs; }

const Common::Array<Spells::SpellEntry> &PoolradRulesProvider::getSpellEntries() const {
	return kSpellEntries;
}

const DiceRoll &PoolradRulesProvider::getInitGoldRoll(uint8 baseClassIndex) const {
	static const DiceRoll kZero = { 0, 0 };
	if (baseClassIndex < kInitGoldRolls.size())
		return kInitGoldRolls[baseClassIndex];
	return kZero;
}

const DiceRoll &PoolradRulesProvider::getHPRoll(uint8 baseClassIndex) const {
	static const DiceRoll kZero = { 0, 0 };
	if (baseClassIndex < kHPRolls.size())
		return kHPRolls[baseClassIndex];
	return kZero;
}

int8 PoolradRulesProvider::conHPModifier(uint8 constitution) const {
	int idx = (int)constitution - 3;
	if (idx < 0) idx = 0;
	const int maxIdx = ARRAYSIZE(kConHPModifier) - 1;
	if (idx > maxIdx) idx = maxIdx;
	return kConHPModifier[idx];
}

const AgeCategories &PoolradRulesProvider::getAgeCategoriesForRace(uint8 race) const {
	// Map R_DWARF..R_HUMAN (1..7) -> 0..6; out-of-range maps to 0 (Dwarf) as a safe default.
	uint8 raceIdx = (race > 0) ? (race - 1) : 0;
	if (raceIdx >= kAgeCategories.size())
		raceIdx = 0;
	return kAgeCategories[raceIdx];
}

const Common::Array<AgeingEffects> &PoolradRulesProvider::getStatAgeingEffects() const {
	return kStatAgeingEffects;
}

const RaceStatMinMax &PoolradRulesProvider::getRaceStatMinMaxForRace(uint8 race) const {
	// Map R_DWARF..R_HUMAN (1..7) -> 0..6; out-of-range maps to 0 (Dwarf) as a safe default.
	uint8 raceIdx = (race > 0) ? (race - 1) : 0;
	if (raceIdx >= kRaceStatMinMax.size())
		raceIdx = 0;
	return kRaceStatMinMax[raceIdx];
}

const ClassMinStats &PoolradRulesProvider::getClassMinStats(uint8 classId) const {
	// Clamp to table size; if out of range, use first row (Cleric) as safe default
	uint8 idx = classId;
	if (idx >= kClassMinStats.size())
		idx = 0;
	return kClassMinStats[idx];
}

uint8 PoolradRulesProvider::classEnumCount() const {
	// For now, return the larger of the local tables or a conservative default the UI uses (18)
	uint8 sz = (uint8)kClassAlignment.size();
	if (sz < 18) return 18;
	return sz;
}

uint8 PoolradRulesProvider::alignmentEnumCount() const {
	// Alignments are typically 9 (LG..CE). Keep as 9 unless tables suggest more.
	return 9;
}

const ThiefSkills &PoolradRulesProvider::getThiefSkillsForLevel(uint8 level) const {
	// Clamp to last defined progression row.
	if (level >= (uint8)kThiefSkills.size())
		level = (uint8)(kThiefSkills.size() - 1);
	return kThiefSkills[level];
}

ThiefSkills PoolradRulesProvider::computeThiefSkills(uint8 race, uint8 dexterity, uint8 thiefLevel) const {
	ThiefSkills out;
	// Level 0 -> all zero
	if (thiefLevel == 0)
		return out;

	// Base from level (1-based), clamp to last row
	const ThiefSkills &base = getThiefSkillsForLevel(thiefLevel);

	// Race index in adjustments: Dwarf..Human -> 0..6, default Human
	const ThiefRaceAdjustments *rAdjPtr = &kThiefRaceAdjustments[6];
	if (race >= R_DWARF && race <= R_HUMAN) {
		rAdjPtr = &kThiefRaceAdjustments[race - 1];
	}
	const ThiefRaceAdjustments &rAdj = *rAdjPtr;

	// Dexterity adjustments cover 9..19; clamp accordingly
	uint8 dex = dexterity;
	if (dex < 9) dex = 9;
	if (dex > 19) dex = 19;
	const ThiefDexterityAdjustments &dAdj = kThiefDexterityAdjustments[dex - 9];

	// For skills PICK..HIDE add dex bonus; others do not
	for (int s = 0; s < THIEF_SKILL_COUNT; ++s) {
		ThiefSkill sk = (ThiefSkill)s;

		int baseVal = base.get(sk);
		int raceMod = rAdj.get(sk);
		int dexMod  = (sk <= SK_HIDE_IN_SHADOWS) ? dAdj.get(sk) : 0;

		// If race penalty exceeds base, floor at 0
		if (raceMod < 0 && (-raceMod) > baseVal) {
			out.set(sk, 0);
		} else {
			out.set(sk, clampToU8(baseVal + raceMod + dexMod));
		}
	}

	return out;
}

uint8 PoolradRulesProvider::classItemLimitBit(uint8 baseClassIndex) const {
	if (baseClassIndex >= BASE_CLASS_NUM)
		return 0;
	return kClassItemLimitBits[baseClassIndex];
}

uint8 PoolradRulesProvider::computeItemLimitMask(const Common::Array<uint8> &levels) const {
	uint8 mask = 0;
	const uint sz = MIN<uint>(levels.size(), BASE_CLASS_NUM);
	for (uint i = 0; i < sz; ++i) {
		if (levels[i] > 0)
			mask |= kClassItemLimitBits[i];
	}
	return mask;
}

const SavingThrows &PoolradRulesProvider::savingThrowsAt(uint8 baseClassIndex, uint8 level) const {
	if (baseClassIndex >= BASE_CLASS_NUM)
		baseClassIndex = 0;
	if (level == 0)
		level = 1;
	if (level > 9)
		level = 9;
	return kSavingThrows[baseClassIndex][level - 1];
}

const SpellSlots &PoolradRulesProvider::getSpellSlotsForClassAtRow(uint8 baseClassIndex, uint8 row) const {
	static const SpellSlots kZero = {0, 0, 0};
	if (baseClassIndex >= kExperienceByClassAndLevel.size())
		return kZero;
	const LevelUpInfo &info = kExperienceByClassAndLevel[baseClassIndex];
	if (row >= ARRAYSIZE(info.SlotsByLevel))
		row = ARRAYSIZE(info.SlotsByLevel) - 1;
	return info.SlotsByLevel[row];
}

// Race and Strength training limits (ovr17 +2A75). Pool has none for
// magic-users, so Intelligence plays no part; only the exact limit levels
// stop training.
bool PoolradRulesProvider::isTrainingLimited(uint8 race, uint8 baseClass,
		uint8 level, uint8 str, uint8 intelligence) const {
	(void)intelligence;
	const bool fighter = baseClass == Goldbox::Data::C_FIGHTER;
	switch (race) {
	case Goldbox::Data::R_DWARF:
		return fighter && ((level == 8 && str == 17) || (level == 7 && str < 17));
	case Goldbox::Data::R_ELF:
		return fighter && (level == 7 || (level == 6 && str == 17) ||
			(level == 5 && str < 17));
	case Goldbox::Data::R_GNOME:
		return fighter && (level == 6 || (level == 5 && str < 18));
	case Goldbox::Data::R_HALF_ELF:
		if (baseClass == Goldbox::Data::C_CLERIC)
			return level == 5;
		return fighter && (level == 8 || (level == 7 && str == 17) ||
			(level == 6 && str < 17));
	case Goldbox::Data::R_HALFLING:
		return fighter && (level == 6 || (level == 5 && str == 17) ||
			(level == 4 && str < 17));
	default:
		return false;
	}
}

// Constitution adjustment: the table figure per class held, plus +1 over 16
// and +1 more over 17 for a single-class fighter.
int PoolradRulesProvider::trainingConHpAdjustment(uint8 classType, uint8 con,
		uint8 heldCount) const {
	int adj = conHPModifier(con) * heldCount;
	if (classType == Goldbox::Data::C_FIGHTER)
		adj += (con > 16 ? 1 : 0) + (con > 17 ? 1 : 0);
	return adj;
}

int32 PoolradRulesProvider::xpForClassAtLevel(uint8 baseClassIndex, uint8 level) const {
	if (baseClassIndex >= kExperienceByClassAndLevel.size() || level == 0)
		return -1;
	const NeededExperience &ne = kExperienceByClassAndLevel[baseClassIndex].experience;
	const int idx = (int)level - 1;
	if (idx < 0 || idx >= 8)
		return -1;
	return ne.toLevel[idx];
}

uint8 PoolradRulesProvider::forcedBaseIndexForMulticlass(uint8 classId) const {
	// Map select multiclasses to a single base index for age calculation rules.
	// - Cleric-based combos -> Cleric
	// - Fighter/Magic-User (and with Thief) -> Magic-User
	// - Fighter/Thief -> Fighter
	switch (classId) {
	case C_CLERIC_FIGHTER:
	case C_CLERIC_FIGHTER_MAGICUSER:
	case C_CLERIC_MAGICUSER:
	case C_CLERIC_THIEF:
		return (uint8)C_CLERIC;
	case C_FIGHTER_MAGICUSER:
	case C_FIGHTER_MAGICUSER_THIEF:
	case C_MAGICUSER_THIEF:
		return (uint8)C_MAGICUSER;
	case C_FIGHTER_THIEF:
		return (uint8)C_FIGHTER;
	default:
		break;
	}
	return 0xFF;
}

uint16 PoolradRulesProvider::rollInitialGold(const LevelData &levels) const {
	if (!Goldbox::g_engine)
		return 0;

	int totalGold = 0;
	int classCount = 0;
	for (uint8 base = 0; base < BASE_CLASS_NUM; ++base) {
		if (levels[static_cast<ClassADnD>(base)] == 0)
			continue;
		const DiceRoll &dr = getInitGoldRoll(base);
		totalGold += Goldbox::g_engine->rollDice(dr.diceNum, dr.diceSides) + 1;
		++classCount;
	}

	// Average across classes (truncate), scaled by 10 to match legacy gold units.
	return (classCount > 0) ? static_cast<uint16>((totalGold / classCount) * 10) : 0;
}

void PoolradRulesProvider::applyStatMinMax(uint8 race, uint8 gender, uint8 classType,
		const LevelData &levels, AbilityScores &abilities) const {
	// Not applied to monster race per requirement.
	if (race == R_MONSTER)
		return;

	const RaceStatMinMax &mm = getRaceStatMinMaxForRace(race);
	const bool isFemale = (gender == G_FEMALE);
	const uint8 strMin = isFemale ? mm.strengthMinFemale : mm.strengthMinMale;
	const uint8 strMax = isFemale ? mm.strengthMaxFemale : mm.strengthMaxMale;
	const uint8 extStrMax = isFemale ? mm.extStrengthMaxFemale : mm.extStrengthMaxMale;

	auto clampStatCur = [](Stat &s, uint8 minV, uint8 maxV) {
		if (s.current < minV) s.current = minV;
		if (s.current > maxV) s.current = maxV;
	};

	clampStatCur(abilities.strength, strMin, strMax);
	clampStatCur(abilities.intelligence, mm.intelligenceMin, mm.intelligenceMax);
	clampStatCur(abilities.wisdom, mm.wisdomMin, mm.wisdomMax);
	clampStatCur(abilities.dexterity, mm.dexterityMin, mm.dexterityMax);
	clampStatCur(abilities.constitution, mm.constitutionMin, mm.constitutionMax);
	clampStatCur(abilities.charisma, mm.charismaMin, mm.charismaMax);

	// After race bounds, enforce class minimum stats if below thresholds.
	const ClassMinStats &cms = getClassMinStats(classType);
	if (abilities.strength.current < cms.strength)
		abilities.strength.current = cms.strength;

	// Exceptional Strength rule: applicable if fighter level > 0 (any combination)
	// and Strength is at its 18 cap.
	const bool hasFighterLevel = levels[C_FIGHTER] > 0;
	if (hasFighterLevel && abilities.strength.current >= 18) {
		abilities.strException.current =
				Goldbox::g_engine ? (uint8)Goldbox::g_engine->rollDice(1, 100) : 0;
	} else {
		abilities.strException.current = 0;
	}
	// Clamp Exceptional Strength to gender/race maximum.
	if (abilities.strException.current > extStrMax)
		abilities.strException.current = extStrMax;

	if (abilities.intelligence.current < cms.intelligence)
		abilities.intelligence.current = cms.intelligence;
	if (abilities.wisdom.current < cms.wisdom)
		abilities.wisdom.current = cms.wisdom;
	if (abilities.dexterity.current < cms.dexterity)
		abilities.dexterity.current = cms.dexterity;
	if (abilities.constitution.current < cms.constitution)
		abilities.constitution.current = cms.constitution;
	if (abilities.charisma.current < cms.charisma)
		abilities.charisma.current = cms.charisma;
}

uint8 PoolradRulesProvider::getBlurEffectId() const {
	return (uint8)Goldbox::Data::Effects::E_INVISIBLE;
}

uint8 PoolradRulesProvider::getEndlessRegenEffectId() const {
	return (uint8)Goldbox::Data::Effects::E_POOLRAD_ROT_NO_HEAL;
}

PoolradRulesProvider &PoolradRulesProvider::instance() {
	static PoolradRulesProvider inst;
	return inst;
}

} // namespace Poolrad
} // namespace Goldbox
