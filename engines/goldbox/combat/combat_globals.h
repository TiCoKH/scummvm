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

#ifndef GOLDBOX_COMBAT_COMBAT_GLOBALS_H
#define GOLDBOX_COMBAT_COMBAT_GLOBALS_H

#include "common/scummsys.h"
#include "common/array.h"
#include "goldbox/combat/cloud_effect_manager.h"
#include "goldbox/core/direction.h"
#include "goldbox/core/coords.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/spells/spell.h"

namespace Goldbox {
namespace Data {
class PlayerCharacter;
}
}

namespace Goldbox {
namespace Combat {

struct TargetEntry {
    uint8 idx;    // 0-based combatant table index
    uint8 range;
    Direction facing;

    TargetEntry() : idx(0), range(0), facing(DIR_NONE) {}
    TargetEntry(uint8 i, uint8 r, Direction f) : idx(i), range(r), facing(f) {}
};

struct TargetList {
    Common::Array<TargetEntry> entries;
    Common::Array<uint8> targetOrder; // sorted 0-based combatant table indices

    void clear() { entries.clear(); targetOrder.clear(); }
};

/**
 * Global combat state reset at the start of each encounter.
 *
 * Mirrors the scattered globals zeroed in COMBAT_Setup:
 *   COMBAT_MAGIC_ENABLED, BYTE_COMFLAG_SLOW, COMBAT_ATTACKROLL,
 *   C_MEMBERS_ON_GROUND, PTR_CLOUD_EFF_HANDLER, PTR_USED_ITEM,
 *   VMBANK1_PARTY_STATE->D_unknownCombatFlag1
 */
struct CombatGlobals {
    /**
     * Bitmask of the current hit's damage type. Set by the attacker before
     * effect handlers run; handlers check it to decide immunity/resistance.
     * Mirrors EFFECT_BEHAVE_FLAG in the original m68k code.
     */
    enum DamageTypeMask {
        DMG_FIRE          = 0x01,
        DMG_COLD          = 0x02,
        DMG_ELECTRICITY   = 0x04,
        DMG_MAGIC         = 0x08,
        DMG_ACID          = 0x10,
        DMG_DRAGON_BREATH = 0x20,
        DMG_UNKNOWN_40    = 0x40
    };

    bool magicEnabled;       // COMBAT_MAGIC_ENABLED
    bool slowMode;           // BYTE_COMFLAG_SLOW
    uint8 attackRoll;           // COMBAT_ATTACKROLL: d20 result, modified by effect handlers
    uint8 attackRollSlots[3];   // [1..2] per-slot hit counts (mirrors Pascal attackRoll[1..2]), [0] unused
    uint8 attackDisplayCount[3]; //[1..2] per-slot display counter, [0] unused
    uint8 damage;            // BYTE_DAMAGE
    int8 moraleModifier;     // COMBAT_MORALE_MOD
    uint8 behaviorFlags;     // bitmask of DamageTypeMask
    uint8 activeSpellId;     // BYTE_SPELL_INPORCESS
    bool usingItem;          // GDVars.usingItem: the active spell is cast from an item
    // Effect id under the EFFECT_IMMUNITY check; an immunity handler zeroes
    // it to block the effect (GDVars.pendingEffectId).
    uint8 pendingEffectId;
    // Dice count of the last damage roll (GDVars.gDamageDice), used by the
    // per-die fire resistances.
    uint8 damageDice;
    /**
     * Record for a downed/sleeping party member placed as a ground marker.
     * Mirrors original ARRAY_MEMBER_DOWN_ICONS[].
     * Owned here because it is combat/map state consulted by AI
     * (e.g. AI_FindAdjacentWoundedAlly) and tile-restore logic,
     * not merely a presentation list.
     */
    struct DownedMemberRecord {
        Data::PlayerCharacter *character;
        TilePos pos;
        uint8 savedTile;

        DownedMemberRecord()
            : character(nullptr), pos(), savedTile(0) {}
        DownedMemberRecord(Data::PlayerCharacter *ch, TilePos p, uint8 tile)
            : character(ch), pos(p), savedTile(tile) {}
    };

    uint8 membersOnGround;   // C_MEMBERS_ON_GROUND
    Common::Array<DownedMemberRecord> downedMembers; // ARRAY_MEMBER_DOWN_ICONS
    uint8 combatFlag1;       // D_unknownCombatFlag1
    uint8 sideCount[2];      // ARRAY_HOSTILITY[CS_PARTY/CS_ENEMY]
    int8 savingThrow;        // SAVING_THROW per-hit modifier
    Goldbox::Data::Spells::SaveVerseType savingThrowType; // SAVING_THROW_TYPE
    Data::PlayerCharacter *attacker; // PTR_SELECTED_CHAR — current attacking character
    bool targetUnavailable;   // Target cannot be selected
    bool multiTarget;         // SPELL_MULTI_TARGET — set during AoE path traversal
    TilePos targetPos;        // COMBAT_TARGET_X/Y — current spell target tile

    /**
     * Scratch exchange used by ES_COMBAT_RATE_MODIFIER (effect set 18).
     * Mirrors EFFECT_SET18_EXCHANGE_VALUE / EFFECT_SET18_EXCHANGE_MODE.
     * isMovement=false: value holds attack count (HASTE doubles, SLOW halves,
     *                   IMMOBILIZED zeroes).
     * isMovement=true:  value holds move budget (IMMOBILIZED zeroes).
     */
    struct EffectSet18Exchange {
        uint8 value;
        bool  isMovement;
    } effectSet18;

    uint8 attacksLeft;        // COMBAT_ATTACKS_LEFT — attacker's remaining attacks this turn
    /**
     * Per-activation successful-hit count, indexed by attack slot
     * ([1..2]; [0] unused). Distinct from attacksLeft (remaining attacks) and
     * from attackRollSlots[] (which resolveAttackSequence zeroes on EVERY
     * attack resolution): hitsMade accumulates landed hits across the WHOLE
     * activation and is reset only at activation start (applyTurnStartEffects).
     * Rear-claw rake eligibility tests hitsMade[1]==2 (two successful initial
     * hits this activation) rather than attacksLeft==2.
     */
    uint8 hitsMade[3];
    uint8 turnCounter;        // COMBAT_TURN_COUNTER — incremented once at the end of each turn
    uint8 roundLimit;         // turnCounter value that ends a quiet fight, with CombatRules' limit
    uint8 handicapValue;      // C_HANDICAP_VALUE — hostile health ratio * 5 (0-100), used by AI/morale
    uint8 aiDirection;        // BYTE_AI_DIRECTION — last chosen AI movement direction (0-7)
    uint8 aiFailureCount;     // BYTE_AI_FAILURE_COUNT — consecutive AI movement failures
    CloudEffectManager clouds; // PTR_CLOUD_EFF_HANDLER
    // The party's thrown weapons that landed on the field: in the treasure
    // after a won fight.
    static const uint kMaxThrownItems = 6;
    Common::Array<Data::Items::CharacterItem> thrownItems;

    CombatGlobals() { reset(); }

    void reset() {
        magicEnabled = false;
        slowMode = false;
        attackRoll = 0;
        attackRollSlots[0] = 0;
        attackRollSlots[1] = 0;
        attackRollSlots[2] = 0;
        attackDisplayCount[0] = 0;
        attackDisplayCount[1] = 0;
        attackDisplayCount[2] = 0;
        damage = 0;
        moraleModifier = 0;
        behaviorFlags = 0;
        activeSpellId = 0;
        usingItem = false;
        pendingEffectId = 0;
        damageDice = 0;
        membersOnGround = 0;
        downedMembers.clear();
        combatFlag1 = 0;
        sideCount[0] = 0;
        sideCount[1] = 0;
        savingThrow = 0;
        savingThrowType = Goldbox::Data::Spells::SVS_POISON;
        attacker = nullptr;
        targetUnavailable = false;
        multiTarget = false;
        targetPos = TilePos(0, 0);
        effectSet18.value      = 0;
        effectSet18.isMovement = false;
        attacksLeft = 0;
        hitsMade[0] = 0;
        hitsMade[1] = 0;
        hitsMade[2] = 0;
        turnCounter = 0;
        roundLimit = 0;
        handicapValue = 0;
        aiDirection = 0;
        aiFailureCount = 0;
        clouds.reset();
        thrownItems.clear();
    }

    void updateSideCount(const Common::Array<Data::PlayerCharacter *> &roster);

    /**
     * Pure rear-claw rake eligibility.
     *
     * The rake fires only after exactly two SUCCESSFUL initial hits landed
     * this activation (slot-1 hit count), NOT when two attacks merely remain
     * (attacksLeft). Keeping this a pure predicate lets the decision be
     * unit-tested without a live resolver.
     */
    static bool rakeEligible(uint8 slot1HitsMade) {
        return slot1HitsMade == 2;
    }
};

/**
 * Damage modifier applied to base damage before dealing it.
 * Mirrors the original DAMAGE_NULLIFY / DAMAGE_HALF constants.
 */
enum DamageModifier : uint8 {
    DAMAGE_NORMAL  = 0,
    DAMAGE_NULLIFY = 1,
    DAMAGE_HALF    = 2
};

} // namespace Combat
} // namespace Goldbox

#endif // GOLDBOX_COMBAT_COMBAT_GLOBALS_H
