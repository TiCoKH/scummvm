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
 * Assisted-by: Claude:claude-opus-4.6
 */

#ifndef GOLDBOX_POOLRAD_TRAINING_RULES_H
#define GOLDBOX_POOLRAD_TRAINING_RULES_H

#include "common/array.h"
#include "common/scummsys.h"
#include "goldbox/data/spells/spell.h"

namespace Goldbox {
namespace Data {
class PlayerCharacter;
}
namespace Poolrad {
namespace Data {
class PoolradCharacter;
}

/**
 * Pool of Radiance training hall operation.
 *
 * A hall script stores the classes it trains as a class mask (see
 * kVmGlobalFieldTrainingClasses) and opens the party menu. Training then runs
 * in the original order: consciousness, 1000 gp, early XP clamp, hall class,
 * experience, confirmation, payment, a level in every ready class the hall
 * trains, hit points, and a new magic-user spell when that level went up.
 *
 * The operation is owned by the view for the whole workflow; only the HP dice
 * roll is injected (RngSource) so the rules stay independent of the engine.
 */
class TrainingRules {
public:
	/** Dice source for the hit point roll. */
	class RngSource {
	public:
		virtual ~RngSource() {}
		// Roll `number` dice of `sides` sides and return their sum.
		virtual int rollDice(int number, int sides) = 0;
	};

	enum Phase {
		PHASE_IDLE = 0,       // nothing started / declined
		PHASE_CONFIRM = 1,    // waiting for "Do you wish to train?"
		PHASE_MAGE_SPELL = 2, // trained; a new magic-user spell must be learned
		PHASE_DONE = 3        // training complete
	};

	enum BeginResult {
		RESULT_OK = 0,             // eligible; now in PHASE_CONFIRM
		RESULT_BLOCKED_STATUS,     // not conscious
		RESULT_BLOCKED_FUNDS,      // fewer than 1000 gp
		RESULT_BLOCKED_WRONG_HALL, // the hall trains none of the held classes
		RESULT_BLOCKED_XP          // no class the hall trains is ready
	};

	static const uint32 kTrainingCostGold = 1000;
	static const uint8 kAllClasses = 0xFF;

	TrainingRules();

	/** Hall training mask bit of a base class (0..7). */
	static uint8 classMask(uint8 baseClass) {
		return baseClass < 8 ? static_cast<uint8>(1 << baseClass) : 0;
	}

	/**
	 * Run the eligibility checks against the hall's class mask. On an OK
	 * result (and also on the hall/experience refusals, as the original) the
	 * XP above one point short of the level after the next is dropped; it is
	 * never rolled back. @p freeTraining skips the funds check and payment.
	 */
	BeginResult begin(Goldbox::Poolrad::Data::PoolradCharacter *member,
			uint8 hallClasses, bool freeTraining);

	/** "No" at the confirmation: nothing charged, back to PHASE_IDLE. */
	void decline();

	/**
	 * "Yes" at the confirmation: pay, raise every trained class a level, roll
	 * hit points and recalculate. Enters PHASE_MAGE_SPELL when the magic-user
	 * level went up, else PHASE_DONE.
	 */
	void confirm(RngSource &rng);

	/** Learn the chosen magic-user spell and finish. */
	void learnMageSpell(Goldbox::Data::Spells::Spells spell);

	/** Skip the spell choice (nothing to choose from) and finish. */
	void finish();

	Phase phase() const { return _phase; }
	bool isFinished() const { return _phase == PHASE_DONE; }
	Goldbox::Poolrad::Data::PoolradCharacter *member() const { return _member; }
	// Class mask that advances (valid from PHASE_CONFIRM on).
	uint8 trainedClasses() const { return _trainMask; }
	// HP gained by the last confirm().
	uint8 lastHpGain() const { return _lastHpGain; }

	/**
	 * Classes (as a mask) with the experience for their next level and no
	 * race/Strength limit at their current level, and the
	 * experience the character keeps: one under the level after the next for
	 * a class that already has that much, else the current experience.
	 */
	static uint8 readyClasses(
			const Goldbox::Poolrad::Data::PoolradCharacter *member,
			uint32 &keptXp);

	/** Mask of every class the character holds. */
	static uint8 heldClasses(
			const Goldbox::Poolrad::Data::PoolradCharacter *member);

	/**
	 * HP gained by a level in each class of @p trainMask: the hit dice rolls
	 * plus the Constitution adjustment, divided between the classes held, at
	 * least 1. @p rolledGain gets the dice share added to hitPointsRolled.
	 */
	static uint8 computeHpGain(RngSource &rng,
			const Goldbox::Poolrad::Data::PoolradCharacter *member,
			uint8 trainMask, uint8 &rolledGain);

private:
	void applyLevelUp(RngSource &rng);

	Goldbox::Poolrad::Data::PoolradCharacter *_member; // not owned
	Phase _phase;
	uint8 _trainMask;
	bool _free;
	uint8 _mageLevelBefore;
	uint8 _lastHpGain;
};

/**
 * Roster action routing for DROP / REMOVE (GB13-020). These are distinct from
 * TRAIN and from each other; both touch the ACTIVE PARTY through the shared
 * ownership op. The disk-character distinction is documented OPEN in the .cpp:
 * the confirmable behaviour is the active-party removal (removeLoadedCharacter);
 * the Drop-vs-Remove disk-deletion split could not be confirmed from the code
 * and is NOT guessed.
 */
class RosterActions {
public:
	enum Action {
		ACTION_DROP = 0,   // original DROP workflow
		ACTION_REMOVE = 1  // original REMOVE workflow
	};

	/**
	 * Perform the active-party removal for the selected member via the shared
	 * ownership op on g_engine's host. Selection and counts are updated
	 * atomically by that op (capture-next-before-erase). Returns true if a
	 * member was removed. Needs g_engine; this is the integration entry point.
	 * `action` records intent for the OPEN disk-semantics note; both actions
	 * currently route to the same confirmable active-party removal.
	 */
	static bool removeSelectedFromParty(
			Goldbox::Data::PlayerCharacter *member, Action action);
};

} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_TRAINING_RULES_H
