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

#include "goldbox/secret/secret_effects.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/core/direction.h"
#include "goldbox/core/field_path.h"
#include "goldbox/data/damage_system.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/rules/saving_throw.h"
#include "goldbox/engine.h"
#include "goldbox/runtime/effect_host_bridge.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/spells/spell_duration.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using namespace Goldbox::Data::Effects;
using Goldbox::Combat::CombatContext;
using Goldbox::Combat::CombatGlobals;
using Goldbox::Data::PlayerCharacter;

namespace {

const int kFieldCols = 50;
const int kFieldRows = 25;

TilePos fieldCell(int col, int row) {
	return TilePos((uint8)CLIP(col, 0, kFieldCols - 1),
		(uint8)CLIP(row, 0, kFieldRows - 1));
}

FieldPath linePath(TilePos from, TilePos to) {
	FieldPath path;
	path.start = from;
	path.endCol = to.col;
	path.endRow = to.row;
	initBresenham(path);
	return path;
}

/** Add who stands on the line, once each. */
void collectOnLine(CombatContext &ctx, TilePos from, TilePos to,
		const PlayerCharacter *exclude, Common::Array<PlayerCharacter *> &found) {
	FieldPath path = linePath(from, to);
	while (stepBresenham(path)) {
		const uint8 occupant = ctx.table.getOccupant(path.current);
		if (occupant == 0)
			continue;
		PlayerCharacter *ch = ctx.table.getCharacter(occupant - 1);
		bool known = !ch || ch == exclude;
		for (uint i = 0; i < found.size() && !known; ++i)
			known = found[i] == ch;
		if (!known)
			found.push_back(ch);
	}
}

} // namespace

SecretCharacter &asSecret(PlayerCharacter &ch) {
	return static_cast<SecretCharacter &>(ch);
}

int rollDice(int dice, int sides) {
	return VmInterface::rollDice(dice, sides);
}

EffectWork::EffectWork(const EffectHandlerBase *handler, EffectHostBridge *bridge,
		CombatGlobals *combat)
	: _handler(handler), _bridge(bridge), _combat(combat) {
	CombatContext *ctx = fight();
	if (!_combat && ctx)
		_combat = &ctx->globals;
}

EffectWork::EffectWork(const EffectCall &call)
	: EffectWork(call.handler, call.bridge, call.combat) {
}

CombatContext *EffectWork::fight() {
	return VmInterface::getGameStatus() == GS_COMBAT
		? VmInterface::getCombatContext() : nullptr;
}

Common::String EffectWork::text(const char *key) {
	return VmInterface::getString(key);
}

Common::String EffectWork::isName(uint8 effectId) {
	return text("effects.is") + " " + VmInterface::getString(
		Common::String::format("spellbook.effects.%u", effectId));
}

void EffectWork::say(PlayerCharacter *ch, const Common::String &message) {
	if (_bridge && !message.empty())
		_bridge->postEffectMessage(ch, message, true);
}

bool EffectWork::hasEffect(const PlayerCharacter &ch, uint8 effectId) {
	const CharacterEffects *fx = const_cast<PlayerCharacter &>(ch).getEffects();
	return fx && fx->hasEffect(effectId);
}

bool EffectWork::removeEffect(PlayerCharacter &ch, uint8 effectId, Effect *node) {
	CharacterEffects *fx = ch.getEffects();
	if (!fx)
		return false;
	EffectSystem effects(const_cast<EffectHandlerBase *>(_handler), _bridge);
	return node ? effects.removeEffect(ch, *fx, *node)
		: effects.removeEffectById(ch, *fx, effectId);
}

bool EffectWork::removeDiseases(PlayerCharacter &ch) {
	static const uint8 kDiseases[] = {
		kFxNauseous, kFxDiseased, kFxDiseaseStrength, kFxDiseaseHitPoints
	};
	const bool locked = g_engine->isInSpellProcess();
	g_engine->setInSpellProcess(true);
	bool found = false;
	for (uint i = 0; i < ARRAYSIZE(kDiseases); ++i)
		found |= removeEffect(ch, kDiseases[i]);
	g_engine->setInSpellProcess(locked);
	if (found) {
		asSecret(ch).recalcAbility(0);
		asSecret(ch).recalcCombatStats();
	}
	return found;
}

bool EffectWork::addIfUnlocked(PlayerCharacter &ch, uint8 effectId, uint8 power,
		uint16 minutes) {
	if (g_engine->isInSpellProcess())
		return false;
	ch.addEffect(effectId, minutes, power, true);
	return true;
}

bool EffectWork::addEffect(PlayerCharacter &ch, uint8 effectId, uint16 minutes,
		uint8 power, bool onRemove, bool saveNegates, bool saved,
		const Common::String &message) {
	CharacterEffects *fx = ch.getEffects();
	if (!fx)
		return false;

	// The damage of a blow that also brings an effect stays as it is.
	CombatGlobals &g = globals();
	const uint8 damage = g.damage;
	g.damage = 0;
	g.pendingEffectId = effectId;
	if (resistsMagic(ch) && effectId != kFxCloudkill && effectId != kFxDragonFear)
		g.pendingEffectId = 0;
	triggerSet(ES_APPLY_WITH_MESSAGE_GUARDS, ch);
	const bool blocked = g.pendingEffectId == 0 || (saveNegates && saved);
	g.pendingEffectId = 0;
	g.damage = damage;
	if (blocked) {
		say(&ch, text("effects.unaffected"));
		return false;
	}

	if (Effect *present = fx->findEffectById(effectId)) {
		if (present->durationMin != 0 && minutes > present->durationMin)
			present->durationMin = minutes;
	} else {
		ch.addEffect(effectId, minutes, power, onRemove);
	}
	say(&ch, message);
	return true;
}

void EffectWork::callHandler(uint8 effectId, PlayerCharacter &ch, Effect *node,
		bool removed) {
	if (!_handler)
		return;
	Effect passing;
	passing.id = effectId;
	passing.durationMin = 0;
	passing.power = 0;
	passing.immediate = 0;
	Data::DamageSystem damage(_bridge);
	_handler->dispatch(effectId, EffectCall(removed ? EFF_REMOVE : EFF_ADD,
		node ? *node : passing, ch, &globals(), _bridge, &damage, _handler));
}

void EffectWork::triggerSet(EffectSet set, PlayerCharacter &ch) {
	CharacterEffects *fx = ch.getEffects();
	if (!fx || !_handler)
		return;
	EffectRuntime runtime(const_cast<EffectHandlerBase *>(_handler), _bridge);
	runtime.checkEffectSet(set, *fx, ch, &globals());
}

void EffectWork::nullify(uint8 effectId) {
	CombatGlobals &g = globals();
	if (effectId == 0 || g.pendingEffectId == effectId) {
		g.damage = 0;
		g.pendingEffectId = 0;
	}
}

bool EffectWork::save(PlayerCharacter &ch, Data::Spells::SaveVerseType type,
		int modifier) {
	return Data::Rules::checkSavingThrow(asSecret(ch), &globals(), _handler,
		_bridge, type, (int8)modifier);
}

void EffectWork::inflict(PlayerCharacter &ch, int damage, uint8 element,
		uint8 saveReduction, bool saved) {
	CombatGlobals &g = globals();
	g.behaviorFlags = element;
	g.damage = (uint8)CLIP(damage, 0, 255);
	if ((element & CombatGlobals::DMG_MAGIC) && resistsMagic(ch))
		g.damage = 0;
	triggerSet(ES_ON_DAMAGE_TAKEN, ch);
	if (!saved)
		triggerSet(ES_UNSAVED_DAMAGE, ch);
	else if (saveReduction == 1)
		g.damage = 0;
	else if (saveReduction == 2)
		g.damage /= 2;
	if (g.damage == 0 || !ch.enabled)
		return;

	// The spell is taken away here, so the damage does not look for one.
	const bool fighting = fight() && ch.combatState;
	uint8 spellId = 0;
	if (fighting) {
		spellId = ch.combatState->spellId;
		ch.combatState->spellId = 0;
	}
	const uint8 dealt = g.damage;
	Data::DamageSystem(_bridge).applyLegacy(ch, dealt, Data::DAMAGE_NORMAL, false,
		element);
	if (fighting && ch.combatState) {
		ch.combatState->canCast = false;
		if (spellId != 0)
			loseSpell(ch, spellId);
	}
}

void EffectWork::kill(PlayerCharacter &ch, uint8 status,
		const Common::String &message) {
	const bool berserk = hasEffect(ch, kFxBerserk) && (uint8)ch.npc == kNpcControlled;
	EffectSystem(const_cast<EffectHandlerBase *>(_handler), _bridge)
		.setStatus(ch, status, message);
	if (berserk)
		ch.combatSide = Data::CS_PARTY;
	countTeams();
}

void EffectWork::heal(PlayerCharacter &ch, uint8 amount) {
	// Without the byte overflow of a large amount.
	amount = (uint8)MIN<int>(amount, MAX(ch.hitPoints.max - ch.hitPoints.current, 0));
	if (ch.healHp(amount, true) && _bridge)
		_bridge->showHealResult(&ch);
}

Common::Array<PlayerCharacter *> EffectWork::creatures() {
	if (CombatContext *ctx = fight())
		return ctx->params.roster;
	Common::Array<PlayerCharacter *> list;
	if (Common::List<PlayerCharacter *> *party = VmInterface::getParty()) {
		for (PlayerCharacter *ch : *party) {
			if (ch)
				list.push_back(ch);
		}
	}
	return list;
}

uint8 EffectWork::distance(PlayerCharacter &from, PlayerCharacter &to) {
	CombatContext *ctx = fight();
	return ctx ? ctx->getTargetRange(&from, &to) : 0xFF;
}

PlayerCharacter *EffectWork::pickEnemy(PlayerCharacter &ch, uint8 spellId) {
	CombatContext *ctx = fight();
	if (!ctx || !ch.combatState)
		return nullptr;
	const uint8 level = Spells::getSpellCastingLevel(&ch, spellId, false);
	const uint8 range = Spells::computeSpellRange(spellId, level, false);
	if (!ctx->selectTargetForAction(&ch, range, false, true))
		return nullptr;
	PlayerCharacter *target = ch.combatState->target;
	return target && target->combatSide != ch.combatSide ? target : nullptr;
}

Common::Array<PlayerCharacter *> EffectWork::coneTargets(TilePos from, TilePos to,
		uint8 rays, uint8 length, const PlayerCharacter *exclude) {
	Common::Array<PlayerCharacter *> found;
	CombatContext *ctx = fight();
	if (!ctx || from == to)
		return found;

	// Repeat the steps of the aimed line until the ray is long enough.
	Common::Array<Direction> steps;
	FieldPath path = linePath(from, to);
	while (stepBresenham(path))
		steps.push_back(path.stepDirection);
	if (steps.empty())
		return found;
	int walked = path.moveCost;
	int col = to.col;
	int row = to.row;
	for (uint i = 0; walked < length * 2; ++i) {
		if (col <= 0 || col >= kFieldCols - 1 || row <= 0 || row >= kFieldRows - 1)
			break;
		const Direction step = steps[i % steps.size()];
		walked += (step & 1) ? 3 : 2;
		col += kDirDeltaX[step];
		row += kDirDeltaY[step];
	}

	TilePos end = fieldCell(col, row);
	uint16 range = 0xFF;
	TilePos blockedAt = end;
	if (!ctx->lineOfSightCheck(from, end, range, &blockedAt))
		end = blockedAt;
	if (end == from)
		return found;
	collectOnLine(*ctx, from, end, exclude, found);

	if (rays > 1) {
		Direction last = steps[0];
		path = linePath(from, end);
		while (stepBresenham(path))
			last = path.stepDirection;
		// The outer rays end beside the middle one, on the straight neighbours.
		const int turn = (last & 1) ? 1 : 2;
		const int right = (last + turn) & 7;
		const int left = (last - turn) & 7;
		collectOnLine(*ctx, from, fieldCell(end.col + kDirDeltaX[right],
			end.row + kDirDeltaY[right]), exclude, found);
		if (rays > 2)
			collectOnLine(*ctx, from, fieldCell(end.col + kDirDeltaX[left],
				end.row + kDirDeltaY[left]), exclude, found);
	}
	return found;
}

bool EffectWork::fitsAt(const PlayerCharacter &ch, TilePos pos) {
	CombatContext *ctx = fight();
	const Combat::TilePropertyProvider *tiles =
		ctx ? ctx->map.getTilePropertyProvider() : nullptr;
	if (!tiles)
		return false;
	const int own = ctx->table.findIndex(&ch) + 1;
	const uint8 size = ch.iconDimension & 7;
	for (uint8 slot = 0; slot < 4; ++slot) {
		Combat::FootprintOffsetPair offset;
		if (!CombatContext::getFootprintOffset(size ? size : 1, slot, offset))
			continue;
		const TilePos cell((uint8)(pos.col + offset.col), (uint8)(pos.row + offset.row));
		if (!isValidTilePos(cell) || ctx->map.getRawTile(cell) == 0
				|| tiles->isImpassable(ctx->map.getRawTile(cell)))
			return false;
		const uint8 occupant = ctx->table.getOccupant(cell);
		if (occupant != 0 && occupant != own)
			return false;
	}
	return true;
}

void EffectWork::panic(PlayerCharacter &ch) {
	takeControl(ch);
	if (ch.combatState) {
		ch.combatState->target = nullptr;
		ch.combatState->fleeing = true;
	}
}

void EffectWork::takeControl(PlayerCharacter &ch) {
	ch.ai_control = true;
	if ((uint8)ch.npc <= 0x7F)
		ch.npc = (int8)kNpcControlled;
}

void EffectWork::releaseControl(PlayerCharacter &ch) {
	if ((uint8)ch.npc == kNpcControlled) {
		ch.npc = 0;
		ch.ai_control = false;
	}
}

void EffectWork::countTeams() {
	if (CombatContext *ctx = fight())
		ctx->updateSideCount();
}

bool EffectWork::resistsMagic(PlayerCharacter &ch) {
	CombatGlobals &g = globals();
	const uint8 resistance = asSecret(ch).magicResistance;
	if (resistance == 0 || g.activeSpellId == 0 || !g.attacker)
		return false;
	const int level = Spells::getSpellCastingLevel(g.attacker, g.activeSpellId,
		g.usingItem);
	return rollDice(1, 100) <= resistance + (11 - level) * 5;
}

void EffectWork::loseSpell(PlayerCharacter &ch, uint8 spellId) {
	if (ch.enabled)
		say(&ch, text("combat.lostspell"));
	ch.removeMemorizedSpell(spellId);
	ch.resetCombatAction();
}

} // namespace Secret
} // namespace Goldbox
