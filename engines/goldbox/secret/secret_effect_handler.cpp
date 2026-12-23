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

#include "goldbox/secret/secret_effect_handler.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/combat_context.h"
#include "common/debug.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/core/direction.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/engine.h"
#include "goldbox/runtime/effect_host_bridge.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/secret_effects.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using namespace Goldbox::Data::Effects;
using Goldbox::Combat::CombatGlobals;
using Goldbox::Data::PlayerCharacter;

namespace {

// The effects asked at each point of the fight, in the original's order.
// 1: an attacker picks the carrier.
const uint8 kSet1[] = { 25, 37, 69 };
// 2: the first attack hit.
const uint8 kSet2[] = { 65, 86, 88 };
// 3: the second attack hit.
const uint8 kSet3[] = { 64, 65, 86, 88 };
// 4: the carrier deals weapon damage.
const uint8 kSet4[] = { 29, 66, 75, 105, 32 };
// 5: the carrier takes weapon damage.
const uint8 kSet5[] = { 28, 41, 60, 90, 103, 112 };
// 6: the carrier takes other damage.
const uint8 kSet6[] = { 6, 10, 17, 20, 28, 61, 63, 57, 73, 79, 93, 98 };
// 7: its turn comes.
const uint8 kSet7[] = { 3, 27, 31, 51, 52, 53 };
// 8: the fight starts.
const uint8 kSet8[] = { 56, 82, 89, 108 };
// 9: an effect is about to be added.
const uint8 kSet9[] = { 18, 28, 63, 76, 79, 92, 95, 96, 99 };
// 10: the carrier rolls to hit.
const uint8 kSet10[] = { 1, 2, 7, 26, 33, 36, 49, 75 };
// 11: the carrier is attacked.
const uint8 kSet11[] = { 4, 8, 9, 13, 17, 30, 33, 45, 46, 47, 48, 71, 74 };
// 12: a saving throw.
const uint8 kSet12[] = { 8, 9, 10, 13, 17, 20, 33, 36, 45, 46, 49, 50, 54, 61, 78, 94 };
// 14: the AI attacks.
const uint8 kSet14[] = { 58, 67, 70, 80, 81, 83, 104, 107 };
// 15: the carrier acts.
const uint8 kSet15[] = { 3, 5, 11, 21, 27, 30, 77, 106, 25, 37, 47, 48, 69, 89 };
// 17: the morale check.
const uint8 kSet17[] = { 1, 2, 11 };
// 18: the attack rate.
const uint8 kSet18[] = { 39, 42 };
// 19: the round ends.
const uint8 kSet19[] = { 11, 23, 56, 100 };
// 20: damage without a saving throw.
const uint8 kSet20[] = { 50, 54 };
// 21: the carrier acts without a spell under way.
const uint8 kSet21[] = { 35 };

struct TriggerSet {
	const uint8 *ids;
	uint count;
};

const TriggerSet kTriggerSets[] = {
	{ nullptr, 0 },
	{ kSet1, ARRAYSIZE(kSet1) },
	{ kSet2, ARRAYSIZE(kSet2) },
	{ kSet3, ARRAYSIZE(kSet3) },
	{ kSet4, ARRAYSIZE(kSet4) },
	{ kSet5, ARRAYSIZE(kSet5) },
	{ kSet6, ARRAYSIZE(kSet6) },
	{ kSet7, ARRAYSIZE(kSet7) },
	{ kSet8, ARRAYSIZE(kSet8) },
	{ kSet9, ARRAYSIZE(kSet9) },
	{ kSet10, ARRAYSIZE(kSet10) },
	{ kSet11, ARRAYSIZE(kSet11) },
	{ kSet12, ARRAYSIZE(kSet12) },
	{ nullptr, 0 },
	{ kSet14, ARRAYSIZE(kSet14) },
	{ kSet15, ARRAYSIZE(kSet15) },
	{ nullptr, 0 },
	{ kSet17, ARRAYSIZE(kSet17) },
	{ kSet18, ARRAYSIZE(kSet18) },
	{ kSet19, ARRAYSIZE(kSet19) },
	{ kSet20, ARRAYSIZE(kSet20) },
	{ kSet21, ARRAYSIZE(kSet21) }
};

const uint8 kHpZeroEffects[] = {
	3, 11, 21, 23, 27, 30, 31, 51, 52, 53, 91, 106, 107, 111
};

// Item numbers of the Spiritual Hammer.
const uint8 kItemTypeHammer = 6;
const uint8 kNameSpiritual = 121;
const uint kMaxItems = 16;

// Creature and target flags.
const uint8 kCreatureEvilSpirit = 0x01;
const uint8 kCreatureGiant = 0x04;
const uint8 kCreatureRangerFoe = 0x08;
const uint8 kCreatureGnomeFoe = 0x20;
const uint8 kCreatureAnimalMask = 0x45;
const uint8 kCreatureDwarfFoe = 0x80;
const uint8 kTargetHurtByHolyWater = 0x01;
const uint8 kTargetTypeBonus = 0x04;
const uint8 kTargetCloudImmune = 0x08;

const uint8 kSpellMagicMissile = 15;
// The spells whose aim the special attacks borrow.
const uint8 kAimRay = 61;
const uint8 kAimTouch = 68;

typedef void (*EffectFunction)(EffectWork &, const EffectCall &);

/** Run an effect's function, with or without the call for its removal. */
template<EffectFunction function, bool runsOnRemoval>
void runEffect(const EffectCall &call) {
	if (call.op == EFF_REMOVE && !runsOnRemoval)
		return;
	EffectWork work(call);
	function(work, call);
}

void doNothing(const EffectCall &) {
}

void logUnknown(const EffectCall &call) {
	debug(1, "Silver Blades: effect %u is not handled", call.effect.id);
}

/** combatAddr^.other: whom a creature fights. */
PlayerCharacter *targetOf(const PlayerCharacter &ch) {
	return ch.combatState ? ch.combatState->target : nullptr;
}

const Data::Items::CharacterItem *damagingWeapon(PlayerCharacter *ch) {
	return ch ? asSecret(*ch).getWeaponOrAmmo() : nullptr;
}

bool isEvil(const PlayerCharacter &ch) {
	return ch.alignment == Data::A_LAWFUL_EVIL || ch.alignment == Data::A_NEUTRAL_EVIL
		|| ch.alignment == Data::A_CHAOTIC_EVIL;
}

bool isGood(const PlayerCharacter &ch) {
	return ch.alignment == Data::A_LAWFUL_GOOD || ch.alignment == Data::A_NEUTRAL_GOOD
		|| ch.alignment == Data::A_CHAOTIC_GOOD;
}

Data::CombatSide otherSide(Data::CombatSide side) {
	return side == Data::CS_PARTY ? Data::CS_ENEMY : Data::CS_PARTY;
}

int constitutionSaveBonus(uint8 con) {
	if (con < 4 || con > 20)
		return 0;
	return con <= 6 ? 1 : con <= 10 ? 2 : con <= 13 ? 3 : con <= 17 ? 4 : 5;
}

/** Lower both armor classes, or raise them. */
void adjustArmor(PlayerCharacter &ch, int change) {
	SecretCharacter &secret = asSecret(ch);
	secret.armorClass.current = secret.armorClass.current + change;
	secret.armorClassRear = secret.armorClassRear + change;
}

/** An area attack a creature makes with its breath. */
void breathe(EffectWork &work, PlayerCharacter &ch,
		const Common::Array<PlayerCharacter *> &targets, uint8 damage, uint8 element) {
	for (PlayerCharacter *target : targets)
		work.inflict(*target, damage, element, 2, work.save(*target, Data::Spells::SVS_BREATH));
	ch.resetCombatAction();
}

// 1
void bless(EffectWork &work, const EffectCall &) {
	work.globals().moraleModifier += 5;
	++work.globals().attackRoll;
}

// 2
void curse(EffectWork &work, const EffectCall &) {
	const uint8 morale = (uint8)work.globals().moraleModifier;
	work.globals().moraleModifier = (int8)(morale < 5 ? 0 : morale - 5);
	--work.globals().attackRoll;
}

// 3: the snakes left are fought off one for each attack.
void sticksToSnakes(EffectWork &work, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	const uint8 attacks = ch.getCurRoll(1).attacks + ch.getCurRoll(2).attacks;
	if (call.effect.power > attacks)
		call.effect.power -= attacks;
	else if (call.op != EFF_REMOVE)
		work.removeEffect(ch, kFxSticksToSnakes, &call.effect);
	work.say(&ch, EffectWork::text("effects.fightssnakes"));
	ch.resetCombatAction();
}

// 4
void dispelEvil(EffectWork &work, const EffectCall &) {
	PlayerCharacter *attacker = work.attacker();
	if (attacker && (asSecret(*attacker).creatureTypeFlags & kCreatureEvilSpirit))
		work.globals().attackRoll -= 7;
}

/** The immunity to every kind of damage in the mask. */
template<uint8 mask>
void immuneTo(EffectWork &work, const EffectCall &) {
	if (work.globals().behaviorFlags & mask)
		work.nullify(0);
}

// 7
void typeHitBonus(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (target && (asSecret(*target).targetFlags & kTargetTypeBonus))
		++work.globals().attackRoll;
}

// 8, 45
void protectionFromEvil(EffectWork &work, const EffectCall &) {
	if (work.attacker() && isEvil(*work.attacker())) {
		work.globals().savingThrow += 2;
		work.globals().attackRoll -= 2;
	}
}

// 9, 46
void protectionFromGood(EffectWork &work, const EffectCall &) {
	if (work.attacker() && isGood(*work.attacker())) {
		work.globals().savingThrow += 2;
		work.globals().attackRoll -= 2;
	}
}

// 10, 20
template<uint8 mask>
void resistElement(EffectWork &work, const EffectCall &) {
	if (work.globals().behaviorFlags & mask) {
		work.globals().damage /= 2;
		work.globals().savingThrow += 3;
	}
}

// 11: power bit 7 is the side it was charmed to, bit 6 the side it came from,
// bit 5 tells that this is done.
void charm(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	uint8 &power = call.effect.power;
	if (call.op == EFF_REMOVE) {
		ch.combatSide = (power & 0x40) ? Data::CS_ENEMY : Data::CS_PARTY;
		EffectWork::releaseControl(ch);
		EffectWork::countTeams();
		return;
	}
	if (!(power & 0x20)) {
		power |= 0x20 | (ch.combatSide == Data::CS_ENEMY ? 0x40 : 0);
		ch.combatSide = (power & 0x80) ? Data::CS_ENEMY : Data::CS_PARTY;
		EffectWork::takeControl(ch);
		if (ch.combatState)
			ch.combatState->target = nullptr;
		EffectWork::countTeams();
	}
	work.globals().moraleModifier = 100;
}

// 13
void barkskin(EffectWork &work, const EffectCall &) {
	if (!(work.globals().behaviorFlags & CombatGlobals::DMG_MAGIC))
		++work.globals().savingThrow;
	--work.globals().attackRoll;
}

// 15: poison slowed down still costs a hit point every ten minutes.
void slowPoisonHit(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	if (!EffectWork::addIfUnlocked(ch, kFxSlowPoisonHit, call.effect.power, 10))
		return;
	if (ch.hitPoints.current > 1)
		work.inflict(ch, 1, 0, 0, false);
}

// 17
void shield(EffectWork &work, const EffectCall &call) {
	if (call.character.armorClass.current < 57)
		call.character.armorClass.current = 57;
	++work.globals().savingThrow;
	if (work.globals().activeSpellId == kSpellMagicMissile)
		work.globals().damage = 0;
}

/** Resist sleep and charm with a chance in a hundred. */
template<int chance>
void resistSleepCharm(EffectWork &work, const EffectCall &) {
	if (chance >= 100 || rollDice(1, 100) <= chance) {
		work.nullify(kFxCharm);
		work.nullify(kFxAsleep);
	}
}

// 21
void silence(EffectWork &work, const EffectCall &call) {
	Data::CombatAction *action = call.character.combatState;
	if (!action)
		return;
	if (action->canUse)
		work.say(&call.character, EffectWork::text("effects.silenced"));
	action->canUse = false;
	action->canCast = false;
}

// 22
void slowPoisonEnd(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	if (EffectWork::hasEffect(ch, kFxPoisoned)) {
		work.kill(ch, Data::S_DEAD, EffectWork::text("effects.poisondeath"));
		work.removeEffect(ch, kFxPoisoned);
	}
	const bool locked = g_engine->isInSpellProcess();
	g_engine->setInSpellProcess(true);
	work.removeEffect(ch, kFxSlowPoisonHit);
	g_engine->setInSpellProcess(locked);
}

// 23
void spiritualHammer(EffectWork &work, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	Data::Items::CharacterItem *hammer = nullptr;
	for (Data::Items::CharacterItem &item : ch.inventory.items()) {
		if (item.typeIndex == kItemTypeHammer && item.nameCode3 == kNameSpiritual)
			hammer = &item;
	}
	if (call.op == EFF_REMOVE) {
		if (hammer)
			ch.removeItem(hammer);
	} else if (!hammer && ch.inventory.items().size() < kMaxItems) {
		Data::Items::CharacterItem item = {};
		item.typeIndex = kItemTypeHammer;
		item.nameCode2 = kItemTypeHammer;
		item.nameCode3 = kNameSpiritual;
		item.bonus = 1;
		item.effect2 = kFxSpiritualHammer;
		item.effect3 = 0x80;
		if (ch.addItem(item)) {
			if (!ch.getEquippedItem(Data::Items::Slot::S_MAIN_HAND))
				ch.equipItem(&ch.inventory.items().back(), Data::Items::Slot::S_MAIN_HAND);
			work.say(&ch, EffectWork::text("effects.gainsitem2"));
		}
	}
	ch.recalcCombatStats();
}

// 25
void invisible(EffectWork &work, const EffectCall &) {
	PlayerCharacter *attacker = work.attacker();
	if (attacker && EffectWork::hasEffect(*attacker, kFxSeeInvisible))
		return;
	work.globals().targetUnavailable = true;
	work.globals().attackRoll -= 4;
}

// 26
void dwarfHitBonus(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (target && (asSecret(*target).creatureTypeFlags & kCreatureDwarfFoe))
		++work.globals().attackRoll;
}

// 27, 31, 51, 52, 53, 106
void helpless(EffectWork &, const EffectCall &call) {
	call.character.resetCombatAction();
}

// 28: the high half of power counts the images.
void mirrorImage(EffectWork &work, const EffectCall &call) {
	CombatGlobals &g = work.globals();
	const uint8 images = call.effect.power >> 4;
	if (rollDice(1, images + 1) <= 1)
		return;
	const Common::Array<Data::Spells::SpellEntry> &spells = Data::Rules::getSpellEntries();
	if (g.activeSpellId != 0 && (g.multiTarget || g.activeSpellId >= spells.size()
			|| !spells[g.activeSpellId].isOffensive))
		return;
	work.nullify(0);
	work.say(&call.character, EffectWork::text("effects.lostimage"));
	if (images <= 1)
		work.removeEffect(call.character, kFxMirrorImage, &call.effect);
	else
		call.effect.power -= 0x10;
}

// 29
void enfeeble(EffectWork &work, const EffectCall &) {
	work.globals().damage -= work.globals().damage / 4;
}

// 30
void coughing(EffectWork &work, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	if (ch.combatState) {
		if (ch.combatState->canUse)
			work.say(&ch, EffectWork::text("effects.coughing"));
		ch.combatState->canUse = false;
		ch.combatState->canCast = false;
	}
	ch.recalcCombatStats();
	ch.armorClassRear = ch.armorClassRear > 52 ? ch.armorClassRear - 2 : 50;
	ch.armorClass.current = ch.armorClassRear;
}

// 32
void dispelEvilTouch(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (!target || !(asSecret(*target).creatureTypeFlags & kCreatureEvilSpirit))
		return;
	if (work.save(*target, Data::Spells::SVS_SPELL)) {
		work.say(target, EffectWork::text("effects.resistsdispelevil"));
		return;
	}
	work.kill(*target, Data::S_GONE, EffectWork::text("effects.dispelled"));
	work.removeEffect(call.character, kFxDispelEvil);
	work.removeEffect(call.character, kFxDispelEvilTouch);
}

// 33
void blind(EffectWork &work, const EffectCall &call) {
	work.globals().attackRoll -= 4;
	work.globals().savingThrow -= 4;
	adjustArmor(call.character, -4);
}

// 34
void diseased(EffectWork &work, const EffectCall &call) {
	work.callHandler(kFxDiseaseStrength, call.character, &call.effect,
		call.op == EFF_REMOVE);
	work.callHandler(kFxDiseaseHitPoints, call.character, &call.effect,
		call.op == EFF_REMOVE);
}

// 35
void confusion(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	const int roll = rollDice(1, 100);
	if (roll <= 10) {
		work.removeEffect(ch, kFxConfusion, &call.effect);
		EffectWork::panic(ch);
		ch.addEffect(kFxFear, 10, 0, true);
		work.say(&ch, EffectWork::text("effects.runsaway"));
		return;
	}
	if (roll <= 60) {
		work.say(&ch, EffectWork::text("effects.confused"));
		ch.resetCombatAction();
	} else if (roll <= 80) {
		ch.addEffect(kFxBerserk, 1, (uint8)ch.combatSide, true);
		work.callHandler(kFxBerserk, ch);
	} else {
		work.say(&ch, EffectWork::text("effects.enraged"));
	}
	if (work.save(ch, Data::Spells::SVS_SPELL, -2))
		work.removeEffect(ch, kFxConfusion, &call.effect);
}

// 36
void bestowCurse(EffectWork &work, const EffectCall &) {
	work.globals().attackRoll -= 4;
	work.globals().savingThrow -= 4;
}

// 37: blinked away once its turn is over.
void blinking(EffectWork &work, const EffectCall &call) {
	if (!call.character.combatState || call.character.combatState->initiative != 0)
		return;
	work.globals().targetUnavailable = true;
	--work.globals().attackRoll;
}

// 39
void hasted(EffectWork &work, const EffectCall &call) {
	if (!(call.effect.power & 0x10)) {
		call.effect.power |= 0x10;
		work.say(&call.character, EffectWork::text("effects.ages"));
		++call.character.age;
	}
	work.globals().effectSet18.value *= 2;
}

// 40, 91
template<Combat::CloudKind kind>
void cloudEnds(EffectWork &work, const EffectCall &call) {
	if (Combat::CombatContext *ctx = EffectWork::fight())
		ctx->clouds.expire(&call.character, call.effect.power >> 4, work.bridge(), kind);
}

// 41
void protectionFromMissiles(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *attacker = work.attacker();
	const Data::Items::CharacterItem *weapon = damagingWeapon(attacker);
	if (!weapon || weapon->bonus != 0
			|| !asSecret(*attacker).getEquippedItem(Data::Items::Slot::S_MAIN_HAND)
			|| EffectWork::distance(*attacker, call.character) <= 1)
		return;
	work.say(&call.character, EffectWork::text("effects.avoids2"));
	work.globals().damage = 0;
	work.globals().attackRoll = 0xFF;
	--work.globals().hitsMade[1];
}

// 42
void slowed(EffectWork &work, const EffectCall &) {
	work.globals().effectSet18.value /= 2;
}

// 43: a disease that takes Strength every hour.
void diseaseStrength(EffectWork &work, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	if (!EffectWork::addIfUnlocked(ch, kFxDiseaseStrength, call.effect.power, 60))
		return;
	if (ch.abilities.strength.current > 3) {
		work.say(&ch, EffectWork::text("effects.weakened"));
		--ch.abilities.strength.current;
		ch.recalcCombatStats();
	} else if (!EffectWork::hasEffect(ch, kFxNauseous)) {
		ch.addEffect(kFxNauseous, 0, 255, false);
	}
}

// 44: and hit points every ten minutes.
void diseaseHitPoints(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	if (!EffectWork::addIfUnlocked(ch, kFxDiseaseHitPoints, call.effect.power, 10))
		return;
	if (ch.hitPoints.current > 1)
		work.inflict(ch, 1, 0, 0, false);
	else if (!EffectWork::hasEffect(ch, kFxNauseous))
		ch.addEffect(kFxNauseous, 0, 255, false);
}

// 47, 48
template<uint8 flag>
void dodgesCreature(EffectWork &work, const EffectCall &) {
	PlayerCharacter *attacker = work.attacker();
	if (attacker && (asSecret(*attacker).creatureTypeFlags & flag))
		work.globals().attackRoll -= 4;
}

// 49: power bit 4 is the side that prayed.
void prayer(EffectWork &work, const EffectCall &call) {
	const uint8 side = (call.effect.power & 0x10) ? Data::CS_ENEMY : Data::CS_PARTY;
	const int change = call.character.combatSide == side ? 1 : -1;
	work.globals().attackRoll += change;
	work.globals().savingThrow += change;
}

// 50, 54: a shield of one element is weak against the other.
template<uint8 resisted, uint8 feared>
void elementalShield(EffectWork &work, const EffectCall &) {
	CombatGlobals &g = work.globals();
	if (g.behaviorFlags & resisted)
		g.savingThrow += 2;
	else if (g.behaviorFlags & feared)
		g.damage = (uint8)MIN<int>(g.damage * 2, 255);
}

// 56
void renewInvisibility(EffectWork &work, const EffectCall &call) {
	if (call.op != EFF_REMOVE)
		call.character.addEffect(kFxInvisible, 1, 12, false);
	else if (EffectWork::fight())
		work.removeEffect(call.character, kFxInvisible);
}

// 57, 63
template<uint8 level>
void globe(EffectWork &work, const EffectCall &) {
	const uint8 spellId = work.globals().activeSpellId;
	const Common::Array<Data::Spells::SpellEntry> &spells = Data::Rules::getSpellEntries();
	if (spellId > 0 && spellId < spells.size() && spells[spellId].spellLevel <= level)
		work.nullify(0);
}

// 58
void petrifyingGaze(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	PlayerCharacter *target = work.pickEnemy(ch, kAimRay);
	if (!target)
		return;
	work.say(&ch, EffectWork::text("effects.gazes"));
	if (EffectWork::hasEffect(ch, kFxGazeReflectable)
			&& EffectWork::hasEffect(*target, kFxGazeMirror)) {
		work.say(target, EffectWork::text("effects.reflects"));
		target = &ch;
	}
	if (!work.save(*target, Data::Spells::SVS_PETRIFICATION))
		work.kill(*target, Data::S_STONED, EffectWork::text("effects.stoned"));
}

// 60
void needsMagicWeapon(EffectWork &work, const EffectCall &) {
	const Data::Items::CharacterItem *weapon = damagingWeapon(work.attacker());
	if (!weapon || (int8)weapon->bonus < 3)
		work.globals().damage = 0;
}

// 61
void ringOfFireResistance(EffectWork &work, const EffectCall &) {
	CombatGlobals &g = work.globals();
	if (!(g.behaviorFlags & CombatGlobals::DMG_FIRE))
		return;
	if (g.damage > 0)
		g.damage = (uint8)MAX<int>(g.damage - 2 * g.damageDice, g.damageDice);
	g.savingThrow += 4;
	if (!(g.behaviorFlags & CombatGlobals::DMG_MAGIC))
		work.nullify(0);
}

// 62
void regeneration(EffectWork &work, const EffectCall &call) {
	if (EffectWork::addIfUnlocked(call.character, kFxRegeneration, call.effect.power, 60)
			&& call.character.hitPoints.current < call.character.hitPoints.max)
		work.heal(call.character, 1);
}

// 64, 86
template<int modifier>
void poisonAttack(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (!target)
		return;
	int bonus = modifier;
	const Effect *own = target->getEffects()->findEffectById(kFxPoisonAttack);
	if (own)
		bonus = bonus < 0 ? 0 : bonus + own->power;
	const bool saved = work.save(*target, Data::Spells::SVS_POISON, bonus);
	work.addEffect(*target, kFxPoisoned, 0, 255, false, true, saved,
		EffectWork::text("effects.poisoned"));
	if (EffectWork::hasEffect(*target, kFxPoisoned))
		work.kill(*target, Data::S_DEAD, EffectWork::text("combat.killed"));
}

// 65
void petrifyingTouch(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (target && !work.save(*target, Data::Spells::SVS_PETRIFICATION))
		work.kill(*target, Data::S_STONED, EffectWork::text("effects.stoned"));
}

// 66: the victim's remains lie where the swallower stands.
void swallowWhole(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	Combat::CombatContext *ctx = EffectWork::fight();
	if ((int8)work.globals().attackRoll < 75 || !target || !target->enabled || !ctx)
		return;

	work.say(target, EffectWork::text("effects.swallowed"));
	target->healthStatus = Data::S_DEAD;
	target->enabled = false;
	target->hitPoints.current = 0;
	Data::Effects::EffectSystem effects(const_cast<EffectHandlerBase *>(call.handler),
		call.bridge);
	effects.removeHpZeroEffects(*target);
	work.say(target, EffectWork::text("combat.killed"));

	const TilePos pos = ctx->table.getCharacterPos(&call.character);
	if (target->combatState && !target->combatState->notInTeam) {
		const uint8 tile = ctx->map.getRawTile(pos);
		ctx->globals.downedMembers.push_back(
			CombatGlobals::DownedMemberRecord(target, pos, tile));
		++ctx->globals.membersOnGround;
		const Combat::TilePropertyProvider *tiles = ctx->map.getTilePropertyProvider();
		if (tiles && tile != tiles->stinkingCloudTile())
			ctx->map.setRawTile(pos, tiles->corpseTile());
	}
	if (rollDice(1, 100) <= 50)
		work.say(&call.character, EffectWork::text("effects.belches"));
	else
		work.say(target, EffectWork::text("effects.digested"));

	const int index = ctx->table.findIndex(target);
	if (index >= 0) {
		ctx->table.setPosition(index, pos);
		ctx->table.setSize(index, 0);
		ctx->table.rebuildOccupancy();
	}
	target->resetCombatAction();
	EffectWork::countTeams();
	if (call.bridge)
		call.bridge->requestRefresh(EffectHostBridge::RF_CHARACTER_PANEL
			| EffectHostBridge::RF_VIEWPORT);
}

// 67
void breatheFireAdjacent(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	const uint8 round = work.globals().turnCounter;
	if (round == 0 || asSecret(ch).getBasePrimaryRoll().attacks < round)
		return;
	PlayerCharacter *target = targetOf(ch);
	if (!target || EffectWork::distance(ch, *target) >= 2)
		return;
	work.say(&ch, EffectWork::text("effects.breathesfire"));
	work.inflict(*target, 8, CombatGlobals::DMG_FIRE | CombatGlobals::DMG_DRAGON_BREATH,
		2, work.save(*target, Data::Spells::SVS_BREATH));
}

// 68
void feebleminded(EffectWork &work, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	ch.abilities.intelligence.current = 3;
	ch.abilities.wisdom.current = 3;
	work.say(&ch, EffectWork::text("effects.stupid"));
	if (!ch.combatState)
		return;
	ch.combatState->canCast = false;
	if (ch.combatState->spellId != 0) {
		work.say(&ch, EffectWork::text("combat.lostspell"));
		ch.removeMemorizedSpell(ch.combatState->spellId);
		ch.combatState->spellId = 0;
	}
}

// 69
void invisibleToAnimals(EffectWork &work, const EffectCall &call) {
	if (!(asSecret(call.character).creatureTypeFlags & kCreatureAnimalMask)
			|| EffectWork::hasEffect(call.character, kFxSeeInvisible))
		return;
	work.globals().targetUnavailable = true;
	work.globals().attackRoll -= 4;
}

// 70
void confusingGaze(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	PlayerCharacter *target = work.pickEnemy(ch, kAimTouch);
	if (!target || EffectWork::distance(ch, *target) >= 2)
		return;
	work.say(&ch, EffectWork::text("effects.gazes"));
	if (!work.save(*target, Data::Spells::SVS_SPELL))
		work.addEffect(*target, kFxConfusion, rollDice(1, 10) + 2, (uint8)target->combatSide,
			true, true, false, EffectWork::text("effects.stares"));
}

// 71
void faerieFire(EffectWork &, const EffectCall &call) {
	adjustArmor(call.character, -2);
}

// 74
void bootsOfSpeed(EffectWork &, const EffectCall &call) {
	adjustArmor(call.character, 2);
}

// 75
void holyWater(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (!target || !(asSecret(*target).targetFlags & kTargetHurtByHolyWater))
		return;
	work.globals().damageDice = 6;
	work.globals().damage = (uint8)CLIP(rollDice(6, 6)
		+ call.character.getMeleeDamageBonus(), 0, 255);
	++work.globals().attackRoll;
}

/** Fight whoever stands nearest. */
void goBerserk(EffectWork &work, PlayerCharacter &ch, bool tell) {
	ch.ai_control = true;
	const uint8 npc = (uint8)ch.npc;
	ch.npc = (int8)(npc <= 0x7F || npc == kNpcControlled ? kNpcControlled : kNpcBerserk);
	if (!EffectWork::fight() || !ch.combatState)
		return;

	PlayerCharacter *nearest = nullptr;
	uint8 nearestRange = 0xFF;
	for (PlayerCharacter *other : EffectWork::creatures()) {
		if (!other || other == &ch || !other->enabled)
			continue;
		const uint8 range = EffectWork::distance(ch, *other);
		if (range < nearestRange) {
			nearest = other;
			nearestRange = range;
		}
	}
	ch.combatState->canCast = false;
	ch.combatState->target = nearest;
	if (nearest)
		ch.combatSide = otherSide(nearest->combatSide);
	if (tell)
		work.say(&ch, EffectWork::text("effects.berserk"));
	EffectWork::countTeams();
}

// 77
void berserk(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	if (call.op != EFF_REMOVE) {
		goBerserk(work, ch, true);
		return;
	}
	EffectWork::releaseControl(ch);
	ch.combatSide = Data::CS_PARTY;
	EffectWork::countTeams();
}

// 78
void saveBonus(EffectWork &work, const EffectCall &) {
	++work.globals().savingThrow;
}

// 79
void ironGolem(EffectWork &work, const EffectCall &call) {
	CombatGlobals &g = work.globals();
	PlayerCharacter &ch = call.character;
	const uint8 magicFire = CombatGlobals::DMG_FIRE | CombatGlobals::DMG_MAGIC;
	const uint8 damage = g.damage;
	const uint8 element = g.behaviorFlags;
	work.nullify(0);
	if (damage == 0)
		return;
	if ((element & magicFire) == magicFire) {
		work.say(&ch, EffectWork::text("effects.healed"));
		ch.hitPoints.current = (uint8)MIN<int>(ch.hitPoints.current + damage,
			ch.hitPoints.max);
	} else if ((element & CombatGlobals::DMG_ELECTRICITY)
			&& !EffectWork::hasEffect(ch, kFxSlow)) {
		ch.addEffect(kFxSlow, 3, 255, false);
		work.say(&ch, EffectWork::isName(kFxSlow));
	}
}

// 80
void breatheFireAtTarget(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = work.pickEnemy(call.character, kAimTouch);
	if (!target)
		return;
	work.say(&call.character, EffectWork::text("effects.breathesfire"));
	work.inflict(*target, 7, CombatGlobals::DMG_FIRE | CombatGlobals::DMG_DRAGON_BREATH,
		2, work.save(*target, Data::Spells::SVS_BREATH));
}

// 81: better the nearer the target is.
void spit(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	PlayerCharacter *target = work.pickEnemy(ch, kAimRay);
	const int range = target ? EffectWork::distance(ch, *target) : 0xFF;
	if (range > 11)
		return;
	const int chance = work.globals().turnCounter == 0 ? 10 : (11 - range) * 10;
	if (chance <= 0)
		return;
	if (rollDice(1, 100) > chance) {
		work.say(&ch, EffectWork::text("effects.spitsmisses"));
		return;
	}
	work.say(&ch, EffectWork::text("effects.spits"));
	work.inflict(*target, rollDice(4, 8), CombatGlobals::DMG_ACID, 2,
		work.save(*target, Data::Spells::SVS_BREATH));
}

// 82
void dragonFear(EffectWork &work, const EffectCall &call) {
	for (PlayerCharacter *other : EffectWork::creatures()) {
		if (!other || !other->enabled || other->combatSide == call.character.combatSide
				|| asSecret(*other).highestLevel >= 5
				|| EffectWork::hasEffect(*other, kFxImmuneFear)
				|| EffectWork::hasEffect(*other, kFxFear))
			continue;
		if (work.addEffect(*other, kFxFear, 0, 255, true, false, false,
				EffectWork::text("effects.terrified")))
			EffectWork::panic(*other);
	}
}

/** 83, 104: three breaths, each as strong as the dragon was at its best. */
template<uint8 element, uint8 length>
void dragonBreath(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	uint8 &breaths = call.effect.power;
	if (work.globals().turnCounter == 0 || breaths > 3)
		breaths = 3;
	Combat::CombatContext *ctx = EffectWork::fight();
	if (breaths == 0 || !ctx)
		return;
	PlayerCharacter *aim = work.pickEnemy(ch, kAimRay);
	if (!aim)
		return;
	const Common::Array<PlayerCharacter *> targets = EffectWork::coneTargets(
		ctx->table.getCharacterPos(&ch), ctx->table.getCharacterPos(aim), 3, length, &ch);
	if (targets.empty())
		return;
	for (const PlayerCharacter *target : targets) {
		if (target->combatSide == ch.combatSide)
			return;
	}
	work.say(&ch, EffectWork::text(element == CombatGlobals::DMG_COLD
		? "effects.breathescold" : "effects.breathesfire2"));
	--breaths;
	breathe(work, ch, targets, ch.hitPoints.max,
		element | CombatGlobals::DMG_DRAGON_BREATH);
}

// 88
void paralyzingTouch(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (target)
		work.addEffect(*target, kFxParalyzed, 10, 12, false, true,
			work.save(*target, Data::Spells::SVS_POISON),
			EffectWork::text("effects.poisonparalyzed"));
}

// 89: power bit 4 tells that this round's first attack has missed.
void displaced(EffectWork &work, const EffectCall &call) {
	CombatGlobals &g = work.globals();
	if (g.turnCounter == 0 && g.attackRoll == 0) {
		call.effect.power &= 0x0F;
	} else if (!(call.effect.power & 0x10)) {
		g.attackRoll = 0xFF;
		call.effect.power |= 0x10;
	}
}

// 90
void immuneToBashing(EffectWork &work, const EffectCall &) {
	const Data::Items::CharacterItem *weapon = damagingWeapon(work.attacker());
	if (weapon && (weapon->prop().wpnType & 0x80))
		work.globals().damage = 0;
}

// 92
void immuneToFear(EffectWork &work, const EffectCall &) {
	work.nullify(kFxFear);
}

// 94
void constitutionPoisonSave(EffectWork &work, const EffectCall &call) {
	const Data::Spells::SaveVerseType type = work.globals().savingThrowType;
	if (type == Data::Spells::SVS_SPELL || type == Data::Spells::SVS_ROD_STAFF_WAND
			|| type == Data::Spells::SVS_POISON)
		work.globals().savingThrow +=
			constitutionSaveBonus(call.character.abilities.constitution.current);
}

// 97
void constitutionSpellSave(EffectWork &work, const EffectCall &call) {
	const Data::Spells::SaveVerseType type = work.globals().savingThrowType;
	if (type == Data::Spells::SVS_SPELL || type == Data::Spells::SVS_ROD_STAFF_WAND)
		work.globals().savingThrow +=
			constitutionSaveBonus(call.character.abilities.constitution.current);
}

// 99
void immuneToPoison(EffectWork &work, const EffectCall &) {
	work.nullify(kFxPoisoned);
	work.nullify(kFxParalyzed);
	if (work.globals().savingThrowType == Data::Spells::SVS_POISON)
		work.globals().savingThrow = 100;
}

// 100
void delayedBlast(EffectWork &work, const EffectCall &call) {
	Combat::CombatContext *ctx = EffectWork::fight();
	if (call.op != EFF_REMOVE || !ctx)
		return;
	SecretCharacter &owner = asSecret(call.character);
	const uint8 index = call.effect.power >> 4;
	const Combat::CloudEffect *blast = ctx->clouds.find(&owner, index,
		Combat::kCloudDelayedBlast);
	if (!blast)
		return;
	const TilePos center = blast->center;
	work.say(&owner, EffectWork::text("effects.blastgoesoff"));
	ctx->clouds.expire(&owner, index, call.bridge, Combat::kCloudDelayedBlast);

	Common::Array<PlayerCharacter *> targets;
	ctx->buildTargetListCore(center, 1, DIR_ANY, 3);
	for (const Combat::TargetEntry &entry : ctx->targetList.entries) {
		if (PlayerCharacter *ch = ctx->table.getCharacter(entry.idx))
			targets.push_back(ch);
	}
	CombatGlobals &g = work.globals();
	const bool multiTarget = g.multiTarget;
	const uint8 level = owner.effectiveLevel(Data::C_MAGICUSER);
	const int damage = level + rollDice(level, 6);
	g.multiTarget = true;
	g.damageDice = level;
	for (PlayerCharacter *target : targets)
		work.inflict(*target, damage, CombatGlobals::DMG_FIRE | CombatGlobals::DMG_MAGIC,
			2, work.save(*target, Data::Spells::SVS_SPELL));
	g.multiTarget = multiTarget;
}

// 103
void needsMagicOrLevel(EffectWork &work, const EffectCall &) {
	PlayerCharacter *attacker = work.attacker();
	const Data::Items::CharacterItem *weapon = damagingWeapon(attacker);
	if (!attacker || (weapon && weapon->bonus != 0))
		return;
	if (attacker->race != Data::R_MONSTER || asSecret(*attacker).highestLevel < 4)
		work.globals().damage = 0;
}

// 105
void rangerDamage(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *target = targetOf(call.character);
	if (target && (asSecret(*target).creatureTypeFlags & kCreatureRangerFoe)
			&& EffectWork::distance(call.character, *target) <= 1)
		work.globals().damage += asSecret(call.character).effectiveLevel(Data::C_RANGER);
}

// 107
void confusedBerserk(EffectWork &work, const EffectCall &call) {
	PlayerCharacter &ch = call.character;
	if (call.op != EFF_REMOVE) {
		goBerserk(work, ch, false);
		return;
	}
	EffectWork::releaseControl(ch);
	ch.combatSide = call.effect.power ? Data::CS_ENEMY : Data::CS_PARTY;
	EffectWork::countTeams();
}

// 108
void lastingInvisibility(EffectWork &, const EffectCall &call) {
	call.character.addEffect(kFxInvisible, 255, 255, false);
}

// 110: the paladin may cure diseases again.
void recentCure(EffectWork &, const EffectCall &call) {
	SecretCharacter &ch = asSecret(call.character);
	const uint8 level = ch.effectiveLevel(Data::C_PALADIN);
	if (call.op == EFF_REMOVE && level > 0)
		ch.cureDiseaseUses = (level - 1) / 5 + 1;
}

// 111
void fearEnds(EffectWork &, const EffectCall &call) {
	if (call.op != EFF_REMOVE)
		return;
	EffectWork::releaseControl(call.character);
	if (call.character.combatState)
		call.character.combatState->fleeing = false;
}

// 112
void zapAttacker(EffectWork &work, const EffectCall &call) {
	PlayerCharacter *attacker = work.attacker();
	CombatGlobals &g = work.globals();
	const uint8 damage = g.damage;
	const uint8 element = g.behaviorFlags;
	if (!attacker || damage == 0 || EffectWork::distance(*attacker, call.character) > 1)
		return;
	work.say(attacker, EffectWork::text("effects.zapped"));
	work.inflict(*attacker, damage * 2, CombatGlobals::DMG_MAGIC, 0, false);
	g.damage = damage;
	g.behaviorFlags = element;
}

// 113
void giantStrength(EffectWork &work, const EffectCall &call) {
	work.say(&call.character, EffectWork::text("effects.gainsstrength"));
}

/** Nauseated without a save, coughing with one. */
void checkStinkingCloud(EffectWork &work, PlayerCharacter &ch) {
	SecretCharacter &secret = asSecret(ch);
	// The helpless and creatures that need no air are spared.
	if ((secret.targetFlags & kTargetCloudImmune) || EffectWork::hasEffect(ch, kFxNauseous)
			|| EffectWork::hasEffect(ch, kFxImmunePoison))
		return;

	Combat::CombatContext *ctx = EffectWork::fight();
	CombatGlobals &g = work.globals();
	PlayerCharacter *const attacker = g.attacker;
	const Combat::CloudEffect *cloud = nullptr;
	for (const Combat::CloudEffect &candidate : ctx->clouds.clouds()) {
		if (candidate.kind == Combat::kCloudStinking
				&& ctx->clouds.covers(candidate, ctx->table.getCharacterPos(&ch)))
			cloud = &candidate;
	}
	if (cloud)
		g.attacker = cloud->owner;

	const bool saved = work.save(ch, Data::Spells::SVS_POISON);
	const uint8 effectId = saved ? kFxCoughing : kFxNauseous;
	work.addEffect(ch, effectId, saved ? 1 : rollDice(1, 4) + 1, 255, false, false,
		false, EffectWork::text(saved ? "effects.cough" : "effects.nausea"));
	if (EffectWork::hasEffect(ch, effectId))
		work.callHandler(effectId, ch);
	g.attacker = attacker;
}

/** Deadly to the weak; levels 5 and 6 may save, higher ones breathe freely. */
void checkCloudkill(EffectWork &work, PlayerCharacter &ch) {
	const uint8 level = asSecret(ch).highestLevel;
	if (level > 6 || (level >= 5
			&& work.save(ch, Data::Spells::SVS_POISON, level == 5 ? -4 : 0)))
		return;
	work.say(&ch, EffectWork::text("effects.poisoned"));
	ch.addEffect(kFxPoisoned, 0, 255, false);
	work.kill(ch, Data::S_DEAD, EffectWork::text("combat.killed"));
}

/** Put a creature back on its last cell if that is still free. */
bool returnToField(PlayerCharacter &ch) {
	Combat::CombatContext *ctx = EffectWork::fight();
	const int index = ctx->table.findIndex(&ch);
	const Combat::TilePropertyProvider *tiles = ctx->map.getTilePropertyProvider();
	if (index < 0 || !tiles)
		return false;
	const TilePos pos = ctx->table.getTilePos(index);
	if (!EffectWork::fitsAt(ch, pos))
		return false;
	const uint8 size = ch.iconDimension & 7;
	ctx->table.setSize(index, size ? size : 1);
	ctx->table.rebuildOccupancy();

	// The body goes; another one may still lie there.
	bool othersLie = false;
	int savedTile = -1;
	for (CombatGlobals::DownedMemberRecord &record : ctx->globals.downedMembers) {
		if (record.character == &ch) {
			savedTile = record.savedTile;
			record = CombatGlobals::DownedMemberRecord();
		} else if (record.character && record.pos == pos) {
			othersLie = true;
		}
	}
	if (savedTile >= 0 && !othersLie && tiles->isBodyTile(ctx->map.getRawTile(pos))
			&& !tiles->isBodyTile((uint8)savedTile))
		ctx->map.setRawTile(pos, (uint8)savedTile);
	return true;
}

struct EffectEntry {
	uint8 id;
	EffectHandlerBase::Handler handler;
};

// InitEffectHandlers.
const EffectEntry kEffects[] = {
	{ 1, runEffect<bless, false> },
	{ 2, runEffect<curse, false> },
	{ 3, runEffect<sticksToSnakes, true> },
	{ 4, runEffect<dispelEvil, false> },
	{ 5, doNothing },
	{ 6, runEffect<immuneTo<CombatGlobals::DMG_ELECTRICITY>, false> },
	{ 7, runEffect<typeHitBonus, false> },
	{ 8, runEffect<protectionFromEvil, false> },
	{ 9, runEffect<protectionFromGood, false> },
	{ 10, runEffect<resistElement<CombatGlobals::DMG_COLD>, false> },
	{ 11, runEffect<charm, true> },
	{ 12, doNothing },
	{ 13, runEffect<barkskin, false> },
	{ 14, doNothing },
	{ 15, runEffect<slowPoisonHit, true> },
	{ 16, doNothing },
	{ 17, runEffect<shield, false> },
	{ 18, runEffect<resistSleepCharm<30>, false> },
	{ 19, doNothing },
	{ 20, runEffect<resistElement<CombatGlobals::DMG_FIRE>, false> },
	{ 21, runEffect<silence, false> },
	{ 22, runEffect<slowPoisonEnd, true> },
	{ 23, runEffect<spiritualHammer, true> },
	{ 24, doNothing },
	{ 25, runEffect<invisible, false> },
	{ 26, runEffect<dwarfHitBonus, false> },
	{ 27, runEffect<helpless, true> },
	{ 28, runEffect<mirrorImage, false> },
	{ 29, runEffect<enfeeble, false> },
	{ 30, runEffect<coughing, false> },
	{ 31, runEffect<helpless, true> },
	{ 32, runEffect<dispelEvilTouch, false> },
	{ 33, runEffect<blind, false> },
	{ 34, runEffect<diseased, true> },
	{ 35, runEffect<confusion, false> },
	{ 36, runEffect<bestowCurse, false> },
	{ 37, runEffect<blinking, false> },
	{ 38, doNothing },
	{ 39, runEffect<hasted, false> },
	{ 40, runEffect<cloudEnds<Combat::kCloudStinking>, true> },
	{ 41, runEffect<protectionFromMissiles, false> },
	{ 42, runEffect<slowed, false> },
	{ 43, runEffect<diseaseStrength, true> },
	{ 44, runEffect<diseaseHitPoints, true> },
	{ 45, runEffect<protectionFromEvil, false> },
	{ 46, runEffect<protectionFromGood, false> },
	{ 47, runEffect<dodgesCreature<kCreatureGiant>, false> },
	{ 48, runEffect<dodgesCreature<kCreatureGnomeFoe>, false> },
	{ 49, runEffect<prayer, false> },
	{ 50, runEffect<elementalShield<CombatGlobals::DMG_COLD, CombatGlobals::DMG_FIRE>, false> },
	{ 51, runEffect<helpless, true> },
	{ 52, runEffect<helpless, true> },
	{ 53, runEffect<helpless, true> },
	{ 54, runEffect<elementalShield<CombatGlobals::DMG_FIRE, CombatGlobals::DMG_COLD>, false> },
	{ 55, doNothing },
	{ 56, runEffect<renewInvisibility, true> },
	{ 57, runEffect<globe<4>, false> },
	{ 58, runEffect<petrifyingGaze, false> },
	{ 59, doNothing },
	{ 60, runEffect<needsMagicWeapon, false> },
	{ 61, runEffect<ringOfFireResistance, false> },
	{ 62, runEffect<regeneration, true> },
	{ 63, runEffect<globe<3>, false> },
	{ 64, runEffect<poisonAttack<0>, false> },
	{ 65, runEffect<petrifyingTouch, false> },
	{ 66, runEffect<swallowWhole, false> },
	{ 67, runEffect<breatheFireAdjacent, false> },
	{ 68, runEffect<feebleminded, false> },
	{ 69, runEffect<invisibleToAnimals, false> },
	{ 70, runEffect<confusingGaze, false> },
	{ 71, runEffect<faerieFire, false> },
	{ 72, doNothing },
	{ 73, runEffect<immuneTo<CombatGlobals::DMG_DRAGON_BREATH>, false> },
	{ 74, runEffect<bootsOfSpeed, false> },
	{ 75, runEffect<holyWater, false> },
	{ 76, doNothing },
	{ 77, runEffect<berserk, true> },
	{ 78, runEffect<saveBonus, false> },
	{ 79, runEffect<ironGolem, false> },
	{ 80, runEffect<breatheFireAtTarget, false> },
	{ 81, runEffect<spit, false> },
	{ 82, runEffect<dragonFear, false> },
	{ 83, runEffect<dragonBreath<CombatGlobals::DMG_COLD, 7>, false> },
	{ 84, doNothing },
	{ 85, doNothing },
	{ 86, runEffect<poisonAttack<-2>, false> },
	{ 87, doNothing },
	{ 88, runEffect<paralyzingTouch, false> },
	{ 89, runEffect<displaced, false> },
	{ 90, runEffect<immuneToBashing, false> },
	{ 91, runEffect<cloudEnds<Combat::kCloudKill>, true> },
	{ 92, runEffect<immuneToFear, false> },
	{ 93, runEffect<immuneTo<CombatGlobals::DMG_FIRE>, false> },
	{ 94, runEffect<constitutionPoisonSave, false> },
	{ 95, runEffect<resistSleepCharm<90>, false> },
	{ 96, runEffect<resistSleepCharm<100>, false> },
	{ 97, runEffect<constitutionSpellSave, false> },
	{ 98, runEffect<immuneTo<CombatGlobals::DMG_COLD>, false> },
	{ 99, runEffect<immuneToPoison, false> },
	{ 100, runEffect<delayedBlast, true> },
	{ 101, doNothing },
	{ 102, doNothing },
	{ 103, runEffect<needsMagicOrLevel, false> },
	{ 104, runEffect<dragonBreath<CombatGlobals::DMG_FIRE, 9>, false> },
	{ 105, runEffect<rangerDamage, false> },
	{ 106, runEffect<helpless, true> },
	{ 107, runEffect<confusedBerserk, true> },
	{ 108, runEffect<lastingInvisibility, false> },
	{ 109, doNothing },
	{ 110, runEffect<recentCure, true> },
	{ 111, runEffect<fearEnds, true> },
	{ 112, runEffect<zapAttacker, false> },
	{ 113, runEffect<giantStrength, false> }
};

} // namespace

SecretEffectHandler::SecretEffectHandler() {
	setupHandlers();
}

const uint8 *SecretEffectHandler::getTriggerSet(uint8 setId, uint &count) const {
	if (setId >= ARRAYSIZE(kTriggerSets)) {
		count = 0;
		return nullptr;
	}
	count = kTriggerSets[setId].count;
	return kTriggerSets[setId].ids;
}

const uint8 *SecretEffectHandler::getHpZeroEffects(uint &count) const {
	count = ARRAYSIZE(kHpZeroEffects);
	return kHpZeroEffects;
}

bool SecretEffectHandler::isGroupRadiatingEffect(uint8 rawId, uint8 &range) const {
	range = rawId == kFxPrayer ? 6 : 1;
	return rawId == kFxSilence || rawId == kFxProtEvilRadius
		|| rawId == kFxProtGoodRadius || rawId == kFxPrayer;
}

void SecretEffectHandler::checkCloudEffect(Data::PlayerCharacter &ch,
		Data::Effects::EffectHostBridge *bridge) const {
	Combat::CombatContext *ctx = EffectWork::fight();
	if (!ch.enabled || !ctx)
		return;
	const Combat::TilePropertyProvider *tiles = ctx->map.getTilePropertyProvider();
	if (!tiles)
		return;
	EffectWork work(this, bridge, &ctx->globals);
	if (ctx->touchesTile(&ch, 0xFF, tiles->stinkingCloudTile()))
		checkStinkingCloud(work, ch);
	if (ch.enabled && ctx->touchesTile(&ch, 0xFF, tiles->cloudkillTile()))
		checkCloudkill(work, ch);
}

bool SecretEffectHandler::checkUnaffectedEffect(Data::PlayerCharacter &ch,
		Data::Effects::EffectHostBridge *bridge, Combat::CombatGlobals *combat,
		uint8 effectId, uint16 duration, uint8 power, bool immediate,
		bool checkSave, bool saved, const char *message) const {
	return EffectWork(this, bridge, combat).addEffect(ch, effectId, duration, power,
		immediate, checkSave, saved, message ? message : "");
}

void SecretEffectHandler::inflictSpellDamage(Data::PlayerCharacter &target,
		uint8 amount, uint8 element, uint8 saveReduction, bool saved,
		Data::Effects::EffectHostBridge *bridge, Combat::CombatGlobals *combat) const {
	EffectWork(this, bridge, combat).inflict(target, amount, element, saveReduction,
		saved);
}

bool SecretEffectHandler::reviveCreature(Data::PlayerCharacter &ch, uint8 hp,
		Data::Effects::EffectHostBridge *bridge) const {
	EffectWork work(this, bridge, nullptr);
	if (EffectWork::fight() && !returnToField(ch))
		return false;
	ch.healthStatus = Data::S_OKAY;
	ch.enabled = true;
	ch.hitPoints.current = hp;
	EffectWork::countTeams();
	if (bridge)
		bridge->requestRefresh(EffectHostBridge::RF_CHARACTER_PANEL);
	return true;
}

void SecretEffectHandler::wakeUnconscious(Data::PlayerCharacter &ch,
		Combat::CombatGlobals *, Data::Effects::EffectHostBridge *) const {
	if (ch.healthStatus != Data::S_UNCONSCIOUS)
		return;
	ch.healthStatus = Data::S_OKAY;
	ch.enabled = true;
}

const uint8 *SecretEffectHandler::getHelplessEffects(uint &count) const {
	static const uint8 kHelplessEffects[] = { 31, 51, 52, 53 };
	count = ARRAYSIZE(kHelplessEffects);
	return kHelplessEffects;
}

void SecretEffectHandler::setupHandlers() {
	clearHandlers();
	setDefaultHandler(logUnknown);
	for (uint i = 0; i < ARRAYSIZE(kEffects); ++i)
		setSpecHandler(kEffects[i].id, kEffects[i].handler);
}

} // namespace Secret
} // namespace Goldbox
