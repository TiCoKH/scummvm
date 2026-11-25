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

#ifndef GOLDBOX_DATA_PLAYER_CHARACTER_H
#define GOLDBOX_DATA_PLAYER_CHARACTER_H

#include "common/str.h"
#include "common/stream.h"
#include "common/array.h"
#include "common/util.h"
#include "common/scummsys.h"
#include "goldbox/combat/combat_icon_data.h"
#include "goldbox/combat/combat_state.h"

namespace Goldbox {
namespace Data {
namespace Effects {
class CharacterEffects;
}

enum Gender {
	G_MALE   = 0,
	G_FEMALE = 1
};

enum CombatSide {
	CS_PARTY = 0,
	CS_ENEMY = 1
};

struct Stat {
	uint8 base;    // Original stat
	uint8 current; // Modified stat

	Stat() : base(0), current(0) {}

	void resetToBase() {
		current = base;
	}
};

// Combat-related stats stored as 60 - value (e.g. AC 10 is stored as 50)
struct CombatStat {
	uint8 base;
	uint8 current;

	CombatStat() : base(0), current(0) {}

	void resetToBase() {
		current = base;
	}

	int8 getBase() const {
		return static_cast<int8>(60 - base);
	}
	int8 getCurrent() const {
		return static_cast<int8>(60 - current);
	}
};

struct StatHP {
	uint8 max;
	uint8 current;

	StatHP() : max(0), current(0) {}
};

struct AbilityScores {
	Stat strength;
	Stat intelligence;
	Stat wisdom;
	Stat dexterity;
	Stat constitution;
	Stat charisma;
	Stat strException;
};

struct PortraitData {
	uint8 head;
	uint8 body;

	PortraitData() : head(0), body(0) {}
};

struct EffectModifiers {
	int8 attackRoll;
	int8 damage;
	int8 savingThrow;
	int8 armorClass;
	int8 morale;
	int8 movement;
	int16 encumbrance; // sum of spell/effect encumbrance modifiers (7 slots in original)

	EffectModifiers() : attackRoll(0), damage(0), savingThrow(0), armorClass(0),
				  morale(0), movement(0), encumbrance(0) {
	}
};

struct EffectState {
	uint32 flags;
	EffectModifiers mods;

	EffectState() : flags(0), mods() {
	}

	void clear() {
		flags = 0;
		mods = EffectModifiers();
	}
};

//---------------------------------------------------------------
// Base class for all player characters

class PlayerCharacter {

public:
	// Identity & Metadata
	Common::String name;
	uint8 race;
	Gender gender;
	uint8 classType;
	uint8 alignment;
	uint16 age;
	AbilityScores abilities;

	StatHP hitPoints;

	PortraitData portrait;

	CombatStat thac0;
	CombatStat armorClass;
	CombatIconData iconData;
	uint8 strengthBonusAllowed = 0;

	uint8 iconDimension;

	Stat movement;
	uint16 encumbrance;

	// Experience & Level
	uint32 experiencePoints = 0;

	// State
	uint8 healthStatus = 0;
	bool enabled = false;
	bool ai_control = false;
	CombatSide combatSide = CS_PARTY;
	// Bit 7 = NPC flag; bits 6-0 = morale (0-127).
	int8 npc = 0;

	// Effects runtime state (flags + modifiers).
	EffectState effectState;

	// Combat runtime state (allocated during combat, null otherwise)
	CombatAction *combatState = nullptr;

	//-----------------------------------------------------------
	// Lifecycle

	virtual ~PlayerCharacter();

	virtual const char *getRaceName() const = 0;
	virtual const char *getClassName() const = 0;
	virtual const char *getGenderName() const = 0;
	virtual const char *getAlignmentName() const = 0;
	virtual const char *getStatusName() const = 0;

	//-----------------------------------------------------------
	// Game-specific I/O
	virtual void load(Common::SeekableReadStream &stream) = 0;
	virtual void save(Common::WriteStream &stream) = 0;

	//-----------------------------------------------------------
	// Game-specific behaviors
	virtual void rollAbilityScores() = 0;

	//-----------------------------------------------------------
	// Effect interface (Pool of Radiance refactor): default no-op so callers can
	// uniformly invoke addEffect on base character pointers. Derived games that
	// support status effects should override.
	virtual void addEffect(uint8 /*type*/, uint16 /*durationMin*/, uint8 /*power*/, bool /*immediate*/) {}
	// Optional access to the character's effect list for runtime systems.
	// Returns nullptr by default; games that support effects should override.
	virtual Goldbox::Data::Effects::CharacterEffects *getEffects() { return nullptr; }
	// Notified whenever active effects may have changed and derived stats should
	// be refreshed.
	virtual void onEffectsChanged() {}
	// Remove status effects without firing effect handlers.
	void clearStatusEffects();

	// Returns true if any negative (debilitating) status effect is active.
	bool hasNegativeEffect() const;

	// Returns true if effectId is one of the debilitating status effects
	// tracked by hasNegativeEffect().
	static bool isStatusEffectId(uint8 effectId);

	// Memorized-spell storage hooks. Mirror SPELL_HaveMemorized and
	// CHARACTER_removeMemorizedSpell: games that memorize spells override
	// these; spellId is the original spell id (1-based table index).
	virtual bool isSpellMemorized(uint8 /*spellId*/) const { return false; }
	// Removes ONE memorized instance. Returns true if one was removed.
	virtual bool removeMemorizedSpell(uint8 /*spellId*/) { return false; }

	// Apply a strength change (buff or debuff) to this character.
	// Encodes new_str/new_ext_str into *outEncoded (bit 7 = active marker).
	// Returns true if a buff was applied, false if a debuff.
	virtual bool applyStrengthChange(uint8 newStr, uint8 newExtStr, uint8 &outEncoded) = 0;

	//-----------------------------------------------------------
	// Common logic

	virtual void damage(uint8 amount);
	virtual void heal(uint8 amount);
	virtual bool healHp(uint8 amount, bool normalHealing);
	virtual bool isAlive() const;
	void resetCombatAction();
	int8 getReactionAdjustment() const;
	uint8 getStrengthTier() const;
	int8 getStrengthBonus() const;
	int8 getMeleeDamageBonus() const;
	int8 getDexDefenceBonus() const;
	int8 getDexSpeedBonus() const;

protected:
	virtual bool canReceiveHealing() const;
	virtual void removeUnconsciousEffect() {}

};

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_PLAYER_CHARACTER_H
