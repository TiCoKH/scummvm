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

#ifndef GOLDBOX_DATA_ADND_CHARACTER_H
#define GOLDBOX_DATA_ADND_CHARACTER_H

#include "common/str.h"
#include "common/array.h"
#include "common/stream.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/rules/rules_types.h"  // Centralized shared AD&D type
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/spells/spell_book.h"

#define BASE_CLASS_NUM 8

namespace Goldbox {
namespace Data {

// The base class for player characters.
// This class defines the core (common) data and behavior shared among AD&D–based games.
class ADnDCharacter : public PlayerCharacter {
public:
	enum ReadyItemResult {
		RIR_SUCCESS = 0,
		RIR_WRONG_CLASS = 1,
		RIR_SLOT_IN_USE = 2,
		RIR_HANDS_FULL = 3,
		RIR_CURSED = 4,
		RIR_INVALID = 0xFF
	};

	// Grouped data for clarity
	// The record's spell arrays; the game's constructor sets their sizes.
	SpellData spells;
	Goldbox::Data::Spells::SpellBook spellBook;
	ClassSpellSlots spellSlots{};
	uint8 spellRegainRate = 0;
	SavingThrows savingThrows;      // Saving throw values (protections)

	uint8 highestLevel = 0;
	uint8 hitDice = 0;
	uint32 xpForDefeating = 0;
	uint8 bonusXpPerHp = 0;
	uint8 hitPointsRolled = 0;
	uint8 monsterType = 0;
	uint8 attackLevel = 0;
	uint8 drainedLevels = 0;
	uint8 drainedHPs = 0;
	uint8 levelUndead = 0;
	ThiefSkills thiefSkills;       // Thief skills
	uint8 modified = 0;

	ValuableItems valuableItems;
	LevelData levels;              // Class level information

	int8 numOfItems = 0;
	uint32 itemsAddress = 0;

	uint8 handsEquipped = 0;
	uint8 saveBonus = 0;
	// Rear AC (acBehind), stored 60-based like armorClass.current: no Dex or
	// shield, minus 2. Set by recalcCombatStats.
	uint8 armorClassRear = 50;

	Goldbox::Data::Items::CharacterInventory inventory;
	Goldbox::Data::Effects::CharacterEffects effects;

	// --------------------------------------------------------------------
	// Unified combat rolls model (base + current), common to AD&D engines.
	// Maps legacy per-hand fields into a portable representation.
	// 'attacks' = attacks per round; 'rolls' = number of damage dice;
	// 'dice' = sides per die; 'modifier' = flat damage modifier (signed).
	Goldbox::Data::CombatRoll basePrimaryRoll;
	Goldbox::Data::CombatRoll baseSecondaryRoll;
	Goldbox::Data::CombatRoll curPrimaryRoll;
	Goldbox::Data::CombatRoll curSecondaryRoll;
	// --------------------------------------------------------------------
	// New, engine-friendly equipped items mapping (slot -> inventory index)
	// Kept alongside the legacy 32-bit pointer addresses for savefile
	// compatibility. Use this in runtime logic; convert to/from legacy
	// addresses when loading/saving.
	enum { EQUIPPED_SLOT_COUNT = (int)Goldbox::Data::Items::Slot::SLOT_COUNT };

	struct EquippedItems {
		Common::Array<Goldbox::Data::Items::CharacterItem *> slots; // index by Slot enum; nullptr means empty

		EquippedItems() {
			slots.resize(EQUIPPED_SLOT_COUNT);
			for (int i = 0; i < EQUIPPED_SLOT_COUNT; ++i)
				slots[i] = nullptr;
		}

		void clear() {
			if (slots.size() != (uint)EQUIPPED_SLOT_COUNT)
				slots.resize(EQUIPPED_SLOT_COUNT);
			for (int i = 0; i < EQUIPPED_SLOT_COUNT; ++i)
				slots[i] = nullptr;
		}

		// Iterator support
		Goldbox::Data::Items::CharacterItem **begin() { return slots.begin(); }
		Goldbox::Data::Items::CharacterItem **end() { return slots.end(); }
		const Goldbox::Data::Items::CharacterItem *const *begin() const { return slots.begin(); }
		const Goldbox::Data::Items::CharacterItem *const *end() const { return slots.end(); }
	} equippedItems;

	// Clear equippedItems to nullptrs
	void clearEquippedItems();

	// Populate equippedItems from readied flags and slotID properties in the inventory.
	// Uses modern platform-independent resolution; legacy DOS segment:offset pointers
	// cannot be reliably restored across platforms. Logs debug warnings if items have
	// invalid or missing slot information.
	void resolveEquippedItems();

	// Build legacy offsets for saving from equippedItems (or, if empty,
	// infer from items' readied flags). Writes 0 when no item.
	void buildLegacyOffsetsFromEquipped(uint32 *offsetsOut) const;

	// Accessors for modern equipped items
	Goldbox::Data::Items::CharacterItem *getEquippedItem(Goldbox::Data::Items::Slot slot);
	const Goldbox::Data::Items::CharacterItem *getEquippedItem(Goldbox::Data::Items::Slot slot) const;
	const Goldbox::Data::Items::ItemProperty *getEquippedProp(Goldbox::Data::Items::Slot slot) const;
	// Debug validation helper: logs mismatches between equippedItems pointers and readied flags
	void debugValidateEquipped() const;

	// Convenience helpers
	bool hasShieldEquipped() const;     // Interprets OFF_HAND item with protect>0 as shield
	bool isDualWielding() const;        // Main hand + off hand weapon (off hand not a shield)
	const Goldbox::Data::Items::ItemProperty *mainWeaponProp() const; // Shorthand
	bool hasRangedWeapon() const;       // Main hand weapon has range >= 2
	virtual bool isEquippedRangedWeapon() const; // hasRangedWeapon() && missileType & 0x14 == 0x14

	// Return the projectile used by the equipped ranged weapon. The special
	// missile type 10 is valid without a separate projectile item.
	bool getRangedAttackItem(Goldbox::Data::Items::CharacterItem **attackItem);
	// Return the ranged projectile when available, otherwise the equipped weapon.
	Goldbox::Data::Items::CharacterItem *getWeaponOrAmmo();

	// AC component structure for cumulative AC calculation
	struct AcComponents {
		int8 dexAdj;     // Dex AC adjustment (DexAcBonus)
		uint8 shield;    // Shield AC magic bonus (OFF_HAND protect hi-bit)
		uint8 misc;      // Sum of misc magical AC (non-armor, non-ring, non-shield)
		uint8 ring;      // Best ring/protection bonus (cleared if magic armor worn)
		uint8 armorBase; // Base armor AC (base + armor magic)

		AcComponents() : dexAdj(0), shield(0), misc(0), ring(0), armorBase(0) {}

		int getTotalAC() const {
			int total = armorBase + misc + ring + shield + dexAdj;
			return CLIP<int>(total, 0, 255);
		}

		int getRearAC() const {
			int rearAc = misc + ring + armorBase - 2;
			return CLIP<int>(rearAc, 0, 255);
		}
	};

	// Recalculate all derived combat stats from inventory and base values.
	// Called after any change that affects equipment, encumbrance, or effects.
	virtual void recalcCombatStats();

	// Apply an item's defensive bonuses and protections to character.
	void setItemProtection(const Goldbox::Data::Items::CharacterItem *item,
						  AcComponents *acComponents,
						  bool *magicArmorWorn);

	// Inventory accessors (generic for all AD&D-based characters)
	Goldbox::Data::Items::CharacterInventory &getInventory() { return inventory; }
	const Goldbox::Data::Items::CharacterInventory &getInventory() const { return inventory; }
	void clearInventory() { inventory.clear(); }

	// Inventory wrappers
	Goldbox::Data::Items::CharacterInventory::Rules
		buildInventoryRules(uint16 maxEncumbrance = 0,
						uint8 maxItems =
							Goldbox::Data::Items::CharacterInventory::kDefaultMaxItems) const;
	bool canCarryItem(const Goldbox::Data::Items::CharacterItem &item,
					 uint16 maxEncumbrance = 0,
					 uint8 maxItems =
						 Goldbox::Data::Items::CharacterInventory::kDefaultMaxItems) const;
	bool addItem(const Goldbox::Data::Items::CharacterItem &item,
				 uint16 maxEncumbrance = 0,
				 uint8 maxItems =
					 Goldbox::Data::Items::CharacterInventory::kDefaultMaxItems);
	bool removeItem(Goldbox::Data::Items::CharacterItem *item);
	bool equipItem(Goldbox::Data::Items::CharacterItem *item,
				 Goldbox::Data::Items::Slot slot);
	bool unequipItem(Goldbox::Data::Items::Slot slot);
	ReadyItemResult canReadyItem(const Goldbox::Data::Items::CharacterItem *item,
							 const Goldbox::Data::Items::CharacterItem **conflictingItem = nullptr) const;
	ReadyItemResult toggleReadyItem(Goldbox::Data::Items::CharacterItem *item,
						   const Goldbox::Data::Items::CharacterItem **conflictingItem = nullptr);

	// Returns the bitmask of item classes this character is allowed to ready.
	// Public wrapper around the protected getReadyAllowedClassMask().
	uint8 getAllowedItemClassMask() const { return getReadyAllowedClassMask(); }

	// Character type helpers (legacy npc flag: < 0x80 player, >= 0x80 NPC)
	bool isNpc() const;

	Goldbox::Data::Effects::CharacterEffects *getEffects() override {
		return &effects;
	}

	bool hasItems() const;
	bool hasValuables() const;
	// Add an item if it can be carried; readying is checked separately.
	bool receiveItem(const Goldbox::Data::Items::CharacterItem &item);

	bool haveMemorizedSpell() const;
	bool isSpellMemorized(uint8 spellId) const override;
	bool removeMemorizedSpell(uint8 spellId) override;
	bool isSpellKnown(Goldbox::Data::Spells::Spells spell) const;
	void setSpellKnown(Goldbox::Data::Spells::Spells spell);
	// Drop every spell still to be memorized or scribed.
	virtual void clearMemorizedSpellState() = 0;
	static void clearPartyMemorizedSpellState(
		Common::List<PlayerCharacter *> &party);

	// FxEngine.AdjustForNewStrength.
	bool applyStrengthChange(uint8 newStr, uint8 newExtStr, uint8 &outEncoded) override;

	// Number of base classes with a level.
	uint8 countActiveBaseClasses() const;
	byte getNameColor() const;

	// Virtual destructor to ensure proper cleanup in derived classes.
	virtual ~ADnDCharacter() {}

	// --------------------------------------------------------------------
	// Pure virtual functions to be implemented by game–specific derived classes.
	// These methods handle file–format specifics and game–rule calculations.
	void load(Common::SeekableReadStream &stream) override = 0;
	void save(Common::WriteStream &stream) override = 0;
	/** Read or write the character record in a platform's layout. */
	virtual void load(Common::SeekableReadStream &stream,
		const RecordLayout &layout) = 0;
	virtual void save(Common::WriteStream &stream,
		const RecordLayout &layout) = 0;
	/** A copy, owned by the caller. */
	virtual ADnDCharacter *clone() const = 0;
	void rollAbilityScores() override;

	// Character creation: platform defaults, age, hit dice of the classes in
	// flags, Constitution bonus over all classes, first spells.
	virtual void initializeNewCharacter() = 0;
	virtual void rollInitialAge();
	virtual void applyAgeingEffects();
	virtual uint8 getRolledHP(ClassFlag flags);
	virtual int8 getConHPModifier() const = 0;
	virtual void computeSpellSlots() = 0;

	// The create menus' steps, in order. The defaults are Pool's.
	/** Level 1 in each base class of classType; the others are cleared. */
	void initLevelsForClassType();
	/** Racial effects and icon size, once the race is picked. */
	virtual void applyCreationRace();
	/** First levels, class effects, THAC0 and saves, once the class is picked. */
	virtual void applyCreationClass();
	/** One roll of the stat loop: abilities, hit points, money and spells. */
	virtual void rollCreation();
	/** Before the new character is saved. */
	virtual void finishCreation() {}
	/** Whether the party menu's Modify Character takes the character. */
	virtual bool canBeModified() const { return experiencePoints == 0; }
	/** The icon parts the icon editor starts from. */
	virtual void prepareIcon() { iconData.iconHead = iconData.iconBody = 0; }

	// Derived values from the current levels and abilities.
	virtual void computeSavingThrows() = 0;
	virtual void computeThac0() = 0;
	/**
	 * What follows from a new class level, where recalcCombatStats() does not
	 * cover it already.
	 */
	virtual void recalcClassStats() {}
	virtual void addClericBonusSpells() = 0;

	// Provide base forwarding hook for effects (optional override in concrete game classes)
	virtual void addEffect(uint8 /*type*/, uint16 /*durationMin*/, uint8 /*power*/, bool /*immediate*/) override {}

	// --------------------------------------------------------------------
	// Common utility methods

	// ---- Combat rolls helpers ----
	// Accessors for combat rolls
	const Goldbox::Data::CombatRoll &getBasePrimaryRoll() const { return basePrimaryRoll; }
	const Goldbox::Data::CombatRoll &getBaseSecondaryRoll() const { return baseSecondaryRoll; }
	const Goldbox::Data::CombatRoll &getCurrentPrimaryRoll() const { return curPrimaryRoll; }
	const Goldbox::Data::CombatRoll &getCurrentSecondaryRoll() const { return curSecondaryRoll; }

	void setBasePrimaryRoll(const Goldbox::Data::CombatRoll &roll) { basePrimaryRoll = roll; }
	void setBaseSecondaryRoll(const Goldbox::Data::CombatRoll &roll) { baseSecondaryRoll = roll; }
	void setCurrentPrimaryRoll(const Goldbox::Data::CombatRoll &roll) { curPrimaryRoll = roll; }
	void setCurrentSecondaryRoll(const Goldbox::Data::CombatRoll &roll) { curSecondaryRoll = roll; }

	// 1-indexed accessor matching original current_attack[1..2] / current_rolls[1..2] arrays.
	// attackId 1 = primary, 2 = secondary (0 = no attack, returns primary as fallback).
	Goldbox::Data::CombatRoll &getCurRoll(uint8 attackId) {
		return (attackId == 2) ? curSecondaryRoll : curPrimaryRoll;
	}
	const Goldbox::Data::CombatRoll &getCurRoll(uint8 attackId) const {
		return (attackId == 2) ? curSecondaryRoll : curPrimaryRoll;
	}

	// Reset current rolls back to base values (used at combat start / rest etc.).
	void resetCurrentRollsFromBase();

	// ---- Carrying capacity helpers ----
	// Calculate the carrying capacity modifier based on strength tier.
	// Returns a value that adjusts the base carrying capacity.
	int getCapacityModifier() const;

	// Returns true when the character cannot accept the item.
	// Rejects if item_num > 15 OR encumbrance + itemWeight > 1500 + capacityModifier.
	// Mirrors original CHARACTER_checkItemFit (true = does not fit).
	bool cannotAcceptItem(const Goldbox::Data::Items::CharacterItem &item);

	// Apply encumbrance-based movement reduction.
	// Reduces movement.current based on effective encumbrance (encumbrance - capacity modifier).
	// Uses thresholds: >1024 -> cap at 3, >=769 -> cap at 6, >=513 -> cap at 9.
	void setMovement();

protected:
	virtual uint8 getReadyAllowedClassMask() const;
	virtual bool ignoreHandsLimitForReady() const;
	virtual const Goldbox::Data::Items::CharacterItem *getExtraReadyConflictItem(
			const Goldbox::Data::Items::CharacterItem *item) const;
	virtual void onReadyItemEffect(Goldbox::Data::Items::CharacterItem *item,
						 bool equipping);

	// Called by recalcCombatStats to apply weapon/ability modifiers to current
	// attack rolls. Override in game-specific subclasses if weapon stat rules differ.
	virtual void applyWeaponAndAbilityModifiers();

	// Called by recalcCombatStats after AC is finalised to fold in active
	// spell/effect modifiers. Default is a no-op; override per game.
	virtual void applyEffectStateModifiers(AcComponents &ac);

private:
	static uint8 getClassMaskForClassType(uint8 classType);

	struct EquipScanResult {
		uint32 totalWeight;
		uint32 equippedWeight;
		bool   bagOfHolding;
	};
	EquipScanResult rebuildEquipmentSlots();
	void recalculateEncumbrance(const EquipScanResult &scan);
	void resetCombatModifiers();
	void applyEquippedItemModifiers(AcComponents &ac);
	void armorMovementEffect(const Goldbox::Data::Items::CharacterItem *item);
	void finalizeArmorClass(AcComponents &ac);

};

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_ADND_CHARACTER_H
