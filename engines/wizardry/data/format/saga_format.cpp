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

#include "wizardry/data/format/saga_format.h"
#include "common/endian.h"

namespace Wizardry {

static int16 word(const byte *src, uint offset) {
	return READ_LE_INT16(src + offset);
}

void SagaFormat::load(const ScenarioFile &file, ScenarioData &data) const {
	data.clear();
	data.title = file.title();
	loadLevels(file, data);
	loadMonsters(file, data, _keptExperience);
	loadRewards(file, data);
	loadItems(file, data);
	loadCharacters(file, data);
	// The experience table is that of the original
	loadExperience(file, data);
}

void SagaFormat::loadLevels(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kFeatures = 800,          // six bytes each
		kEncounters = 896         // three tables of five words
	};

	const ScenarioFile::Type &type = file.type(kRecordMaze);
	if (type.recordSize != ScenarioFile::kSagaLevelSize) {
		data.unknownLayouts |= 1 << kRecordMaze;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMaze, i);
		if (!src)
			break;

		// A square word: walls in bits 0-7, two bits a side from north,
		// room bit 8, kind of square in bits 12-15
		MazeLevel level;
		for (int x = 0; x < MazeLevel::kSize; ++x) {
			for (int y = 0; y < MazeLevel::kSize; ++y) {
				const uint16 square = READ_LE_UINT16(src + 2 * (MazeLevel::kSize * x + y));
				for (int side = 0; side < 4; ++side)
					level.setWall(x, y, side, (square >> (2 * side)) & 3);
				level.setFightSquare(x, y, (square >> 8) & 1);
				level.setSquareIndex(x, y, square >> 12);
			}
		}

		// A kind: its type in bits 0-3 and a signed 12-bit third number,
		// then the second and the first
		for (uint kind = 0; kind < MazeLevel::kKinds; ++kind) {
			const byte *f = src + kFeatures + 6 * kind;
			const uint16 first = READ_LE_UINT16(f);
			int16 aux2 = first >> 4;
			if (aux2 >= 0x800)
				aux2 -= 0x1000;
			level.setSquareType(kind, first & 0xf);
			level.setAux(2, kind, aux2);
			level.setAux(1, kind, word(f, 2));
			level.setAux(0, kind, word(f, 4));
		}

		for (uint table = 0; table < MazeLevel::kEncounterTables; ++table) {
			for (uint field = 0; field < MazeLevel::kEncounterFields; ++field)
				level.setEncounterTable(table, field, word(src, kEncounters + (table * MazeLevel::kEncounterFields + field) * 2));
		}
		data.levels.push_back(level);
	}
}

void SagaFormat::loadMonsters(const ScenarioFile &file, ScenarioData &data, bool keptExperience) {
	const ScenarioFile::Type &type = file.type(kRecordMonster);
	if (type.recordSize != ScenarioFile::kSagaMonsterSize) {
		data.unknownLayouts |= 1 << kRecordMonster;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		m.pictureId = src[10];
		m.groupSize = readDice(src + 24);
		m.hitDice = readDice(src + 30);
		m.monsterClass = src[15];
		m.armorClass = word(src, 2);
		m.attackCount = src[23];
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 36 + a * 6);
		m.levelDrain = src[11];
		m.regeneration = src[22];
		m.rewardWandering = src[4];
		m.rewardLair = src[5];
		m.partnerId = (int8)src[8];
		m.partnerChance = (int8)src[1];
		m.mageSpellLevel = src[12];
		m.priestSpellLevel = src[13];
		m.breathType = src[14];
		m.magicResistance = src[9];
		m.elementResist = src[6];
		m.flags = src[7];
		if (keptExperience)
			m.keptExperience = readSignedLong(src + 16);
		data.monsters.push_back(m);
	}
}

void SagaFormat::loadRewards(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kEntrySize = 16
	};

	const ScenarioFile::Type &type = file.type(kRecordReward);
	if (type.recordSize != ScenarioFile::kSagaRewardSize) {
		data.unknownLayouts |= 1 << kRecordReward;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordReward, i);
		if (!src)
			break;

		Reward r;
		r.count = MIN<int>(src[0], Reward::kMaxEntries);
		r.traps = src[1];
		r.hasChest = (src[2] & 1) != 0;

		// An entry: chance and item bit in a byte each, then seven words.
		// Gold has its factor last, where the original has it fourth.
		for (uint e = 0; e < Reward::kMaxEntries; ++e) {
			const byte *s = src + 4 + e * kEntrySize;
			const bool isItem = s[1] & 1;
			r.entries[e].chance = s[0];
			r.entries[e].isItem = isItem ? 1 : 0;
			for (uint v = 0; v < 7; ++v) {
				uint from = v;
				if (!isItem)
					from = (v < 3) ? v : (v == 3 ? 6 : v - 1);
				r.entries[e].values[v] = word(s, 2 + 2 * from);
			}
		}
		data.rewards.push_back(r);
	}
}

void SagaFormat::loadItems(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordItem);
	if (type.recordSize != ScenarioFile::kSagaItemSize) {
		data.unknownLayouts |= 1 << kRecordItem;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordItem, i);
		if (!src)
			break;

		Item item;
		item.kind = src[7] & 0xf;
		item.alignment = src[7] >> 4;
		item.cursed = (src[0] & 0x80) != 0;
		item.specialPower = (int8)src[12];
		item.changeTo = src[6];
		item.changeChance = src[0] & 0x7f;
		item.price = readLong(src + 18);
		item.stock = word(src, 10);
		item.spellPower = src[1] & 0x7f;
		item.classUse = src[8];
		item.healPoints = (int8)src[13];
		item.protectVs = READ_LE_UINT16(src + 2);
		item.resist = src[9];
		item.armorMod = (int8)src[14];
		item.hitMod = (int8)src[15];
		item.damage = readDice(src + 24);
		item.swings = (int8)src[16];
		item.criticalHits = (src[1] & 0x80) != 0;
		item.doubleDamageVs = READ_LE_UINT16(src + 4);
		data.items.push_back(item);
	}
}

void SagaFormat::loadCharacters(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kNameBytes = 18,
		kIdentity = 0x12,      // race, class, alignment, status, critical hits
		kAge = 0x16,
		kMaxLevel = 0x18,
		kLevel = 0x1a,
		kHp = 0x1c,
		kSlots = 0x20,         // a byte each, mage then priest
		kSpellsKnown = 0x40,   // a bit for each spell, numbered as in the original
		kAttributes = 0x49,    // a byte each, less 3
		kSaves = 0x4f,
		kGold = 0x54,
		kExperience = 0x5a,
		kItemCount = 0x60,
		kItems = 0x62,         // four words: equipped, cursed, identified, item + 1000

		kMaxName = 15,
		kSpellBytes = 7
	};

	const ScenarioFile::Type &type = file.type(kRecordCharacter);
	if (type.recordSize != ScenarioFile::kSagaCharacterSize) {
		data.unknownLayouts |= 1 << kRecordCharacter;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordCharacter, i);
		if (!src)
			break;

		Character c;

		// The name in the PlayStation's text, a two-byte character kept whole
		uint length = 0;
		while (length < kNameBytes && src[length]) {
			const uint size = (src[length] >= 0x80) ? 2 : 1;
			if (length + size > kMaxName)
				break;
			length += size;
		}
		c.name = Common::String((const char *)src, length);

		// The Saga counts the races from 0
		const uint identity = READ_LE_UINT16(src + kIdentity);
		c.race = (identity & 7) + 1;
		c.classType = (identity >> 3) & 7;
		c.alignment = (identity >> 6) & 3;
		c.status = (identity >> 8) & 7;
		c.criticalHits = (identity & 0x800) != 0;

		c.age = word(src, kAge);
		c.maxLevel = word(src, kMaxLevel);
		c.level = word(src, kLevel);
		c.hp = word(src, kHp);
		c.hpMax = word(src, kHp + 2);
		for (uint s = 0; s < 7; ++s) {
			c.mageSlots[s] = src[kSlots + s];
			c.priestSlots[s] = src[kSlots + 7 + s];
		}
		for (uint s = 0; s < kSpellBytes * 8; ++s) {
			if ((src[kSpellsKnown + s / 8] >> (s % 8)) & 1)
				c.learnSpell(s);
		}
		for (uint a = 0; a < kAttributeCount; ++a)
			c.attributes[a] = (src[kAttributes + a] + 3) & 0x1f;
		for (uint s = 0; s < 5; ++s)
			c.savingThrows[s] = src[kSaves + s] & 0x1f;
		c.gold = readLong(src + kGold);
		c.experience = readLong(src + kExperience);

		c.itemCount = MIN<uint>(READ_LE_UINT16(src + kItemCount), Character::kMaxItems);
		for (int n = 0; n < c.itemCount; ++n) {
			const byte *s = src + kItems + 8 * n;
			c.items[n].equipped = (s[0] & 1) != 0;
			c.items[n].cursed = (s[2] & 1) != 0;
			c.items[n].identified = (s[4] & 1) != 0;
			c.items[n].id = READ_LE_UINT16(s + 6) % 1000;
		}
		data.characters.push_back(c);
	}
}

} // End of namespace Wizardry
