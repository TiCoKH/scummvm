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

#ifndef GOLDBOX_POOLRAD_DATA_POOLRAD_CHARACTER_H
#define GOLDBOX_POOLRAD_DATA_POOLRAD_CHARACTER_H

#include "common/str.h"
#include "common/array.h"
#include "common/list.h"

#include "goldbox/data/adnd_character.h"
#include "goldbox/data/record_io.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/data/spells/spell_book.h"

namespace Goldbox {
namespace Poolrad {
namespace Data {

constexpr int EQUIPMENT_SLOT_COUNT = static_cast<int>(Goldbox::Data::Items::Slot::SLOT_COUNT);
constexpr uint8 CLASS_COUNT = 8;
constexpr uint8 MAX_CLASSES_PER_RACE = 11;

class PoolradCharacter : public Goldbox::Data::ADnDCharacter {
public:
    using ReadyItemResult = Goldbox::Data::ADnDCharacter::ReadyItemResult;

    static constexpr uint8 BASE_ICON_VALUES[7] = {0x0A, 0x01, 0x02, 0x03, 0x04, 0x06, 0x07};

    uint8 highestLevel = 0;
    uint8 creatureSize = 1;

    uint8 hitDice = 0;
    uint8 undeadResistance = 0;

    uint8 monsterType = 0;
    uint8 combatIcon = 0; // character record @0x0AB, per-PC icon index

    // Modern spell book storage (runtime use)
    Goldbox::Data::Spells::SpellBook spellBook;

    // Legacy fields for binary save/load compatibility
    struct {
        uint8 memorizedSpells[21];
        // 56-byte field in save data: first 55 are mapped player spells,
        // last byte is preserved legacy/monster data.
        uint8 knownSpells[56];
    } spells;

    // Legacy byte at character offset 0x02C.
    uint8 spellRegainRate = 0;

    uint32 equippedOffsets[EQUIPMENT_SLOT_COUNT];

    uint8 hitPointsRolled = 0;
    Goldbox::Data::ClassSpellSlots spellSlots{};
    uint32 xpForDefeating = 0;
    uint8 bonusXpPerHp = 0;

    Goldbox::Data::Effects::CharacterEffects effects;

    enum EffectFlag : uint32 {
        EF_NONE = 0,
        EF_HELD = 1 << 0,
        EF_PARALYZED = 1 << 1,
        EF_SLEEPING = 1 << 2,
        EF_HELPLESS = 1 << 3,
        EF_BLINDED = 1 << 4,
        EF_SILENCED = 1 << 5,
        EF_INVISIBLE = 1 << 6,
        EF_ITEM_INVISIBLE = 1 << 7,
        EF_CAMOUFLAGE = 1 << 8,
        EF_CONFUSED = 1 << 9,
        EF_FUMBLING = 1 << 10,
        EF_DISPLACE = 1 << 11,
        EF_IMMUNE_ELEC = 1 << 12,
        EF_RESIST_COLD = 1 << 13,
        EF_RESIST_FIRE = 1 << 14,
        EF_RESIST_FIRE_COLD = 1 << 15,
        EF_FIRE_RESIST = 1 << 16,
        EF_PROT_NORMAL_MISSILES = 1 << 17,
        EF_PROT_DRAG_BREATH = 1 << 18,
        EF_MINOR_GLOBE = 1 << 19,
        EF_RAKSHASA_RESIST = 1 << 20,
        EF_HALF_DAMAGE = 1 << 21,
        EF_HALF_FIRE_DAMAGE = 1 << 22,
        EF_DAMAGE_REDUCTION = 1 << 23,
        EF_FEAR_IMMUNE = 1 << 24,
        EF_REGEN_1 = 1 << 25,
        EF_REGEN_3 = 1 << 26,
        EF_POISONED = 1 << 27,
        EF_SLOW_POISON = 1 << 28,
        EF_ENTANGLED = 1 << 29,
        EF_BLINKING = 1u << 30,
        EF_MIRROR_IMAGE = 1u << 31
    };

    // Effect modifiers/flags storage is in PlayerCharacter::effectState.

    uint8 itemsLimit;
    uint8 itemBytes[56] = {};

    uint32 actions = 0;

    Goldbox::Data::CombatStat acRear;

    // NOTE: healthStatus, enabled, combatSide, ai_control are inherited
    // from PlayerCharacter.
    // Do not redeclare them here.

    PoolradCharacter();

    // === I/O and core methods ===

    void load(Common::SeekableReadStream &stream) override;
    void save(Common::WriteStream &stream) override;

    /** Read or write the character record in a platform's layout. */
    void load(Common::SeekableReadStream &stream,
            const Goldbox::Data::RecordLayout &layout);
    void save(Common::WriteStream &stream,
            const Goldbox::Data::RecordLayout &layout);

    /** Bytes of a character file in a platform's layout. */
    static uint32 recordSize(const Goldbox::Data::RecordLayout &layout) {
        return layout.alignWords ? 288 : 285;
    }

    /**
     * Load a character file, which holds exactly one record. Returns false,
     * reading nothing, when its size is another layout's or it is damaged.
     */
    bool loadFile(Common::SeekableReadStream &stream,
            const Goldbox::Data::RecordLayout &layout);

    void initialize();

    bool meetsClassRequirements() const;
    bool haveMemorizedSpell() const;

    // Original-array hooks (slot holds the spell id; values >= 0x80 are
    // spells still scheduled to memorize and do not count).
    bool isSpellMemorized(uint8 spellId) const override;
    bool removeMemorizedSpell(uint8 spellId) override;
    const uint8 *getMemorizedSpells() const override {
        return spells.memorizedSpells;
    }
    bool hasItems() const;
    bool hasValuables() const;
    void finalizeName();

    // Returns true if the character knows the given spell (by Spells enum id).
    // Primary source is the legacy knownSpells[55] buffer (ids 1..55 map to [0..54]).
    // For ids outside that range, falls back to the SpellBook known flag.
    bool isSpellKnown(Goldbox::Data::Spells::Spells spell) const;

    // Marks the given spell (by Spells enum id) as known.
    // Updates both the legacy knownSpells buffer (for ids 1..55) and the
    // SpellBook entry, preserving existing memorized count when present.
    void setSpellKnown(Goldbox::Data::Spells::Spells spell);

    void rollAbilityScores() override;
    // Aggregate Constitution HP modifier across active base-class slots (0..7).
    // Uses base modifier from rules for the character's Constitution. If the character
    // has any Fighter level, adds +1 at CON>=17 and an additional +1 at CON>=18 to the
    // per-slot modifier before summing. Returns the total across active slots.
    int8 getConHPModifier() const;
    // Roll additional HP for levels beyond 1 for allowed base classes (bitmask in ClassFlag).
    // For each base class 0..7: if levels[base] > 1 and the corresponding bit in flags is set,
    // roll (levels[base] - 1) dice using the class's hit die and add the sum to hitPointsRolled.
    // Also increases hitPoints.max and hitPoints.current by the same amount (clamped to uint8).
    uint8 getRolledHP(Goldbox::Data::ClassFlag flags);
    // Return number of active base classes (levels > 0) across 0..7.
    uint8 countActiveBaseClasses() const;

    // Compute and apply final saving throws from base-class contributions
    // using the best (lowest) value for each category. Handles dual-class quirks
    // via highestLevel when applicable.
    void computeSavingThrows();

    // Compute and apply THAC0 using the best progression among active base classes.
    // Also refreshes itemsLimit bitmask and highestLevel.
    void computeThac0();

    // Recalculate spell slots for cleric and magic-user from the level progression
    // table. Called as part of recalcCombatStats whenever levels may have changed.
    void recalcSpellSlots();
    // Rebuild cleric spell slots from level and Wisdom, without accumulating
    // Wisdom bonuses across repeated stat recalculations.
    void addClericBonusSpells();

    // Roll and apply initial age using rules for class/race and multiclass mapping.
    void rollInitialAge();

    // Apply cumulative ageing effects to ability scores based on current age and race.
    void applyAgeingEffects();

    // Compute spell slots and initial known spells appropriate for current levels
    // for Cleric and Magic-User according to Pool of Radiance rules.
    void computeSpellSlots();

    static uint8 getBaseIconColor(int index);
    static void clearPartyMemorizedSpellState(
        Common::List<Goldbox::Data::PlayerCharacter *> &party);
    /**
     * Set platform-dependent default values for a freshly generated character.
     *
     * This was split out from the general initialization so that future
     * platform specific variants (e.g. Amiga / PC-98) can override the logic
     * without duplicating the whole constructor or load path. The DOS values
     * (current default) are implemented in the base version here.
     */
    virtual void initializeNewCharacter();

    void resolveEquippedItems();
    void clearInvalidMemorizedSpellsLegacy();
    void clearMemorizedSpellStateLegacy();
    // Legacy Pool of Radiance receive-item fit check (CHARACTER_checkItemFit).
    // Returns true when the character can receive/carry the item.
    // Rules: max 16 items total (0..15 valid before add), and
    // encumbrance + itemWeight <= (1500 + capacity modifier).
    // Class restrictions apply to readying, not receiving items.
    bool canReceiveItemLegacy(const Goldbox::Data::Items::CharacterItem &item);
	// Legacy receive-item operation (checkOverloaded equivalent).
	// Combines fit-check + add + recalc in one atomic operation.
	// Returns true on success (item added), false on failure (overloaded).
	bool receiveItem(const Goldbox::Data::Items::CharacterItem &item);
    void addEffect(uint8 type, uint16 durationMin, uint8 power, bool immediate) override;
    // FxEngine.AdjustForNewStrength.
    bool applyStrengthChange(uint8 newStr, uint8 newExtStr, uint8 &outEncoded) override;

	void onEffectsChanged() override;

    // draw methods
    byte getNameColor();

    Goldbox::Data::Effects::CharacterEffects *getEffects() override {
        return &effects;
    }

    const char *getRaceName() const override { return "RaceName"; }
    const char *getClassName() const override { return "ClassName"; }
    const char *getGenderName() const override { return "GenderName"; }
    const char *getAlignmentName() const override { return "AlignmentName"; }
    const char *getStatusName() const override { return "StatusName"; }

    void recalcCombatStats() override;

protected:
    void removeUnconsciousEffect() override;
    uint8 getReadyAllowedClassMask() const override;
    bool ignoreHandsLimitForReady() const override;
    const Goldbox::Data::Items::CharacterItem *getExtraReadyConflictItem(
            const Goldbox::Data::Items::CharacterItem *item) const override;
    void onReadyItemEffect(Goldbox::Data::Items::CharacterItem *item,
                     bool equipping) override;
    void applyWeaponAndAbilityModifiers() override;
    void applyEffectStateModifiers(Goldbox::Data::ADnDCharacter::AcComponents &ac) override;

private:
    void importSpellBookFromLegacyArrays();
    void exportSpellBookToLegacyArrays();
    void setDamage();
};

} // namespace Data
} // namespace Poolrad
} // namespace Goldbox

    #endif // GOLDBOX_POOLRAD_DATA_POOLRAD_CHARACTER_H
