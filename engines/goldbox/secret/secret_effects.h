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

#ifndef GOLDBOX_SECRET_SECRET_EFFECTS_H
#define GOLDBOX_SECRET_SECRET_EFFECTS_H

#include "common/array.h"
#include "common/str.h"
#include "goldbox/combat/combat_globals.h"
#include "goldbox/core/coords.h"
#include "goldbox/data/effects/effect.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/effects/effect_runtime.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/spells/spell.h"

namespace Goldbox {
namespace Combat {
struct CombatContext;
}

namespace Secret {

class SecretCharacter;

/** The effect numbers of Silver Blades that code asks for by name. */
enum SecretEffect : uint8 {
	kFxBless = 1,
	kFxCurse = 2,
	kFxSticksToSnakes = 3,
	kFxDispelEvil = 4,
	kFxCharm = 11,
	kFxEnlarge = 12,
	kFxFriends = 14,
	kFxSlowPoisonHit = 15,
	kFxSilence = 21,
	kFxSlowPoisonEnd = 22,
	kFxSpiritualHammer = 23,
	kFxSeeInvisible = 24,
	kFxInvisible = 25,
	kFxClumsy = 27,
	kFxMirrorImage = 28,
	kFxCoughing = 30,
	kFxNauseous = 31,
	kFxDispelEvilTouch = 32,
	kFxBlind = 33,
	kFxDiseased = 34,
	kFxConfusion = 35,
	kFxBestowCurse = 36,
	kFxStrength = 38,
	kFxHaste = 39,
	kFxStinkingCloud = 40,
	kFxSlow = 42,
	kFxDiseaseStrength = 43,
	kFxDiseaseHitPoints = 44,
	kFxProtEvilRadius = 45,
	kFxProtGoodRadius = 46,
	kFxPrayer = 49,
	kFxHotShield = 50,
	kFxSnakeCharm = 51,
	kFxParalyzed = 52,
	kFxAsleep = 53,
	kFxColdShield = 54,
	kFxPoisoned = 55,
	kFxGazeReflectable = 59,
	kFxRegeneration = 62,
	kFxPoisonAttack = 64,
	kFxFeebleminded = 68,
	kFxGazeMirror = 72,
	kFxBerserk = 77,
	kFxDragonFear = 82,
	kFxFrostBreath = 83,
	kFxCloudkill = 91,
	kFxImmuneFear = 92,
	kFxImmunePoison = 99,
	kFxDelayedBlast = 100,
	kFxFireBreath = 104,
	kFxStunned = 106,
	kFxFear = 111,
	kFxZapAttacker = 112,
	kFxGiantStrength = 113
};

// The npc bytes the magic gives a creature that is no longer its own master.
const uint8 kNpcControlled = 0xB3;
const uint8 kNpcBerserk = 0xB2;

/**
 * What the effects and spells of Silver Blades have in common (FxEngine):
 * adding effects, damage and saving throws, with the host to tell about it.
 */
class EffectWork {
public:
	EffectWork(const Data::Effects::EffectHandlerBase *handler,
			Data::Effects::EffectHostBridge *bridge, Combat::CombatGlobals *combat);
	explicit EffectWork(const Data::Effects::EffectCall &call);

	/** The exchange of the fight, or a scratch one outside combat. */
	Combat::CombatGlobals &globals() { return _combat ? *_combat : _scratch; }
	/** The running fight, or nullptr. */
	static Combat::CombatContext *fight();
	/** curChar: who attacks or casts. */
	Data::PlayerCharacter *attacker() { return globals().attacker; }
	Data::Effects::EffectHostBridge *bridge() const { return _bridge; }

	static Common::String text(const char *key);
	/** "is" and the name of an effect. */
	static Common::String isName(uint8 effectId);
	void say(Data::PlayerCharacter *ch, const Common::String &message);

	static bool hasEffect(const Data::PlayerCharacter &ch, uint8 effectId);
	/** RemoveEffect: one node, or the first with the id. */
	bool removeEffect(Data::PlayerCharacter &ch, uint8 effectId,
			Data::Effects::Effect *node = nullptr);
	/** RemoveDiseaseEffects: whether there was one. */
	bool removeDiseases(Data::PlayerCharacter &ch);
	/** AddEffectIfNoLock. */
	static bool addIfUnlocked(Data::PlayerCharacter &ch, uint8 effectId,
			uint8 power, uint16 minutes);
	/** AddEffectWithMessage: whether the creature has the effect now. */
	bool addEffect(Data::PlayerCharacter &ch, uint8 effectId, uint16 minutes,
			uint8 power, bool onRemove, bool saveNegates, bool saved,
			const Common::String &message);
	/** CallEffectHandler; with no node the effect is a passing one. */
	void callHandler(uint8 effectId, Data::PlayerCharacter &ch,
			Data::Effects::Effect *node = nullptr, bool removed = false);
	void triggerSet(Data::Effects::EffectSet set, Data::PlayerCharacter &ch);

	/** NullifyAttack: 0 for the damage or effect under way, else one effect. */
	void nullify(uint8 effectId);
	bool save(Data::PlayerCharacter &ch, Data::Spells::SaveVerseType type,
			int modifier = 0);
	/** InflictNonWeaponDamage; saveReduction 1 negates, 2 halves. */
	void inflict(Data::PlayerCharacter &ch, int damage, uint8 element,
			uint8 saveReduction, bool saved);
	/** KillCreature. */
	void kill(Data::PlayerCharacter &ch, uint8 status, const Common::String &message);
	/** RestoreHitPoints, telling the result. */
	void heal(Data::PlayerCharacter &ch, uint8 amount);

	/** Everybody in the fight, or the party. */
	static Common::Array<Data::PlayerCharacter *> creatures();
	/** Distance in cells; 255 when unknown. */
	static uint8 distance(Data::PlayerCharacter &from, Data::PlayerCharacter &to);
	/** The enemy a creature picks for a spell or special attack, or nullptr. */
	Data::PlayerCharacter *pickEnemy(Data::PlayerCharacter &ch, uint8 spellId);
	/**
	 * CollectConeTargets: who stands on rays (1 to 3) lines from one cell past
	 * another, length cells long.
	 */
	static Common::Array<Data::PlayerCharacter *> coneTargets(TilePos from,
			TilePos to, uint8 rays, uint8 length,
			const Data::PlayerCharacter *exclude);
	/** Whether the creature has room at a cell of the field. */
	static bool fitsAt(const Data::PlayerCharacter &ch, TilePos pos);
	/** Send a creature running: no target, nobody controls it. */
	static void panic(Data::PlayerCharacter &ch);
	/** Hand a creature to the computer. */
	static void takeControl(Data::PlayerCharacter &ch);
	/** Give a creature back that magic had taken over. */
	static void releaseControl(Data::PlayerCharacter &ch);
	static void countTeams();

private:
	/** CheckSpellResistance. */
	bool resistsMagic(Data::PlayerCharacter &ch);
	void loseSpell(Data::PlayerCharacter &ch, uint8 spellId);

	const Data::Effects::EffectHandlerBase *_handler;
	Data::Effects::EffectHostBridge *_bridge;
	Combat::CombatGlobals *_combat;
	Combat::CombatGlobals _scratch;
};

/** The shared character is always one of Silver Blades' here. */
SecretCharacter &asSecret(Data::PlayerCharacter &ch);

/** dice d sides. */
int rollDice(int dice, int sides);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_EFFECTS_H
