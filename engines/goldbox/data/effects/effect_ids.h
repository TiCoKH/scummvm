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

#ifndef GOLDBOX_DATA_EFFECTS_EFFECT_IDS_H
#define GOLDBOX_DATA_EFFECTS_EFFECT_IDS_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Data {
namespace Effects {

/**
 * Effect ids, as stored in effect files, with the same meaning in Pool of
 * Radiance and Curse of the Azure Bonds. The other ids differ between the
 * games and belong to each game's own list.
 */
enum CommonEffects : uint8 {
	E_BLESS = 1,
	E_CURSE = 2,
	E_DETECT_MAGIC = 5,
	E_PROT_EVIL = 8,
	E_PROT_GOOD = 9,
	E_RESIST_COLD = 10,
	E_CHARM = 11,
	E_ENLARGE = 12,
	E_REDUCE = 13,
	E_FRIENDS = 14,
	E_SLOW_POISON_HIT = 15,
	E_READ_MAGIC = 16,
	E_SHIELD = 17,
	E_GNOME_THAC0 = 18,
	E_FIND_TRAPS = 19,
	E_RESIST_FIRE = 20,
	E_SILENCE = 21,
	E_SLOW_POISON_END = 22,
	E_SPIRIT_HAMMER = 23,
	E_SEE_INVISIBLE = 24,
	E_INVISIBLE = 25,
	E_DWARF_THAC0 = 26,
	E_MIRROR_IMAGE = 28,
	E_ENFEEBLE = 29,
	E_STINK_COUGH = 30,
	E_HELPLESS = 31,
	E_ANIMATE_DEAD = 32,
	E_BLIND = 33,
	E_DISEASED = 34,
	E_BESTOW_CURSE = 36,
	E_BLINKING = 37,
	E_STRENGTH = 38,
	E_HASTED = 39,
	E_CAST_STINK = 40,
	E_PROT_MISSILES = 41,
	E_SLOWED = 42,
	E_DISEASE_STR = 43,
	E_DISEASE_HP = 44,
	E_PROT_EVIL_10FT = 45,
	E_PROT_GOOD_10FT = 46,
	E_DWARF_AC_GIANT = 47,
	E_GNOME_AC_BUG = 48,
	E_PRAYER = 49,
	E_SNAKE_CHARM = 51,
	E_PARALYSIS = 52,
	E_SLEEP = 53,
	E_POISONED = 55,
	E_IMMOBILE = 58,
	E_DUST_DISAPPEAR = 71,
	E_CON_SPELL_SAVE = 97,
	E_ELF_RESIST = 107,
	E_HALF_ELF_RESIST = 124
};

} // namespace Effects
} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_EFFECTS_EFFECT_IDS_H
