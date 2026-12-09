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

#include "wizardry/data/format/new_age_format.h"
#include "common/endian.h"
#include "common/util.h"

namespace Wizardry {

enum {
	kSectionLevelFlags = 14,   // eight levels of four words, then the killed
	kSpellCount5 = 64
};

static void put(byte *dst, uint offset, int16 value) {
	WRITE_LE_INT16(dst + offset, value);
}

static int16 word(const byte *src, uint offset) {
	return READ_LE_INT16(src + offset);
}

/** Four decimal digits in each of two words, the highest first */
static int64 price(const byte *src) {
	return READ_LE_UINT16(src + 2) + READ_LE_UINT16(src) * (int64)10000;
}

/** A name of up to 15 bytes; a two-byte character is kept whole */
static Common::String readName(const byte *src, uint size) {
	const uint kMaxName = 15;
	uint length = 0;
	while (length < size && src[length]) {
		const uint charSize = (src[length] >= 0x80) ? 2 : 1;
		if (length + charSize > kMaxName)
			break;
		length += charSize;
	}
	return Common::String((const char *)src, length);
}

/** The same as a Pascal string */
static void putName(byte *dst, const byte *src, uint size) {
	const Common::String name = readName(src, size);
	dst[0] = name.size();
	memcpy(dst + 1, name.c_str(), name.size());
}

/** Numbers of four bits, one to a byte, packed lowest first */
static uint16 nibbles(const byte *src, uint count, uint bias) {
	uint16 value = 0;
	for (uint i = 0; i < count; ++i)
		value |= ((src[i] - bias) & 0xf) << (4 * i);
	return value;
}

/** Sets a field of a word packed with several, lowest first */
static void orField(byte *dst, uint offset, uint index, uint perWord, uint bits, uint value) {
	byte *at = dst + offset + index / perWord * 2;
	WRITE_LE_UINT16(at, READ_LE_UINT16(at) | ((value & ((1 << bits) - 1)) << (index % perWord * bits)));
}

void NewAgeFormat::load(const ScenarioFile &file, ScenarioData &data) const {
	data.clear();
	data.title = file.title();

	if (_wizardry5) {
		loadLevelsWizardry5(file, data);
		loadMonstersWizardry5(file, data);
		loadRewardsWizardry5(file, data);
		loadItemsWizardry5(file, data);
		loadSpellTable(file, data);
		loadPeople(file, data);
		loadLevelFlags(file, data);
	} else {
		loadLevels(file, data);
		loadMonsters(file, data);
		loadItems(file, data);
		loadAdventurers(file, data);
	}
	loadExperience(file, data, _wizardry5);
}

bool NewAgeFormat::loadPlayers(const byte *src, uint size, uint count, ScenarioData &data) const {
	return readPlayersWizardry5(src, size, count, data);
}

void NewAgeFormat::loadLevels(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kFeatures = 800,          // four words each
		kEncounters = 1184,       // twelve bytes each, five words used
		kEncounterBytes = 12
	};

	const ScenarioFile::Type &type = file.type(kRecordMaze);
	if (type.recordSize != ScenarioFile::kNewAgeLevelSize) {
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

		// A kind: its type, then the third, second and first number
		for (uint kind = 0; kind < MazeLevel::kKinds; ++kind) {
			const byte *f = src + kFeatures + 8 * kind;
			level.setSquareType(kind, f[0] & 0xf);
			level.setAux(2, kind, word(f, 2));
			level.setAux(1, kind, word(f, 4));
			level.setAux(0, kind, word(f, 6));
		}

		for (uint table = 0; table < MazeLevel::kEncounterTables; ++table) {
			for (uint field = 0; field < MazeLevel::kEncounterFields; ++field)
				level.setEncounterTable(table, field, word(src, kEncounters + table * kEncounterBytes + field * 2));
		}
		data.levels.push_back(level);
	}
}

void NewAgeFormat::loadMonsters(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordMonster);
	if (type.recordSize != ScenarioFile::kNewAgeMonsterSize) {
		data.unknownLayouts |= 1 << kRecordMonster;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;

		// No picture: IV draws the adventurers and the pictures special
		// squares name, never a monster's
		Monster m;
		m.pictureId = 0;
		m.groupSize = readDice(src + 24);
		m.hitDice = readDice(src + 30);
		m.monsterClass = src[15];
		m.armorClass = word(src, 2);
		m.attackCount = src[23];
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 36 + a * 6);
		m.levelDrain = src[11];
		m.regeneration = src[22];
		m.mageSpellLevel = src[12];
		m.priestSpellLevel = src[13];
		m.breathType = src[14];
		m.magicResistance = src[9];
		m.elementResist = src[6];
		m.flags = src[7];
		data.monsters.push_back(m);
	}
}

void NewAgeFormat::loadItems(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordItem);
	if (type.recordSize != ScenarioFile::kNewAgeItemSize) {
		data.unknownLayouts |= 1 << kRecordItem;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordItem, i);
		if (!src)
			break;

		Item item;
		item.kind = word(src, 14);
		item.alignment = word(src, 4);
		item.cursed = (src[27] & 1) != 0;
		item.specialPower = word(src, 0);
		item.changeTo = src[3];
		item.changeChance = src[2];
		item.price = price(src + 30);
		item.stock = word(src, 12);
		item.spellPower = src[25];
		item.classUse = src[23];
		item.healPoints = word(src, 6);
		item.protectVs = READ_LE_UINT16(src + 18);
		item.resist = src[24];
		item.armorMod = (int8)src[8];
		item.hitMod = (int8)src[9];
		item.damage = readDice(src + 34);
		item.swings = word(src, 10);
		item.criticalHits = (src[26] & 1) != 0;
		item.doubleDamageVs = READ_LE_UINT16(src + 16);
		data.items.push_back(item);
	}
}

void NewAgeFormat::loadAdventurers(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kNameBytes = 18,
		kIdentity = 36,       // race, class, alignment
		kFlags = 37,          // bit 3 critical hits
		kAttributes = 93,     // eleven numbers of four bits
		kSpellsKnown = 84,    // a bit for each spell, numbered as in the original
		kSpellBytes = 7,
		kPicture = 104,
		kNext = 114,
		kMaxItems = Character::kMaxItems
	};

	const ScenarioFile::Type &type = file.type(kRecordCharacter);
	if (type.recordSize != ScenarioFile::kNewAgeCharacterSize) {
		data.unknownLayouts |= 1 << kRecordCharacter;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordCharacter, i);
		if (!src)
			break;

		Character c;
		c.name = readName(src, kNameBytes);
		c.password = readName(src + kNameBytes, kNameBytes);
		c.race = src[kIdentity] & 7;
		c.classType = (src[kIdentity] >> 3) & 7;
		c.alignment = src[kIdentity] >> 6;
		c.age = word(src, 40);
		c.status = kStatusOk;

		// Nibbles, read as IV's fields of five bits
		const uint16 attributes[2] = {
			nibbles(src + kAttributes, 4, 0), nibbles(src + kAttributes + 4, 2, 0)
		};
		const uint16 saves[2] = {
			nibbles(src + kAttributes + 6, 4, 1), nibbles(src + kAttributes + 10, 1, 1)
		};
		for (uint n = 0; n < kAttributeCount; ++n)
			c.attributes[n] = (attributes[n / 3] >> (n % 3 * 5)) & 0x1f;
		for (uint n = 0; n < 5; ++n)
			c.savingThrows[n] = (saves[n / 3] >> (n % 3 * 5)) & 0x1f;

		// Its gold and experience carry the picture and the next adventurer,
		// as in the original
		c.gold = (uint16)word(src, 108) + (uint16)word(src, 106) * (int64)10000 +
			(uint16)word(src, kPicture) * (int64)100000000;
		c.experience = (uint16)word(src, kNext);

		c.itemCount = CLIP<int>(word(src, 116), 0, kMaxItems);
		for (uint n = 0; n < kMaxItems; ++n)
			c.items[n].id = src[118 + 2 * n];

		c.maxLevel = word(src, 42);
		c.level = word(src, 44);
		c.hp = word(src, 46);
		c.hpMax = word(src, 48);
		for (uint s = 0; s < kSpellBytes * 8; ++s) {
			if ((src[kSpellsKnown + s / 8] >> (s % 8)) & 1)
				c.learnSpell(s);
		}
		for (uint n = 0; n < 7; ++n) {
			c.mageSlots[n] = src[50 + n];
			c.priestSlots[n] = src[57 + n];
		}
		c.hitBonus = word(src, 64);
		c.armorClass = word(src, 66);
		c.healPoints = src[38];
		c.criticalHits = (src[kFlags] >> 3) & 1;
		c.swingCount = src[39];
		c.damage.count = word(src, 138);
		c.damage.sides = word(src, 140);
		c.damage.bonus = word(src, 142);
		c.protectVs = (uint16)word(src, 68);
		c.resist = src[91];
		c.doubleDamageVs = (uint16)word(src, 72);
		data.characters.push_back(c);

		ScenarioData::Adventurer a;
		a.picture = word(src, kPicture);
		a.next = word(src, kNext);
		data.adventurers.push_back(a);
	}
}

void NewAgeFormat::loadExperience(const ScenarioFile &file, ScenarioData &data, bool wizardry5) {
	const byte *src = file.record(kRecordExperience, 0);
	if (!src)
		return;
	// Wizardry V has the highest digits first
	for (uint c = 0; c < ScenarioData::kClasses; ++c) {
		for (uint n = 0; n < ScenarioData::kExperienceLevels; ++n) {
			const byte *p = src + (c * ScenarioData::kExperienceLevels + n) * 6;
			data.experience[c][n] = wizardry5 ? READ_LE_UINT16(p + 4) + READ_LE_UINT16(p + 2) * (int64)10000 +
				READ_LE_UINT16(p) * (int64)100000000 : readLong(p);
		}
	}
	data.hasExperience = true;
}

void NewAgeFormat::loadLevelsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kBlockBytes = 94,         // 64 squares, then the header
		kHeader = 64,
		kTables = 1504,
		kSquareBytes = 8
	};

	const ScenarioFile::Type &type = file.type(kRecordMaze);
	if (type.recordSize != ScenarioFile::kNewAgeLevel5Size ||
			file.type(kRecordMazeExtra).recordSize != ScenarioFile::kNewAgeSquares5Size) {
		data.unknownLayouts |= 1 << kRecordMaze;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMaze, i);
		const byte *squares = file.record(kRecordMazeExtra, i);
		if (!src || !squares)
			break;

		BlockMaze level;
		for (uint b = 0; b < BlockMaze::kBlocks; ++b) {
			const byte *block = src + b * kBlockBytes;
			const byte *h = block + kHeader;

			// A square: the north wall in the low nibble, the east one in the high
			for (int bx = 0; bx < BlockMaze::kBlockSize; ++bx) {
				for (int by = 0; by < BlockMaze::kBlockSize; ++by) {
					const byte square = block[bx * 8 + by];
					level.setBlockWall(b, bx, by, false, square >> 4);
					level.setBlockWall(b, bx, by, true, square & 0xf);
				}
			}

			level.setBlock(b, h[0], h[1]);
			// Three sets of five places, a byte each: x low, y high
			for (uint set = 0; set < BlockMaze::kAreaSets; ++set) {
				for (uint p = 0; p < BlockMaze::kAreaSeeds; ++p) {
					const byte place = h[2 + 4 * p + set];
					level.setAreaSeed(set, b, p, place & 0xf, place >> 4);
				}
			}
			for (uint t = 0; t < 3; ++t)
				level.setEncounterTableOf(b, t, h[22 + t]);
			level.setEncounterChance(b, 0, h[26]);
			level.setEncounterChance(b, 1, h[27]);
			level.setNoMalor(b, h[28] & 1);
		}
		for (uint t = 0; t < BlockMaze::kEncounterTables; ++t) {
			for (uint f = 0; f < BlockMaze::kEncounterFields; ++f)
				level.setEncounterTable(t, f, word(src, kTables + (t * BlockMaze::kEncounterFields + f) * 2));
		}

		// A special square: type and block, x and y, flag, b, then a and c
		for (uint n = 0; n < BlockMaze::kSquares; ++n) {
			const byte *s = squares + n * kSquareBytes;
			BlockMaze::Square square;
			square.type = s[0] & 0xf;
			square.block = s[0] >> 4;
			square.x = s[1] & 7;
			square.y = (s[1] >> 4) & 7;
			square.flag = s[2] & 0x3f;
			square.b = s[3];
			square.a = word(s, 4);
			square.c = word(s, 6);
			level.setSquare(n, square);
		}
		data.blockLevels.push_back(level);
	}
}

void NewAgeFormat::loadMonstersWizardry5(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordMonster);
	if (type.recordSize != ScenarioFile::kNewAgeMonsterSize) {
		data.unknownLayouts |= 1 << kRecordMonster;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		m.pictureId = src[0];
		m.monsterClass = src[1];
		m.mageSpellLevel = src[2];
		m.priestSpellLevel = src[3];
		m.breathType = src[4];
		m.elementResist = src[5];
		m.personFlags = src[6];
		if (m.personFlags & 1)
			m.person = src[7];
		m.resistChance[0] = src[8];
		m.resistChance[1] = src[9];
		m.magicResistance = m.resistChance[0];
		for (uint c = 0; c < ARRAYSIZE(m.actionChances); ++c)
			m.actionChances[c] = src[10 + c];
		m.attackCount = src[15];
		m.levelDrain = src[16] & 0xf;
		m.attributeDrain = src[16] >> 4;
		m.regeneration = src[17];
		m.rewardWandering = src[18];
		m.rewardLair = src[19];
		m.partnerChance = src[20];
		for (uint p = 0; p < Monster::kPartners; ++p)
			m.partners[p] = src[21 + p];
		m.partnerId = m.partners[0];
		m.armorClass = word(src, 24);
		m.flags = READ_LE_UINT16(src + 26);
		// A die: count and sides in a byte each, then the bonus
		for (uint a = 0; a < Monster::kAttackSlots; ++a) {
			const byte *d = src + 28 + 4 * a;
			const Dice3 dice = { d[0], d[1], word(d, 2) };
			m.attackDamage[a] = dice;
		}
		const Dice3 group = { src[64], src[65], word(src, 66) };
		const Dice3 hits = { src[68], src[69], word(src, 70) };
		m.groupSize = group;
		m.hitDice = hits;
		m.keptExperience = word(src, 76) + word(src, 74) * (int64)10000;
		data.monsters.push_back(m);
	}
}

void NewAgeFormat::loadRewardsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kEntries = 6,
		kEntrySize = 20
	};

	const ScenarioFile::Type &type = file.type(kRecordReward);
	if (type.recordSize != ScenarioFile::kNewAgeReward5Size) {
		data.unknownLayouts |= 1 << kRecordReward;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordReward, i);
		if (!src)
			break;

		Reward r;
		r.hasChest = (src[0] & 1) != 0;
		r.traps = READ_LE_UINT16(src + 2);
		r.count = CLIP<int>(word(src, 4), 0, kEntries);

		// An entry: chance, item flag, then the values; gold keeps some in bytes
		for (uint e = 0; e < kEntries; ++e) {
			const byte *s = src + 8 + e * kEntrySize;
			Reward::Entry &entry = r.entries[e];
			entry.chance = word(s, 0);
			entry.isItem = word(s, 4);
			if (entry.isItem) {
				for (uint v = 0; v < 5; ++v)
					entry.values[v] = word(s, 8 + 2 * v);
			} else {
				entry.values[0] = s[8];
				entry.values[1] = s[9];
				entry.values[2] = word(s, 10);
				entry.values[3] = word(s, 12);
				entry.values[4] = s[14];
				entry.values[5] = s[15];
				entry.values[6] = word(s, 16);
			}
		}
		data.rewards.push_back(r);
	}
}

void NewAgeFormat::loadItemsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordItem);
	if (type.recordSize != ScenarioFile::kNewAgeItem5Size) {
		data.unknownLayouts |= 1 << kRecordItem;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordItem, i);
		if (!src)
			break;

		Item item;
		const uint flags = src[22];
		item.kind = src[14] & 0xf;
		item.alignment = src[14] >> 4;
		item.cursed = (flags & 1) != 0;
		item.criticalHits = (flags & 2) != 0;
		item.knownWhenFound = (flags & 4) != 0;
		item.specialPower = word(src, 0);
		item.changeTo = src[3];
		item.changeChance = src[2];
		// What it costs at the shop, else the price of an item a party
		// keeps only one of
		item.price = price(src + 30);
		if (!item.price) {
			item.price = price(src + 36);
			item.onePerParty = item.price > 0;
		}
		item.stock = word(src, 12);
		item.spellPower = src[25];
		item.classUse = src[23];
		item.identifyLevel = word(src, 4);
		item.healPoints = word(src, 6);
		item.protectVs = READ_LE_UINT16(src + 18);
		item.resist = src[24];
		item.armorMod = (int8)src[8];
		item.hitMod = (int8)src[9];
		const Dice3 damage = { src[40], src[41], word(src, 42) };
		item.damage = damage;
		item.swings = src[10];
		item.doubleDamageVs = READ_LE_UINT16(src + 16);
		item.resistChance[0] = src[20];
		item.resistChance[1] = src[21];
		item.range = src[11];
		data.items.push_back(item);
	}
}

void NewAgeFormat::loadSpellTable(const ScenarioFile &file, ScenarioData &data) {
	// A spell: its hash, level and target
	const ScenarioFile::Type &type = file.type(kRecordHeader);
	if (type.recordSize != ScenarioFile::kNewAgeSpell5Size || type.count < kSpellCount5)
		return;

	ScenarioData::SpellTable &t = data.spellTable;
	for (uint i = 0; i < ScenarioData::kSpells; ++i) {
		const byte *src = file.record(kRecordHeader, i);
		t.hashes[i] = READ_LE_UINT16(src);
		t.levels[i] = src[2] & 7;
		t.targets[i] = src[3] & 3;
	}
	data.hasSpellTable = true;
}

void NewAgeFormat::loadPeople(const ScenarioFile &file, ScenarioData &data) {
	enum {
		kPersonSize = 512,
		kReactions = 8,
		kSteps = 104,
		kNewAgeReactions = 24,
		kNewAgeCommands = 56,
		kNewAgeArguments = 160
	};

	const ScenarioFile::Type &type = file.type(kRecordPerson);
	if (type.recordSize != ScenarioFile::kNewAgePerson5Size) {
		data.unknownLayouts |= 1 << kRecordPerson;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordPerson, i);
		if (!src)
			break;

		// The meetings read and change the original's record
		Common::Array<byte> person(kPersonSize, 0);
		byte *dst = person.data();
		for (uint n = 0; n < 5; ++n)
			put(dst, 2 * n, src[n]);              // side, level, picture, monster, flags
		put(dst, 10, word(src, 380));             // gold, lowest digits first
		put(dst, 12, word(src, 378));
		put(dst, 14, word(src, 376));
		put(dst, 16, word(src, 368));             // greeting
		put(dst, 18, word(src, 370));             // words
		put(dst, 20, src[5]);                     // wares
		put(dst, 22, src[6]);                     // loot
		put(dst, 24, src[7]);                     // item wanted
		put(dst, 26, word(src, 8));               // what it gives for it
		put(dst, 28, word(src, 374));
		put(dst, 30, word(src, 372));             // price factor

		// A reaction: kind in bits 0-2 and script in bits 3-6, then the value
		for (uint r = 0; r < kReactions; ++r) {
			const uint16 kind = READ_LE_UINT16(src + kNewAgeReactions + 4 * r);
			put(dst, 32 + 6 * r, kind & 7);
			put(dst, 34 + 6 * r, word(src, kNewAgeReactions + 4 * r + 2));
			put(dst, 36 + 6 * r, (kind >> 3) & 0xf);
		}

		// The script steps: the commands in bytes, then their arguments
		for (uint k = 0; k < kSteps; ++k) {
			put(dst, 80 + 4 * k, src[kNewAgeCommands + k]);
			put(dst, 82 + 4 * k, word(src, kNewAgeArguments + 2 * k));
		}
		data.people.push_back(person);
	}
}

void NewAgeFormat::loadLevelFlags(const ScenarioFile &file, ScenarioData &data) {
	// What DRAGON.DATA keeps as globals 1816 to 1851. The killed are a set
	// of Pascal: word w bit b is element 16 w + b.
	enum {
		kFlagBytes = ScenarioData::kFlagLevels * ScenarioData::kFlagWords * 2,
		kKilledBytes = 8
	};

	uint count, size;
	const byte *src = file.section(kSectionLevelFlags, count, size);
	if (!src || size < kFlagBytes + kKilledBytes)
		return;
	for (uint i = 0; i < ScenarioData::kFlagLevels; ++i) {
		for (uint w = 0; w < ScenarioData::kFlagWords; ++w)
			data.levelFlags[i][w] = READ_LE_UINT16(src + (i * ScenarioData::kFlagWords + w) * 2);
	}
	for (uint w = 0; w < 4; ++w)
		data.killedPeople |= (uint64)READ_LE_UINT16(src + kFlagBytes + w * 2) << (w * 16);
}

void NewAgeFormat::makePlayerRecord(const byte *src, byte *dst) {
	enum {
		kName = 0,
		kIdentity = 18,       // race, class; status, critical hits, alignment
		kSpellsKnown = 21,
		kMageSlots = 29,
		kPriestSlots = 36,
		kAge = 48,
		kMaxLevel = 50,
		kLevel = 52,
		kHp = 54,
		kHpMax = 56,
		kAttributes = 70,
		kSaves = 76,
		kGold = 86,
		kExperience = 92,
		kItemCount = 100,
		kItems = 102,         // item, flags: equipped, cursed, identified
		kOfsStatus = 40
	};

	memset(dst, 0, Character::kRecordSizeWizardry5);

	const uint status = src[kIdentity + 1] & 7;
	if (status == kStatusLost) {
		static const byte UNSET[] = { 5, 'U', 'N', 'S', 'E', 'T' };
		memcpy(dst, UNSET, sizeof(UNSET));
		memcpy(dst + 16, UNSET, sizeof(UNSET));
		put(dst, kOfsStatus, kStatusLost);
		return;
	}

	putName(dst, src + kName, 18);
	put(dst, 32, (src[kIdentity] & 15) + 1);
	put(dst, 34, src[kIdentity] >> 4);
	put(dst, 36, (src[kIdentity + 1] >> 4) & 3);
	put(dst, kOfsStatus, status);
	put(dst, 42, word(src, kAge));
	for (uint i = 0; i < 6; ++i)
		orField(dst, 44, i, 3, 5, src[kAttributes + i]);
	for (uint i = 0; i < 5; ++i)
		orField(dst, 48, i, 3, 5, src[kSaves + i]);
	memcpy(dst + 52, src + kGold, 6);
	put(dst, 58, word(src, kItemCount));
	for (uint i = 0; i < 8; ++i) {
		const uint flags = word(src, kItems + 4 * i + 2);
		put(dst, 60 + 4 * i, word(src, kItems + 4 * i));
		put(dst, 62 + 4 * i, (flags & 9) | ((flags & 4) ? 2 : 0) | ((flags & 2) ? 4 : 0));
	}
	memcpy(dst + 92, src + kExperience, 6);
	put(dst, 98, word(src, kMaxLevel));
	put(dst, 100, word(src, kLevel));
	put(dst, 102, word(src, kHp));
	put(dst, 104, word(src, kHpMax));
	memcpy(dst + 106, src + kSpellsKnown, 8);
	memcpy(dst + 114, src + kMageSlots, 7);
	memcpy(dst + 122, src + kPriestSlots, 7);
	put(dst, 140, (src[kIdentity + 1] >> 3) & 1);
}

} // End of namespace Wizardry
