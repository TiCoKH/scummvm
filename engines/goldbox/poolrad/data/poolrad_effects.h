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

#ifndef GOLDBOX_POOLRAD_DATA_POOLRAD_EFFECTS_H
#define GOLDBOX_POOLRAD_DATA_POOLRAD_EFFECTS_H

#include "goldbox/data/effects/effect_ids.h"

namespace Goldbox {
namespace Data {
namespace Effects {

// Effect ids that only Pool of Radiance uses this way; CommonEffects has the
// ones it shares with Curse of the Azure Bonds.
enum PoolradEffects : uint8 {
    E_POOLRAD_UNDEAD_SLAYER = 3,
    E_POOLRAD_TRAIN_START = 4,
    E_POOLRAD_FLAME_TONGUE = 6,
    E_POOLRAD_TRAIN_MANUAL = 7,
    E_POOLRAD_FEATHER_FALL = 27,
    E_POOLRAD_ALLIED_PRAYER = 35,
    E_POOLRAD_ROT_NO_HEAL = 50,
    E_POOLRAD_DRAGON_AURA = 54,
    E_POOLRAD_RING_INVIS = 56,
    E_POOLRAD_MUMMY_ROT = 57,
    E_POOLRAD_TROLL_REGEN = 59,
    E_POOLRAD_UNUSED_60 = 60,
    E_POOLRAD_RING_FIRE_RES = 61,
    E_POOLRAD_CON_REGEN = 62,
    E_POOLRAD_UNUSED_63 = 63,
    E_POOLRAD_POISON_HIT0 = 64,
    E_POOLRAD_POISON_HIT4 = 65,
    E_POOLRAD_POISON_HIT2 = 66,
    E_POOLRAD_KREEN_PARA = 67,
    E_POOLRAD_GHOUL_PARA = 68,
    E_POOLRAD_DRIDER_PARA = 69,
    E_POOLRAD_POISON_HIT_M2 = 70,
    E_POOLRAD_CAMOUFLAGE = 72,
    E_POOLRAD_REAR_CLAW_RAKE = 73,
    E_POOLRAD_BITE_HOLD = 74,
    E_POOLRAD_BLOOD_DRAIN = 75,
    E_POOLRAD_BLOOD_ATTACH = 76,
    E_POOLRAD_BITE_ATTACH = 77,
    E_POOLRAD_HEAL_WAKE = 78,
    E_POOLRAD_FIRE_TOUCH = 79,
    E_POOLRAD_ACID_SQUIRT = 80,
    E_POOLRAD_DRAGON_FEAR = 81,
    E_POOLRAD_MUMMY_FEAR = 82,
    E_POOLRAD_PETRIFY_GAZE = 83,
    E_POOLRAD_CHARM_GAZE = 84,
    E_POOLRAD_DRAIN_ONE = 85,
    E_POOLRAD_DRAIN_TWO = 86,
    E_POOLRAD_ROT_TOUCH = 87,
    E_POOLRAD_DRAGON_BREATH = 88,
    E_POOLRAD_DISPLACED = 89,
    E_POOLRAD_CON_PSN_SAVE = 90,
    E_POOLRAD_IMMUNE_MM = 91,
    E_POOLRAD_UNUSED_92 = 92,
    E_POOLRAD_HALF_FIRE = 93,
    E_POOLRAD_HALF_BASH = 94,
    E_POOLRAD_FIGHT_ON = 95,
    E_POOLRAD_NEED_SILVER = 96,
    E_POOLRAD_REGEN3 = 98,
    E_POOLRAD_CAN_FIGHT_ON = 99,
    E_POOLRAD_TROLL_BURN = 100,
    E_POOLRAD_TROLL_HEAL = 101,
    E_POOLRAD_TROLL_RETURN = 102,
    E_POOLRAD_GASEOUS = 103,
    E_POOLRAD_KREEN_DODGE = 104,
    E_POOLRAD_MAGIC_RES50 = 105,
    E_POOLRAD_MAGIC_RES85 = 106,
    E_POOLRAD_NO_SLEEP_CHARM = 108,
    E_POOLRAD_NO_PARALYSIS = 109,
    E_POOLRAD_NO_COLD = 110,
    E_POOLRAD_NO_PARA_POISON = 111,
    E_POOLRAD_NO_FIRE = 112,
    E_POOLRAD_EFREETI_FIRE = 113,
    E_POOLRAD_HALF_ELEC = 114,
    E_POOLRAD_HALF_PIERCE = 115,
    E_POOLRAD_HALF_MAGICAL = 116,
    E_POOLRAD_HOLY_WATER = 117,
    E_POOLRAD_HALF_COLD = 118,
    E_POOLRAD_NEED_MAGIC = 119,
    E_POOLRAD_BOULDER_DODGE = 120,
    E_POOLRAD_ANHKHEG_ACID = 121,
    E_POOLRAD_MUMMY_FIRE = 122,
    E_POOLRAD_SILVER_MAGIC = 123,
    E_POOLRAD_NO_CHARM_POISON = 125,
    E_POOLRAD_GAZE_BLOCK = 126,
    E_POOLRAD_GAZE_REFLECTABLE = 127,
    // Item "special" handlers, run when an item is readied or unreadied.
    E_POOLRAD_READY_FEATHER_FALL = 128,
    E_POOLRAD_READY_FIRE_RES = 129,
    E_POOLRAD_READY_ITEM_130 = 130,
    E_POOLRAD_GAUNTLETS = 131,
    E_POOLRAD_ALIGNED_WEAPON = 132,
    E_POOLRAD_READY_DISPLACEMENT = 133,
    E_POOLRAD_READY_ELVENKIND = 134,
    E_POOLRAD_BOULDER = 135,
    E_POOLRAD_READY_ITEM_136 = 136,
    E_POOLRAD_SPIRIT_HAMMER_GONE = 137,
    E_POOLRAD_READY_ITEM_138 = 138,
    E_POOLRAD_READY_RING_INVIS = 139,

    E_POOLRAD_LAST = E_POOLRAD_READY_RING_INVIS
};

} // namespace Effects
} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_DATA_POOLRAD_EFFECTS_H
