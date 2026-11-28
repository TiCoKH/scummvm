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

#include "goldbox/curse/curse_console.h"
#include "common/fs.h"
#include "common/memstream.h"
#include "goldbox/curse/curse.h"
#include "goldbox/curse/curse_saves.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/data/curse_rules_provider.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::Data;
using namespace Goldbox::Data::Rules;
namespace Spells = Goldbox::Data::Spells;

namespace {

const char *const kBaseClasses[BASE_CLASS_NUM] = {
	"Cleric", "Druid", "Fighter", "Paladin", "Ranger", "Magic-User", "Thief", "Monk"
};
const char *const kRaces[7] = {
	"Dwarf", "Elf", "Gnome", "Half-Elf", "Halfling", "Half-Orc", "Human"
};

} // namespace

Console::Console() : Goldbox::Console() {
	registerCmd("tables", WRAP_METHOD(Console, cmdTables));
	registerCmd("checkchar", WRAP_METHOD(Console, cmdCheckChar));
	registerCmd("checksave", WRAP_METHOD(Console, cmdCheckSave));
}

bool Console::cmdCheckSave(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("checksave <slot letter>\n");
		return true;
	}
	CurseEngine *engine = static_cast<CurseEngine *>(g_engine);
	const char slot = (char)(argv[1][0] & ~0x20);
	const Common::String fileName = engine->saveFileName(slot);
	Common::FSNode node = findFile(engine->resolveSavePath(), fileName);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		debugPrintf("Cannot open %s\n", fileName.c_str());
		return true;
	}
	Common::Array<byte> original(in->size());
	in->read(original.data(), original.size());

	Common::String error;
	Common::Array<byte> built;
	if (!engine->loadGameSlotX86(slot, error) || !engine->buildGameFile(slot, built)) {
		debugPrintf("%s: %s\n", fileName.c_str(), error.c_str());
		return true;
	}
	int differences = 0;
	for (uint i = 0; i < original.size(); ++i) {
		const byte now = i < built.size() ? built[i] : 0;
		if (now != original[i]) {
			if (differences < 40)
				debugPrintf("0x%04X: %02X -> %02X\n", i, original[i], now);
			++differences;
		}
	}
	debugPrintf("%s: %u party members, %u bytes built, %d differ\n",
		fileName.c_str(), engine->getParty().size(), (uint)built.size(), differences);
	return true;
}

bool Console::cmdCheckChar(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("checkchar <file in the save folder, e.g. CHRDATA1.SAV>\n");
		return true;
	}
	Common::FSNode node(g_engine->resolveSavePath() / argv[1]);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		debugPrintf("Cannot open %s\n", argv[1]);
		return true;
	}
	Common::Array<byte> original(in->size());
	in->read(original.data(), original.size());
	Common::MemoryReadStream source(original.data(), original.size());
	CurseCharacter character;
	if (!character.loadFile(source)) {
		debugPrintf("%s is not a character record\n", argv[1]);
		return true;
	}
	Common::MemoryWriteStreamDynamic written(DisposeAfterUse::YES);
	character.save(written);
	int differences = 0;
	for (uint i = 0; i < original.size(); ++i) {
		const byte now = i < written.size() ? written.getData()[i] : 0;
		if (now != original[i]) {
			debugPrintf("0x%03X: %02X -> %02X\n", i, original[i], now);
			++differences;
		}
	}
	debugPrintf("%s: %s, %u bytes written, %d differ\n", argv[1],
		character.name.c_str(), (uint)written.size(), differences);
	return true;
}

bool Console::cmdTables(int argc, const char **argv) {
	const CurseRulesProvider *rules = &CurseRulesProvider::instance();
	const Common::String what = argc > 1 ? argv[1] : "";
	if (what == "spells")
		printSpells(*rules);
	else if (what == "thac0" || what == "xp" || what == "slots" || what == "saves"
			|| what == "thief" || what == "classes")
		printClasses(*rules, what);
	else if (what == "races" || what == "ages")
		printRaces(*rules, what);
	else
		debugPrintf("tables spells|thac0|xp|slots|saves|thief|classes|races|ages\n");
	return true;
}

void Console::printSpells(const CurseRulesProvider &rules) {
	debugPrintf("id  cls lv rng+/lv dur+/lv area tgt sv/type eff when time pri off min\n");
	const Common::Array<Spells::SpellEntry> &spells = rules.getSpellEntries();
	for (uint i = 1; i < spells.size(); ++i) {
		const Spells::SpellEntry &e = spells[i];
		debugPrintf("%3u %3d %2u %3u+%-3u %3u+%-3u %4u %3u %2u/%u %3u %4u %4u %3u %3u %3u\n",
			i, (int)e.spellClass, e.spellLevel,
			e.fixedRange, e.perLvlRange, e.fixedDuration, e.perLvlDuration,
			(uint)e.areaOfEffect, (uint)e.targetType, (uint)e.savingEffect,
			(uint)e.saveType, e.effectId, (uint)e.whenCast, e.castTime,
			e.priority, e.isOffensive, e.minAITargets);
	}
}

void Console::printClasses(const CurseRulesProvider &rules, const Common::String &what) {
	if (what == "thief") {
		debugPrintf("level  PP OL FT MS HS HN CW RL\n");
		for (uint8 l = 1; l <= CurseRulesProvider::kMaxLevel; ++l) {
			const ThiefSkills &t = rules.getThiefSkillsForLevel(l);
			debugPrintf("%5u ", l);
			for (int s = 0; s < THIEF_SKILL_COUNT; ++s)
				debugPrintf(" %2u", t.get((ThiefSkill)s));
			debugPrintf("\n");
		}
		return;
	}
	if (what == "classes") {
		debugPrintf("class alignments     min S  I  W  D  C Ch\n");
		const ClassAlignmentDef *align = rules.getAlignmentTable();
		for (uint8 c = 0; c < 17; ++c) {
			Common::String ids;
			for (uint8 i = 0; i < align[c].align_count; ++i)
				ids += Common::String::format("%u", align[c].align_ids[i]);
			const ClassMinStats &m = rules.getClassMinStats(c);
			debugPrintf("%5u %-13s %2u %2u %2u %2u %2u %2u\n", c, ids.c_str(),
				m.strength, m.intelligence, m.wisdom, m.dexterity,
				m.constitution, m.charisma);
		}
		debugPrintf("base       item gold hp   conCap\n");
		for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
			const DiceRoll &gold = rules.getInitGoldRoll(c);
			const DiceRoll &hp = rules.getHPRoll(c);
			debugPrintf("%-10s 0x%02x %ud%u  %ud%-2u %u\n", kBaseClasses[c],
				rules.classItemLimitBit(c), gold.diceNum, gold.diceSides,
				hp.diceNum, hp.diceSides, rules.constitutionBonusLevelCap(c));
		}
		debugPrintf("Con 3..25:");
		for (uint8 con = 3; con <= 25; ++con)
			debugPrintf(" %d", rules.conHPModifier(con));
		debugPrintf("\n");
		return;
	}
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		debugPrintf("%-10s", kBaseClasses[c]);
		if (what == "thac0") {
			for (uint8 l = 0; l <= CurseRulesProvider::kMaxLevel; ++l)
				debugPrintf(" %2d", rules.thac0AtLevel(c, l));
		} else if (what == "xp") {
			for (uint8 l = 1; l < CurseRulesProvider::kMaxLevel; ++l)
				debugPrintf(" %d", rules.xpForClassAtLevel(c, l));
		} else if (what == "slots") {
			for (uint8 row = 0; row < CurseRulesProvider::kMaxLevel - 1; ++row) {
				const SpellSlots &s = rules.getSpellSlotsForClassAtRow(c, row);
				debugPrintf(" %u%u%u%u%u", s.levels[0], s.levels[1], s.levels[2],
					s.levels[3], s.levels[4]);
			}
		} else if (what == "saves") {
			for (uint8 l = 1; l <= CurseRulesProvider::kMaxLevel; ++l) {
				const SavingThrows &st = rules.savingThrowsAt(c, l);
				debugPrintf(" %u/%u/%u/%u/%u", st.vsParalysis, st.vsPetrification,
					st.vsRodStaffWand, st.vsBreathWeapon, st.vsSpell);
			}
		}
		debugPrintf("\n");
	}
}

void Console::printRaces(const CurseRulesProvider &rules, const Common::String &what) {
	for (uint8 r = 1; r <= 7; ++r) {
		debugPrintf("%-9s", kRaces[r - 1]);
		if (what == "ages") {
			const AgeCategories &a = rules.getAgeCategoriesForRace(r);
			debugPrintf(" %u/%u/%u/%u/%u start", a.young, a.adult, a.middle,
				a.old, a.venitiar);
			for (uint8 c = 0; c < 7; ++c) {
				const AgeDefEntry &d = rules.getAgeDef(r, c);
				debugPrintf(" %u+%ud%u", d.base, d.dices, d.sides);
			}
		} else {
			const RaceStatMinMax &m = rules.getRaceStatMinMaxForRace(r);
			debugPrintf(" Str %u/%u-%u/%u(%u/%u) Int %u-%u Wis %u-%u Dex %u-%u Con %u-%u Cha %u-%u classes",
				m.strengthMinMale, m.strengthMinFemale, m.strengthMaxMale,
				m.strengthMaxFemale, m.extStrengthMaxMale, m.extStrengthMaxFemale,
				m.intelligenceMin, m.intelligenceMax, m.wisdomMin, m.wisdomMax,
				m.dexterityMin, m.dexterityMax, m.constitutionMin,
				m.constitutionMax, m.charismaMin, m.charismaMax);
			const RaceClassDef &rc = rules.getRaceClassTable()[r];
			for (uint8 i = 0; i < rc.class_count; ++i)
				debugPrintf(" %u", rc.class_ids[i]);
		}
		debugPrintf("\n");
	}
}

} // namespace Curse
} // namespace Goldbox
