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

#include "goldbox/secret/secret_spells.h"
#include "common/debug.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/cloud_effect_manager.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/core/direction.h"
#include "goldbox/core/field_path.h"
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
#include "goldbox/spells/spell_apply.h"
#include "goldbox/spells/spell_context.h"
#include "goldbox/spells/spell_duration.h"
#include "goldbox/spells/spell_handlers.h"
#include "goldbox/spells/spell_registry.h"

namespace Goldbox {
namespace Secret {

using Goldbox::Combat::CombatContext;
using Goldbox::Combat::CombatGlobals;
using Goldbox::Data::PlayerCharacter;
using Goldbox::Data::Effects::Effect;

namespace {

const uint kSpellCount = 117;

// Spells whose code asks for its own number.
const uint8 kSpellHoldPersonCleric = 23;
const uint8 kSpellSlowPoison = 26;
const uint8 kSpellCauseDisease = 40;
const uint8 kSpellHoldPersonMage = 49;
const uint8 kSpellPotionOfSpeed = 57;
const uint8 kSpellGiantStrength = 59;
const uint8 kSpellWandOfParalyzation = 61;
const uint8 kSpellWandOfFireballs = 64;

const uint8 kFire = CombatGlobals::DMG_FIRE | CombatGlobals::DMG_MAGIC;
const uint8 kCold = CombatGlobals::DMG_COLD | CombatGlobals::DMG_MAGIC;
const uint8 kLightning = CombatGlobals::DMG_ELECTRICITY | CombatGlobals::DMG_MAGIC;
const uint8 kMagic = CombatGlobals::DMG_MAGIC;
const uint8 kDeath = CombatGlobals::DMG_UNKNOWN_40;

const uint8 kCreatureMammal = 0x02;
const uint8 kCreatureSnake = 0x10;
const uint8 kTargetCharmable = 0x02;
const uint8 kTargetDeathImmune = 0x08;

const uint kMaxBlastDelay = 50;

/** One cast under way: who casts what on whom. */
class Cast {
public:
	Cast(const Spells::SpellContext &spellContext,
			const Spells::SpellDefinition &spellDefinition,
			const Spells::TargetSelection &selection)
		: context(spellContext), definition(spellDefinition),
		  id((uint8)spellDefinition.id), level(spellContext.casterLevel),
		  targets(selection.targetCharacters),
		  cell((uint8)selection.tileX, (uint8)selection.tileY),
		  work(spellContext.effectSystem->getHandler(),
			spellContext.effectSystem->getHostBridge(), spellContext.combat) {
	}

	PlayerCharacter &caster() { return *context.caster; }
	/** The first target, or nullptr. */
	PlayerCharacter *target() { return targets.empty() ? nullptr : targets[0]; }
	uint16 duration() const {
		return Spells::computeSpellDuration(id, level, context.inCombat);
	}
	const Data::Spells::SpellEntry &entry() const { return *definition.entry; }

	/** ResolveSpell: the damage and the effect of the spell's table entry. */
	void resolve(const Common::String &message, bool onRemove = false,
			uint8 power = 0) {
		Spells::SpellApplyParams params;
		params.effectImmediate = onRemove;
		params.effectPowerOverride = power;
		apply(message, params);
	}

	void resolveDamage(int damage, uint8 element, uint8 dice) {
		Spells::SpellApplyParams params;
		params.baseDamage = (uint8)CLIP(damage, 0, 255);
		params.behaviorFlags = element;
		params.damageDice = dice;
		apply(Common::String(), params);
	}

	const Spells::SpellContext &context;
	const Spells::SpellDefinition &definition;
	const uint8 id;
	const uint8 level;
	Common::Array<PlayerCharacter *> targets;
	const TilePos cell;
	EffectWork work;

private:
	void apply(const Common::String &message, const Spells::SpellApplyParams &params) {
		// The spell's own message, not the shared one of its number.
		Spells::SpellDefinition spell = definition;
		spell.effectMessage = message;
		Spells::TargetSelection selection;
		selection.targetCharacters = targets;
		selection.tileX = cell.col;
		selection.tileY = cell.row;
		if (!targets.empty())
			Spells::applyOnTargets(context, spell, selection, params);
	}
};

typedef void (*SpellFunction)(Cast &);

Data::CombatSide otherSide(Data::CombatSide side) {
	return side == Data::CS_PARTY ? Data::CS_ENEMY : Data::CS_PARTY;
}

/** Drop the targets of the other side, and those with an enemy at hand. */
void keepSide(Cast &cast, Data::CombatSide side, bool dropEngaged) {
	CombatContext *ctx = EffectWork::fight();
	Common::Array<PlayerCharacter *> kept;
	for (PlayerCharacter *target : cast.targets) {
		if (target->combatSide != side)
			continue;
		if (dropEngaged && ctx) {
			ctx->buildTargetList(target, 1);
			if (!ctx->targetList.targetOrder.empty())
				continue;
		}
		kept.push_back(target);
	}
	cast.targets = kept;
	cast.work.globals().multiTarget = true;
}

/**
 * ApplyEffectToTargets, last to first: each target may save, and only one that
 * does not gets the effect.
 */
void applyWithSaves(Cast &cast, int saveModifier, const Common::String &message,
		bool onRemove = false) {
	const bool holdsPersons = cast.id == kSpellHoldPersonCleric
		|| cast.id == kSpellHoldPersonMage;
	for (uint i = cast.targets.size(); i-- > 0;) {
		PlayerCharacter &target = *cast.targets[i];
		if (i + 1 < cast.targets.size() && cast.context.observer)
			cast.context.observer->onSpellProjectile(&cast.caster(), &target);
		bool saved = cast.work.save(target, cast.entry().saveType, saveModifier);
		if (holdsPersons && target.race == Data::R_MONSTER)
			saved = true;
		if (!saved)
			cast.work.addEffect(target, cast.entry().effectId, cast.duration(),
				cast.level, onRemove, true, false, message);
	}
}

void healTarget(Cast &cast, int amount) {
	if (PlayerCharacter *target = cast.target())
		cast.work.heal(*target, (uint8)amount);
}

/** Heal without the hit points in the message. */
void healQuietly(Cast &cast, PlayerCharacter &target, int amount) {
	if (target.healHp((uint8)amount, true))
		cast.work.say(&target, EffectWork::text("effects.healed"));
}

/**
 * Whether the target's effects let a deadly spell through: the damage or
 * effect under way is what an immunity takes away.
 */
bool passesGuards(Cast &cast, PlayerCharacter &target) {
	CombatGlobals &g = cast.work.globals();
	g.behaviorFlags = kDeath;
	g.damage = 255;
	cast.work.triggerSet(Data::Effects::ES_APPLY_WITH_MESSAGE_GUARDS, target);
	const bool passes = g.damage != 0;
	g.damage = 0;
	return passes;
}

/** A spell that ends the target unless it saves. */
template<uint8 status>
void slayOutright(Cast &cast, const char *message) {
	PlayerCharacter *target = cast.target();
	if (target && passesGuards(cast, *target)
			&& !cast.work.save(*target, Data::Spells::SVS_SPELL))
		cast.work.kill(*target, status, EffectWork::text(message));
	cast.work.globals().behaviorFlags = 0;
}

int dispelChance(int level, int resisting) {
	return 50 + (level > resisting ? (level - resisting) * 5 : (level - resisting) * 2);
}

const Data::Spells::SpellEntry *findEntry(uint8 spellId) {
	const Common::Array<Data::Spells::SpellEntry> &entries =
		Data::Rules::getSpellEntries();
	return spellId < entries.size() ? &entries[spellId] : nullptr;
}

/** An effect told by its name. */
template<uint8 effectId>
void namedEffect(Cast &cast) {
	cast.resolve(EffectWork::isName(effectId));
}

void affected(Cast &cast) {
	cast.resolve(EffectWork::text("effects.affected"));
}

void protect(Cast &cast) {
	cast.resolve(EffectWork::text("effects.protected"));
}

void quietEffect(Cast &cast) {
	cast.resolve(Common::String());
}

/** The numbers the original gives a routine that does nothing. */
void noSpell(Cast &) {
}

/** Damage of dice d sides plus a bonus. */
template<int dice, int sides, int bonus, uint8 element>
void diceDamage(Cast &cast) {
	cast.resolveDamage(rollDice(dice, sides) + bonus, element, dice);
}

template<int dice, int sides, int bonus>
void cureWounds(Cast &cast) {
	healTarget(cast, rollDice(dice, sides) + bonus);
}

// 1
void bless(Cast &cast) {
	keepSide(cast, cast.caster().combatSide, true);
	cast.resolve(EffectWork::isName(kFxBless));
}

// 2
void curse(Cast &cast) {
	keepSide(cast, otherSide(cast.caster().combatSide), false);
	cast.resolve(EffectWork::isName(kFxCurse));
}

// 9
void burningHands(Cast &cast) {
	cast.resolveDamage(cast.level, kFire, 0);
}

void charmTarget(Cast &cast, bool charmable, const Common::String &refusal) {
	PlayerCharacter &target = *cast.target();
	if (!charmable) {
		cast.work.say(&target, refusal);
		return;
	}
	const uint8 side = cast.caster().combatSide == Data::CS_ENEMY ? 0x80 : 0;
	cast.resolve(EffectWork::isName(kFxCharm), true, side + cast.level);
	if (Effect *charm = target.getEffects()->findEffectById(kFxCharm))
		cast.work.callHandler(kFxCharm, target, charm);
}

// 10
void charmPerson(Cast &cast) {
	const SecretCharacter &target = asSecret(*cast.target());
	charmTarget(cast, target.recordRace() < 7 || (target.targetFlags & kTargetCharmable),
		EffectWork::text("effects.unaffected"));
}

// 96
void charmPersonOrMammal(Cast &cast) {
	const SecretCharacter &target = asSecret(*cast.target());
	charmTarget(cast, target.recordRace() < 7
		|| (target.creatureTypeFlags & kCreatureMammal),
		EffectWork::text("effects.notcharmed"));
}

// 12
void enlarge(Cast &cast) {
	static const uint8 kStrength[] = { 23, 18, 18, 18, 18, 18, 18, 19, 20, 21, 22, 22 };
	static const uint8 kException[] = { 0, 0, 1, 51, 76, 91, 100, 0, 0, 0, 0, 0 };
	SecretCharacter &target = asSecret(*cast.target());
	const uint index = cast.level < ARRAYSIZE(kStrength) ? cast.level : 0;
	uint8 encoded = 0;
	if (!target.applyStrengthChange(kStrength[index], kException[index], encoded)) {
		cast.work.say(&target, EffectWork::text("effects.unaffected"));
		return;
	}
	cast.work.addEffect(target, kFxEnlarge, cast.duration(), encoded, false, false,
		false, EffectWork::isName(kFxEnlarge));
	target.recalcAbility(0);
	target.recalcCombatStats();
}

// 13
void reduce(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	if (cast.work.save(target, Data::Spells::SVS_SPELL)
			|| !cast.work.removeEffect(target, kFxEnlarge))
		return;
	target.recalcAbility(0);
	target.recalcCombatStats();
	cast.work.say(&target, EffectWork::text("effects.reduced"));
}

// 14
void friends(Cast &cast) {
	cast.resolve(EffectWork::isName(kFxFriends), true, (uint8)rollDice(2, 4));
	asSecret(cast.caster()).recalcAbility(5);
}

// 15
void magicMissile(Cast &cast) {
	const int missiles = (cast.level + 1) / 2;
	cast.resolveDamage(missiles + rollDice(missiles, 4), kMagic, (uint8)missiles);
}

// 20
void shockingGrasp(Cast &cast) {
	cast.resolveDamage(rollDice(1, 8) + cast.level, kLightning, 1);
}

// 21: 4d4 levels of creatures fall asleep.
void sleep(Cast &cast) {
	static const int kCosts[] = { 1, 1, 2, 4, 6 };
	int budget = rollDice(4, 4);
	Common::Array<PlayerCharacter *> sleepers;
	for (PlayerCharacter *target : cast.targets) {
		const SecretCharacter &creature = asSecret(*target);
		int cost = 20;
		if (creature.highestLevel < ARRAYSIZE(kCosts))
			cost = kCosts[creature.highestLevel];
		else if (creature.highestLevel == 5 && creature.recordRace() == 0)
			cost = 10;
		if (creature.healthStatus == Data::S_ANIMATED || cost > budget
				|| EffectWork::hasEffect(*target, kFxAsleep))
			continue;
		budget -= cost;
		sleepers.push_back(target);
	}
	cast.targets = sleepers;
	cast.work.globals().multiTarget = true;
	cast.resolve(EffectWork::text("effects.fallsasleep"));
}

// 23, 49, 94: harder to resist for a few.
void hold(Cast &cast) {
	int modifier = 0;
	if (cast.targets.size() == 1)
		modifier = cast.id == kSpellHoldPersonCleric ? -2 : -3;
	else if (cast.targets.size() == 2)
		modifier = -1;
	applyWithSaves(cast, modifier, EffectWork::isName(kFxParalyzed));
}

// 26
void slowPoison(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	if (!EffectWork::hasEffect(target, kFxPoisoned))
		return;
	target.hitPoints.current = MAX<uint8>(target.hitPoints.current, 1);
	target.healthStatus = Data::S_OKAY;
	target.enabled = true;
	cast.resolve(EffectWork::text("effects.affected"), true, 255);
	target.addEffect(kFxSlowPoisonHit, 10, 255, true);
}

// 27: as many snakes as the caster's hit points can master.
void snakeCharm(Cast &cast) {
	int budget = cast.caster().hitPoints.current;
	cast.targets.clear();
	for (PlayerCharacter *creature : EffectWork::creatures()) {
		if (!creature || !creature->enabled || creature->hitPoints.current > budget
				|| !(asSecret(*creature).creatureTypeFlags & kCreatureSnake)
				|| EffectWork::hasEffect(*creature, kFxSnakeCharm))
			continue;
		budget -= creature->hitPoints.current;
		cast.targets.push_back(creature);
	}
	cast.resolve(EffectWork::isName(kFxCharm));
}

// 28
void spiritualHammer(Cast &cast) {
	cast.resolve(Common::String(), true);
	cast.work.callHandler(kFxSpiritualHammer, *cast.target());
}

// 31
void knock(Cast &cast) {
	cast.work.say(cast.target(), EffectWork::text("effects.knock"));
}

// 32
void mirrorImage(Cast &cast) {
	cast.resolve(EffectWork::isName(kFxMirrorImage), false,
		(uint8)(rollDice(1, 4) * 16 | (cast.level & 0x0F)));
}

/** Lay a cloud on the target cell, for a minute a level. */
void makeCloud(Cast &cast, Combat::CloudKind kind, uint8 effectId, const char *message) {
	CombatContext *ctx = EffectWork::fight();
	if (!ctx)
		return;
	PlayerCharacter &caster = cast.caster();
	const uint8 index = ctx->clouds.create(&caster, cast.cell, kind);
	caster.addEffect(effectId, cast.level, (uint8)(index << 4 | (cast.level & 0x0F)),
		true);
	if (cast.context.observer)
		cast.context.observer->onSpellMessage(&caster, EffectWork::text(message));

	Common::Array<PlayerCharacter *> inside;
	const Combat::CloudEffect *cloud = ctx->clouds.find(&caster, index, kind);
	if (!cloud)
		return;
	for (int i = 0; i < Combat::CloudEffectManager::cellCount(kind); ++i) {
		TilePos pos;
		Combat::CloudEffectManager::getCellPos(*cloud, i, pos);
		const uint8 occupant = isValidTilePos(pos) ? ctx->table.getOccupant(pos) : 0;
		PlayerCharacter *ch = occupant ? ctx->table.getCharacter(occupant - 1) : nullptr;
		bool known = !ch;
		for (uint j = 0; j < inside.size() && !known; ++j)
			known = inside[j] == ch;
		if (!known)
			inside.push_back(ch);
	}
	for (PlayerCharacter *ch : inside)
		cast.context.effectSystem->getHandler()->checkCloudEffect(*ch, cast.work.bridge());
}

// 34
void stinkingCloud(Cast &cast) {
	makeCloud(cast, Combat::kCloudStinking, kFxStinkingCloud, "effects.cloud");
}

// 91
void cloudkill(Cast &cast) {
	cast.work.globals().multiTarget = true;
	makeCloud(cast, Combat::kCloudKill, kFxCloudkill, "effects.poisoncloud");
}

// 35: more for a fighter than for a thief or a mage.
void strength(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	int roll = 0;
	if (target.effectiveLevel(Data::C_MAGICUSER))
		roll = rollDice(1, 4);
	if (target.effectiveLevel(Data::C_CLERIC) || target.effectiveLevel(Data::C_THIEF))
		roll = rollDice(1, 6);
	const bool fighter = target.effectiveLevel(Data::C_FIGHTER) != 0;
	if (fighter)
		roll = rollDice(1, 8);
	int str = target.abilities.strength.current + roll;
	int exceptional = 0;
	if (str > 18) {
		if (fighter || target.effectiveLevel(Data::C_RANGER))
			exceptional = MIN(target.abilities.strException.current + (str - 18) * 10, 100);
		str = 18;
	}
	uint8 encoded = 0;
	if (!target.applyStrengthChange((uint8)str, (uint8)exceptional, encoded))
		return;
	target.addEffect(kFxStrength, cast.duration(), (uint8)(roll + 100), true);
	target.recalcAbility(0);
	target.recalcCombatStats();
}

// 36, 90
void heal(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	if (cast.work.removeDiseases(target))
		cast.work.say(&target, EffectWork::text("effects.cured"));
	if (cast.work.removeEffect(target, kFxBlind))
		cast.work.say(&target, EffectWork::text("effects.notblind"));
	if (cast.work.removeEffect(target, kFxFeebleminded)) {
		cast.work.say(&target, EffectWork::text("effects.regainsintellect"));
		target.recalcAbility(1);
		target.recalcAbility(2);
	}
	const int wounds = target.hitPoints.max - target.hitPoints.current;
	healQuietly(cast, target, MAX(wounds - rollDice(1, 4), 0));
}

// 37
void cureBlindness(Cast &cast) {
	if (cast.work.removeEffect(*cast.target(), kFxBlind))
		cast.work.say(cast.target(), EffectWork::text("effects.cansee"));
}

// 39
void cureDisease(Cast &cast) {
	cast.work.removeDiseases(*cast.target());
}

// 40
void causeDisease(Cast &cast) {
	cast.resolve(EffectWork::isName(kFxDiseased), true);
}

uint8 cloudEffectId(Combat::CloudKind kind) {
	return kind == Combat::kCloudKill ? kFxCloudkill
		: kind == Combat::kCloudDelayedBlast ? kFxDelayedBlast : kFxStinkingCloud;
}

/** The clouds on the target cell and around it, each tried once. */
void dispelClouds(Cast &cast) {
	CombatContext *ctx = EffectWork::fight();
	if (!ctx)
		return;
	struct Found {
		PlayerCharacter *owner;
		uint8 index;
		Combat::CloudKind kind;
	};
	Common::Array<Found> found;
	for (const Combat::CloudEffect &cloud : ctx->clouds.clouds()) {
		bool nearby = false;
		for (int dir = 0; dir <= DIR_NONE && !nearby; ++dir) {
			const TilePos pos((uint8)(cast.cell.col + kDirDeltaX[dir]),
				(uint8)(cast.cell.row + kDirDeltaY[dir]));
			nearby = isValidTilePos(pos) && ctx->clouds.covers(cloud, pos);
		}
		if (nearby)
			found.push_back(Found{ cloud.owner, cloud.cloudIndex, cloud.kind });
	}
	for (const Found &cloud : found) {
		if (!cloud.owner || rollDice(1, 100) > dispelChance(cast.level,
				asSecret(*cloud.owner).effectiveLevel(Data::C_MAGICUSER)))
			continue;
		// The cloud goes with its owner's effect.
		Effect *source = nullptr;
		for (Effect &effect : cloud.owner->getEffects()->effects()) {
			if (effect.id == cloudEffectId(cloud.kind) && effect.power >> 4 == cloud.index)
				source = &effect;
		}
		if (source)
			cast.work.removeEffect(*cloud.owner, source->id, source);
	}
}

// 41, 46
void dispelMagic(Cast &cast) {
	cast.work.globals().multiTarget = true;
	for (PlayerCharacter *target : cast.targets) {
		Common::Array<Effect *> dispelled;
		for (Effect &effect : target->getEffects()->effects()) {
			if (effect.power != 255
					&& rollDice(1, 100) <= dispelChance(cast.level, effect.power & 0x0F))
				dispelled.push_back(&effect);
		}
		for (Effect *effect : dispelled) {
			// Removing one effect may have taken another with it.
			bool present = false;
			for (Effect &left : target->getEffects()->effects())
				present |= &left == effect;
			if (present)
				cast.work.removeEffect(*target, effect->id, effect);
		}
		if (!dispelled.empty())
			cast.work.say(target, EffectWork::text("effects.affected"));
	}
	dispelClouds(cast);
}

// 42
void prayer(Cast &cast) {
	const uint8 side = cast.caster().combatSide == Data::CS_ENEMY ? 0x10 : 0;
	cast.resolve(EffectWork::isName(kFxPrayer), false, side + cast.level);
}

// 43, 89
void removeCurse(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	if (cast.work.removeEffect(target, kFxBestowCurse)) {
		cast.work.say(&target, EffectWork::text("effects.uncursed"));
		return;
	}
	for (Data::Items::CharacterItem &item : target.inventory.items()) {
		if (!item.cursed)
			continue;
		item.cursed = 0;
		if (item.effect3 > 0x7F) {
			target.recalcAbilities();
			target.recalcCombatStats();
		}
		cast.work.say(&target, EffectWork::text("effects.itemuncursed"));
		return;
	}
}

// 44
void bestowCurse(Cast &cast) {
	cast.resolve(EffectWork::text("effects.beencursed"));
}

// 47, 64: in the open the fire reaches further.
void fireball(Cast &cast) {
	const int dice = cast.id == kSpellWandOfFireballs ? rollDice(1, 3) * 2 + 1
		: cast.level;
	CombatContext *ctx = EffectWork::fight();
	if (ctx && !ctx->map.isDungeon()) {
		cast.targets.clear();
		ctx->buildTargetListCore(cast.cell, 1, DIR_ANY, 2);
		for (const Combat::TargetEntry &entry : ctx->targetList.entries) {
			if (PlayerCharacter *ch = ctx->table.getCharacter(entry.idx))
				cast.targets.push_back(ch);
		}
	}
	cast.work.globals().multiTarget = true;
	cast.resolveDamage(rollDice(dice, 6), kFire, (uint8)dice);
}

/** Haste and Slow: who is under the other one only loses that. */
void changeSpeed(Cast &cast, Data::CombatSide side, uint8 opposite, uint8 effectId) {
	int budget = cast.level;
	Common::Array<PlayerCharacter *> changed;
	for (PlayerCharacter *target : cast.targets) {
		if (target->combatSide != side || budget <= 0)
			continue;
		--budget;
		if (!cast.work.removeEffect(*target, opposite))
			changed.push_back(target);
	}
	cast.targets = changed;
	cast.work.globals().multiTarget = true;
	cast.resolve(EffectWork::isName(effectId));
	for (PlayerCharacter *target : changed)
		cast.work.triggerSet(Data::Effects::ES_COMBAT_RATE_MODIFIER, *target);
}

// 48
void haste(Cast &cast) {
	changeSpeed(cast, cast.caster().combatSide, kFxSlow, kFxHaste);
}

// 55
void slow(Cast &cast) {
	changeSpeed(cast, otherSide(cast.caster().combatSide), kFxHaste, kFxSlow);
}

/** A bolt of lightning: what stands on a cell is hit, half on a save. */
class Bolt {
public:
	Bolt(Cast &cast, CombatContext &ctx, uint8 element)
		: _cast(cast), _ctx(ctx), _element(element) {
	}

	void strike(TilePos cell, uint8 skippedOccupant, int damage) {
		const uint8 occupant = _ctx.table.getOccupant(cell);
		PlayerCharacter *ch = occupant && occupant != skippedOccupant
			? _ctx.table.getCharacter(occupant - 1) : nullptr;
		if (ch)
			_cast.work.inflict(*ch, damage, _element, 2,
				_cast.work.save(*ch, Data::Spells::SVS_SPELL));
	}

	/**
	 * LightningPath: go on from the target cell, away from the caster, for reach
	 * cells. A wall indoors turns the bolt back; the first time that costs
	 * a bolt cast from close by four cells more.
	 */
	void run(int reach, int damage, bool longFirstBounce) {
		const TilePos source = _ctx.table.getCharacterPos(&_cast.caster());
		TilePos from = _cast.cell;
		if (source == from)
			return;
		CombatGlobals &g = _cast.work.globals();
		g.multiTarget = true;
		uint8 lastHit = _ctx.table.getOccupant(from);
		int budget = reach * 2;
		int direction = 1;
		bool insideWall = false;
		while (budget > 0) {
			FieldPath path;
			path.start = from;
			path.endCol = (int16)(from.col + (from.col - source.col) * direction * budget);
			path.endRow = (int16)(from.row + (from.row - source.row) * direction * budget);
			initBresenham(path);
			if (path.endCol == from.col && path.endRow == from.row)
				break;

			bool bounced = false;
			while (!bounced && path.moveCost < budget && stepBresenham(path)) {
				const TilePos cell = path.current;
				if (!isValidTilePos(cell) || _ctx.map.getRawTile(cell) == 0) {
					budget = 0;
					break;
				}
				const bool wall = isWall(cell);
				bounced = wall && !insideWall && _ctx.map.isDungeon();
				insideWall = wall && (insideWall || bounced);
				const uint8 occupant = _ctx.table.getOccupant(cell);
				if (occupant && occupant != lastHit)
					strike(cell, lastHit, damage);
				lastHit = occupant;
			}
			budget -= path.moveCost;
			if (!bounced)
				break;
			from = path.current;
			if (longFirstBounce && lineCost(from, source) <= 8)
				budget -= 8;
			longFirstBounce = false;
			direction = -direction;
			lastHit = 0;
		}
		g.multiTarget = false;
		g.behaviorFlags = 0;
	}

private:
	bool isWall(TilePos cell) const {
		const Combat::TilePropertyProvider *tiles = _ctx.map.getTilePropertyProvider();
		return tiles && tiles->isImpassable(_ctx.map.getRawTile(cell));
	}

	static int lineCost(TilePos from, TilePos to) {
		FieldPath path;
		path.start = from;
		path.endCol = to.col;
		path.endRow = to.row;
		initBresenham(path);
		while (stepBresenham(path)) {
		}
		return path.moveCost;
	}

	Cast &_cast;
	CombatContext &_ctx;
	const uint8 _element;
};

// 51
void lightningBolt(Cast &cast) {
	CombatContext *ctx = EffectWork::fight();
	if (!ctx)
		return;
	const int damage = rollDice(cast.level, 6);
	Bolt bolt(cast, *ctx, kLightning);
	bolt.strike(cast.cell, 0, damage);
	bolt.run(7, damage, true);
}

// 60
void javelinOfLightning(Cast &cast) {
	CombatContext *ctx = EffectWork::fight();
	if (!ctx)
		return;
	Bolt bolt(cast, *ctx, CombatGlobals::DMG_ELECTRICITY);
	bolt.strike(cast.cell, 0, rollDice(1, 6) + 20);
	bolt.run(3, 20, false);
}

// 56
void harm(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	cast.work.addEffect(target, kFxDiseased, 0, 0, false, false, false,
		EffectWork::isName(kFxDiseased));
	cast.work.inflict(target, target.hitPoints.current - rollDice(1, 4), kMagic, 0,
		false);
}

// 57
void potionOfSpeed(Cast &cast) {
	if (!cast.work.removeEffect(*cast.target(), kFxSlow))
		cast.resolve(EffectWork::isName(kFxHaste));
}

// 59
void giantStrength(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	uint8 encoded = 0;
	if (target.applyStrengthChange(21, 0, encoded))
		cast.work.say(&target, EffectWork::text("effects.gainsstrength"));
	target.addEffect(kFxGiantStrength, cast.duration(), encoded, true);
	target.recalcAbility(0);
	target.recalcCombatStats();
}

// 62, 99
void potionOfHealing(Cast &cast) {
	healQuietly(cast, *cast.target(), rollDice(2, 4) + 2);
}

// 63
void youth(Cast &cast) {
	PlayerCharacter &caster = cast.caster();
	const int age = caster.age - (rollDice(1, 4) + 1);
	caster.age = (uint16)MAX(age, 18);
	cast.work.say(&caster,
		EffectWork::text(age < 18 ? "effects.youngest" : "effects.younger"));
}

// 67
void neutralizePoison(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	if (target.healthStatus == Data::S_ANIMATED)
		return;
	if (!EffectWork::hasEffect(target, kFxPoisoned)) {
		cast.work.say(&target, EffectWork::text("effects.unaffected"));
		return;
	}
	target.hitPoints.current = MAX<uint8>(target.hitPoints.current, 1);
	cast.work.removeEffect(target, kFxPoisoned);
	cast.work.removeEffect(target, kFxSlowPoisonEnd);
	cast.work.removeEffect(target, kFxSlowPoisonHit);
	target.enabled = true;
	target.healthStatus = Data::S_OKAY;
	cast.work.say(&target, EffectWork::text("effects.unpoisoned"));
}

// 68: the caster strikes with poison.
void poison(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	CombatGlobals &g = cast.work.globals();
	if (!cast.caster().combatState)
		return;
	cast.caster().combatState->target = &target;
	g.pendingEffectId = kFxPoisonAttack;
	cast.work.triggerSet(Data::Effects::ES_APPLY_WITH_MESSAGE_GUARDS, target);
	const bool passes = g.pendingEffectId == kFxPoisonAttack;
	g.pendingEffectId = 0;
	if (passes)
		cast.work.callHandler(kFxPoisonAttack, cast.caster());
}

// 70
void sticksToSnakes(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	if (target.highestLevel >= 6) {
		cast.work.say(&target, EffectWork::text("effects.smashesflat"));
		return;
	}
	cast.work.say(&cast.caster(), EffectWork::text("effects.turnssticks"));
	cast.resolve(Common::String());
	if (Effect *snakes = target.getEffects()->findEffectById(kFxSticksToSnakes))
		cast.work.callHandler(kFxSticksToSnakes, target, snakes);
}

// 73
void dispelEvil(Cast &cast) {
	cast.work.globals().behaviorFlags = kDeath;
	cast.work.addEffect(cast.caster(), kFxDispelEvil, cast.duration(), 0, false, false,
		false, Common::String());
	cast.resolve(EffectWork::text("effects.affected"));
}

// 75: costs a point of Constitution; elves cannot be raised.
void raiseDead(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	if ((target.healthStatus != Data::S_DEAD && target.healthStatus != Data::S_ANIMATED)
			|| target.abilities.constitution.base == 0 || target.race == Data::R_ELF)
		return;
	cast.work.removeEffect(target, kFxPoisoned);
	target.healthStatus = Data::S_OKAY;
	target.enabled = true;
	--target.abilities.constitution.base;
	target.recalcAbility(4);
	target.hitPoints.current = 1;
	cast.work.say(&target, EffectWork::text("effects.raised"));
}

// 76
void slayLiving(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	if (!passesGuards(cast, target)
			|| (asSecret(target).targetFlags & kTargetDeathImmune)) {
		cast.work.say(&target, EffectWork::text("effects.unaffected"));
	} else if (!cast.work.save(target, Data::Spells::SVS_SPELL)) {
		cast.work.kill(target, Data::S_DEAD, EffectWork::text("effects.slain"));
	} else {
		cast.work.globals().damageDice = 2;
		cast.work.inflict(target, rollDice(2, 8) + 1, kMagic, 0, false);
	}
	cast.work.globals().behaviorFlags = 0;
}

// 79
void faerieFire(Cast &cast) {
	applyWithSaves(cast, 0, EffectWork::isName(cast.entry().effectId));
}

// 81
void charmMonsters(Cast &cast) {
	applyWithSaves(cast, 0, EffectWork::isName(kFxCharm), true);
	for (PlayerCharacter *target : cast.targets) {
		if (Effect *charm = target->getEffects()->findEffectById(kFxCharm))
			cast.work.callHandler(kFxCharm, *target, charm);
	}
}

// 82
void confusion(Cast &cast) {
	const uint count = MIN<uint>(cast.targets.size(), rollDice(2, 8));
	for (uint i = 0; i < count; ++i) {
		PlayerCharacter &target = *cast.targets[i];
		cast.work.addEffect(target, kFxConfusion, cast.duration(), 0, false, true,
			cast.work.save(target, Data::Spells::SVS_SPELL),
			EffectWork::isName(kFxConfusion));
	}
}

// 83
void dimensionDoor(Cast &cast) {
	CombatContext *ctx = EffectWork::fight();
	PlayerCharacter &caster = cast.caster();
	if (!ctx || !EffectWork::fitsAt(caster, cast.cell))
		return;
	const int index = ctx->table.findIndex(&caster);
	ctx->table.setPosition(index, cast.cell);
	ctx->table.rebuildOccupancy();
	if (cast.work.bridge())
		cast.work.bridge()->requestRefresh(
			Data::Effects::EffectHostBridge::RF_VIEWPORT);
	cast.work.say(&caster, EffectWork::text("effects.teleports"));
}

/** Who stands in the cone from the caster through the target cell. */
void aimCone(Cast &cast, uint8 rays, uint8 length) {
	CombatContext *ctx = EffectWork::fight();
	cast.targets.clear();
	if (ctx)
		cast.targets = EffectWork::coneTargets(
			ctx->table.getCharacterPos(&cast.caster()), cast.cell, rays, length,
			&cast.caster());
}

// 84
void fear(Cast &cast) {
	aimCone(cast, 3, 6);
	for (PlayerCharacter *target : cast.targets) {
		if (cast.work.addEffect(*target, kFxFear, cast.duration(), 0, true, true,
				cast.work.save(*target, Data::Spells::SVS_SPELL),
				EffectWork::text("effects.flees")))
			EffectWork::panic(*target);
	}
}

/** The flames of a Fire Shield: whether they are hot; false to give up. */
bool chooseFlames(Cast &cast, bool &hot) {
	Spells::ISpellCastObserver *observer = cast.context.observer;
	if (cast.context.aiControl || !observer) {
		hot = rollDice(1, 10) > 5;
		return true;
	}
	Common::StringArray flames;
	flames.push_back(EffectWork::text("effects.hot"));
	flames.push_back(EffectWork::text("effects.cold"));
	Common::StringArray answers;
	answers.push_back(EffectWork::text("effects.yes"));
	answers.push_back(EffectWork::text("effects.no"));
	while (!::Engine::shouldQuit()) {
		const int choice = observer->onSpellOption(
			EffectWork::text("effects.flametype"), flames);
		if (choice >= 0) {
			hot = choice == 0;
			return true;
		}
		if (observer->onSpellOption(EffectWork::text("combat.abortspell"), answers) == 0)
			return false;
	}
	return false;
}

// 85
void fireShield(Cast &cast) {
	bool hot = false;
	if (!chooseFlames(cast, hot))
		return;
	PlayerCharacter &caster = cast.caster();
	cast.work.addEffect(caster, hot ? kFxHotShield : kFxColdShield, cast.duration(), 0,
		false, false, false, EffectWork::text("effects.protected"));
	cast.work.addEffect(caster, kFxZapAttacker, cast.duration(), 0, false, false, false,
		Common::String());
}

// 86
void fumble(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	cast.work.globals().behaviorFlags = kDeath;
	const uint8 effectId = cast.work.save(target, Data::Spells::SVS_SPELL)
		? kFxSlow : kFxClumsy;
	cast.work.addEffect(target, effectId, cast.duration(), 0, false, false, false,
		effectId == kFxSlow ? EffectWork::isName(kFxSlow)
			: EffectWork::text("effects.clumsy"));
	if (EffectWork::hasEffect(target, effectId))
		cast.work.callHandler(effectId, target);
	cast.resolve(EffectWork::text("effects.clumsy"), true);
}

// 92
void coneOfCold(Cast &cast) {
	aimCone(cast, 2, (uint8)MAX((cast.level + 1) / 2, 1));
	cast.resolveDamage(cast.level + rollDice(cast.level, 4), kCold, cast.level);
}

/** How a class changes the save against Feeblemind; false if it is immune. */
bool feeblemindModifier(const SecretCharacter &ch, int &change) {
	switch (ch.classType) {
	case Data::C_CLERIC:
	case Data::C_CLERIC_FIGHTER:
	case Data::C_CLERIC_THIEF:
		change = -1;
		return true;
	case Data::C_RANGER:
		change = ch.highestLevel >= 9 ? 2 : ch.highestLevel == 8 ? 1 : 0;
		return true;
	case Data::C_PALADIN:
		change = ch.highestLevel >= 9 ? 4 : 0;
		return true;
	case Data::C_MAGICUSER:
	case Data::C_FIGHTER_MAGICUSER:
	case Data::C_FIGHTER_MAGICUSER_THIEF:
	case Data::C_MAGICUSER_THIEF:
		change = ch.race == Data::R_HUMAN ? 4 : 2;
		return true;
	case Data::C_CLERIC_FIGHTER_MAGICUSER:
	case Data::C_CLERIC_RANGER:
	case Data::C_CLERIC_MAGICUSER:
		change = 2;
		return true;
	default:
		return false;
	}
}

// 93
void feeblemind(Cast &cast) {
	SecretCharacter &target = asSecret(*cast.target());
	int change = 0;
	if (feeblemindModifier(target, change)) {
		// The number to reach goes up or down while the spell is resolved.
		const uint8 natural = target.savingThrows.vsSpell;
		target.savingThrows.vsSpell = (uint8)MAX(natural + change, 0);
		cast.resolve(Common::String());
		target.savingThrows.vsSpell = natural;
	}
	if (EffectWork::hasEffect(target, kFxFeebleminded))
		cast.work.callHandler(kFxFeebleminded, target);
	else
		cast.work.say(&target, EffectWork::text("effects.unaffected"));
}

int deathCost(const SecretCharacter &ch) {
	static const int kCosts[] = { 1, 2, 8, 8, 16, 16, 16, 20, 20 };
	if (ch.highestLevel >= ARRAYSIZE(kCosts))
		return 162;
	return ch.highestLevel == 6 && ch.hitPoints.max > 51 ? 20 : kCosts[ch.highestLevel];
}

// 110
void deathSpell(Cast &cast) {
	cast.work.globals().multiTarget = true;
	cast.work.globals().behaviorFlags = kDeath;
	int budget = rollDice(4, 20) * 2;
	for (PlayerCharacter *target : cast.targets) {
		const int cost = deathCost(asSecret(*target));
		if ((asSecret(*target).targetFlags & kTargetDeathImmune) || cost > budget)
			continue;
		budget -= cost;
		cast.work.kill(*target, Data::S_DEAD, EffectWork::text("effects.dropsdead"));
	}
	cast.work.globals().behaviorFlags = 0;
}

// 111
void disintegrate(Cast &cast) {
	slayOutright<Data::S_DEAD>(cast, "effects.disintegrates");
}

// 113
void stoneToFlesh(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	if (target.healthStatus != Data::S_STONED) {
		cast.work.say(&target, EffectWork::text("effects.notstoned"));
		return;
	}
	cast.work.say(&target, EffectWork::text("effects.nostatue"));
	if (!cast.context.effectSystem->getHandler()->reviveCreature(target, 1,
			cast.work.bridge())) {
		// No room on the field: it is well again after the fight.
		target.healthStatus = Data::S_OKAY;
		target.hitPoints.current = 1;
	}
}

// 114
void fleshToStone(Cast &cast) {
	slayOutright<Data::S_STONED>(cast, "effects.stoned");
}

// 115
void delayedBlastFireball(Cast &cast) {
	CombatContext *ctx = EffectWork::fight();
	uint delay = 0;
	if (!cast.context.aiControl && cast.context.observer)
		delay = cast.context.observer->onSpellNumber(
			EffectWork::text("effects.blastdelay"), kMaxBlastDelay);
	delay = (delay + 5) / 10;
	cast.work.globals().multiTarget = true;
	if (delay == 0 || !ctx) {
		cast.resolveDamage(cast.level + rollDice(cast.level, 6), kFire, cast.level);
		return;
	}
	PlayerCharacter &caster = cast.caster();
	const uint8 index = ctx->clouds.create(&caster, cast.cell,
		Combat::kCloudDelayedBlast);
	caster.addEffect(kFxDelayedBlast, (uint16)delay,
		(uint8)(index << 4 | (cast.level & 0x0F)), true);
	if (cast.context.observer)
		cast.context.observer->onSpellMessage(&caster,
			EffectWork::text("effects.setsblast"));
}

// 116
void massInvisibility(Cast &cast) {
	keepSide(cast, cast.caster().combatSide, true);
	cast.resolve(EffectWork::isName(kFxInvisible));
}

// 117: the healthy are too strong for it.
void powerWordStun(Cast &cast) {
	PlayerCharacter &target = *cast.target();
	const int hp = target.hitPoints.current;
	const int dice = hp <= 30 ? 4 : hp <= 60 ? 2 : hp <= 90 ? 1 : 0;
	if (dice == 0) {
		cast.work.say(&target, EffectWork::text("effects.unaffected"));
		return;
	}
	cast.work.addEffect(target, kFxStunned, (uint16)rollDice(dice, 4), cast.level,
		false, false, false, EffectWork::isName(kFxStunned));
}

// InitSpellFns, by spell number.
const SpellFunction kSpells[] = {
	nullptr,
	bless, curse, cureWounds<1, 8, 0>, diceDamage<1, 8, 0, kMagic>, affected, // 1
	protect, protect, namedEffect<10>, burningHands, charmPerson, // 6
	affected, enlarge, reduce, friends, magicMissile, // 11
	protect, protect, affected, namedEffect<17>, shockingGrasp, // 16
	sleep, affected, hold, namedEffect<20>, namedEffect<kFxSilence>, // 21
	slowPoison, snakeCharm, spiritualHammer, affected, namedEffect<kFxInvisible>, // 26
	knock, mirrorImage, namedEffect<29>, stinkingCloud, strength, // 31
	heal, cureBlindness, namedEffect<kFxBlind>, cureDisease, causeDisease, // 36
	dispelMagic, prayer, removeCurse, bestowCurse, namedEffect<37>, // 41
	dispelMagic, fireball, haste, hold, namedEffect<kFxInvisible>, // 46
	lightningBolt, protect, protect, protect, slow, // 51
	harm, potionOfSpeed, cureWounds<2, 8, 1>, giantStrength, javelinOfLightning, // 56
	namedEffect<kFxParalyzed>, potionOfHealing, youth, fireball, // 61
	diceDamage<2, 4, 2, kMagic>, diceDamage<2, 8, 1, kMagic>, // 65
	neutralizePoison, poison, protect, sticksToSnakes, // 67
	cureWounds<3, 8, 3>, diceDamage<3, 8, 3, kMagic>, dispelEvil, // 71
	diceDamage<6, 8, 0, kFire>, raiseDead, // 74
	slayLiving, affected, noSpell, faerieFire, namedEffect<kFxInvisible>, // 76
	charmMonsters, confusion, dimensionDoor, fear, fireShield, // 81
	fumble, diceDamage<3, 10, 0, kCold>, protect, removeCurse, heal, // 86
	cloudkill, coneOfCold, feeblemind, hold, protect, // 91
	charmPersonOrMammal, quietEffect, cureWounds<1, 8, 0>, potionOfHealing, quietEffect, // 96
	noSpell, noSpell, noSpell, noSpell, noSpell, // 101
	noSpell, noSpell, noSpell, noSpell, deathSpell, // 106
	disintegrate, protect, stoneToFlesh, fleshToStone, delayedBlastFireball, // 111
	massInvisibility, powerWordStun // 116
};

/** Spells that work without a target in their list. */
bool worksWithoutTarget(uint8 spellId) {
	const SpellFunction function = kSpells[spellId];
	return function == snakeCharm || function == stinkingCloud || function == cloudkill
		|| function == dispelMagic || function == fireball || function == lightningBolt
		|| function == javelinOfLightning || function == dimensionDoor
		|| function == fear || function == coneOfCold || function == delayedBlastFireball
		|| function == youth;
}

/** Runs the routine of the spell's number. */
class SecretSpellHandler : public Spells::ISpellHandler {
public:
	Spells::SpellCastResult execute(const Spells::SpellContext &context,
			const Spells::SpellDefinition &definition,
			const Spells::TargetSelection &targets) const override {
		const uint id = (uint)definition.id;
		if (!context.caster || !context.effectSystem || !definition.entry)
			return Spells::SpellCastResult(Spells::CAST_ERROR);
		if (id == 0 || id > kSpellCount) {
			debug(1, "Silver Blades: spell %u is not handled", id);
			return Spells::SpellCastResult(Spells::CAST_NO_HANDLER);
		}

		Cast cast(context, definition, targets);
		CombatGlobals &g = cast.work.globals();
		g.attacker = context.caster;
		if (cast.targets.empty() && !context.inCombat)
			cast.targets.push_back(context.caster);
		if (!cast.targets.empty() || worksWithoutTarget(cast.id))
			kSpells[id](cast);
		g.behaviorFlags = 0;
		return Spells::SpellCastResult(Spells::CAST_OK);
	}
};

} // namespace

uint16 SecretSpellRules::duration(uint8 spellId, uint8 casterLevel,
		bool inCombat) const {
	(void)inCombat;
	switch (spellId) {
	case kSpellSlowPoison:
		return 3780;
	case kSpellCauseDisease:
		return (uint16)(rollDice(1, 6) * 10);
	case kSpellPotionOfSpeed:
	case kSpellWandOfParalyzation:
		return (uint16)rollDice(5, 4);
	case kSpellGiantStrength:
		return (uint16)(rollDice(1, 4) * 10 + 40);
	default:
		break;
	}
	const Data::Spells::SpellEntry *entry = findEntry(spellId);
	return entry ? (uint16)(entry->fixedDuration + entry->perLvlDuration * casterLevel) : 0;
}

uint8 SecretSpellRules::castingLevel(const Data::PlayerCharacter *caster,
		uint8 spellId, bool fromMagicItem) const {
	const Data::Spells::SpellEntry *entry = findEntry(spellId);
	if (!entry || !caster)
		return 0;
	const bool itemSpell = entry->spellClass == Data::Spells::SC_ITEM;
	const SecretCharacter &ch = asSecret(*const_cast<Data::PlayerCharacter *>(caster));
	if ((fromMagicItem && !itemSpell) || (ch.levels.levels[Data::C_CLERIC] == 0
			&& ch.levels.levels[Data::C_MAGICUSER] == 0
			&& ch.levels.levels[Data::C_RANGER] < 8))
		return 6;

	const int ranger = ch.effectiveLevel(Data::C_RANGER);
	switch (entry->spellClass) {
	case Data::Spells::SC_CLERIC:
		return MAX(ch.effectiveLevel(Data::C_CLERIC), ch.effectiveLevel(Data::C_PALADIN));
	case Data::Spells::SC_DRUID:
		return (uint8)MAX(ranger - 7, 0);
	case Data::Spells::SC_MAGICUSER:
		return (uint8)MAX<int>(ch.effectiveLevel(Data::C_MAGICUSER), ranger - 8);
	default:
		return 12;
	}
}

uint8 SecretSpellRules::range(uint8 spellId, uint8 casterLevel,
		bool fromMagicItem) const {
	const Data::Spells::SpellEntry *entry = findEntry(spellId);
	if (!entry)
		return 0;
	const int perLevel = fromMagicItem ? entry->perLvlRange / 4 * 6
		: entry->perLvlRange * casterLevel / 4;
	const uint8 cells = (uint8)(entry->fixedRange + perLevel);
	// 255 marks a touch that needs an attack roll.
	return (cells == 0 && entry->areaOfEffect != 0) || cells == 0xFF ? 1 : cells;
}

void SecretSpellRules::setupSpells(Spells::SpellRegistry &registry) const {
	static_assert(ARRAYSIZE(kSpells) == kSpellCount + 1,
		"every spell has a routine");
	static SecretSpellHandler handler;
	for (uint id = 1; id <= kSpellCount; ++id)
		registry.setSpellHandler((Data::Spells::Spells)id, &handler);
}

const SecretSpellRules &SecretSpellRules::instance() {
	static SecretSpellRules rules;
	return rules;
}

} // namespace Secret
} // namespace Goldbox
