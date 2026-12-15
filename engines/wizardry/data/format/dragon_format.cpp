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

#include "wizardry/data/format/dragon_format.h"
#include "common/endian.h"
#include "wizardry/game/werdna_save.h"

namespace Wizardry {

enum {
	kMonster4Size = 76,   // without picture, experience, rewards, partner and unique count
	kMonster5Size = 118,
	kAttackSlots5 = 9,
	kReward5Size = 114,
	kRewardEntries5 = 6,
	kItem5Size = 58,
	kPersonSize = 512,
	kHeaderTableEnd = 356
};

// Wizardry IV's adventurers: words of the character record
enum {
	kWordPicture = 28,
	kWordNext = 62
};

// Wizardry V monster record; byte 113 is never used
enum {
	kOfs5Picture = 0,
	kOfs5GroupSize = 2,
	kOfs5HitDice = 8,
	kOfs5Class = 14,
	kOfs5ArmorClass = 16,
	kOfs5AttackCount = 18,
	kOfs5Attacks = 20,
	kOfs5Experience = 74,
	kOfs5LevelDrain = 80,
	kOfs5AttributeDrain = 82,
	kOfs5Regeneration = 84,     // CUTIL 37
	kOfs5RewardWandering = 86,
	kOfs5RewardLair = 88,
	kOfs5Partners = 90,         // CINIT 20
	kOfs5PartnerChance = 96,
	kOfs5SpellLevels = 98,      // a byte each, mage then priest (CINIT 7)
	kOfs5BreathType = 100,      // CINIT 13
	kOfs5ResistChance = 102,    // a byte each (CASTASPE 5)
	kOfs5ElementResist = 104,   // CASTASPE 15
	kOfs5Flags = 106,           // CINIT 11, 12, 14 and CASTASPE 17, 19
	kOfs5ActionChances = 108,   // five bytes (CINIT 6)
	kOfs5Person = 114           // a bit, then the record (SWINGASW 4)
};

// Wizardry V item record; word 4 is 0 in every record and never read
enum {
	kOfs5Kind = 0,
	kOfs5Alignment = 2,
	kOfs5ItemFlags = 4,    // 1 cursed, 2 critical hits, 4 identified when found
	kOfs5SpecialPower = 6,
	kOfs5ChangeTo = 10,
	kOfs5ChangeChance = 12,
	kOfs5Price = 14,       // what it costs at the shop, if not 0
	kOfs5UniquePrice = 20, // else this, and a party keeps only one
	kOfs5Stock = 26,       // the stock BOLTAC.INFO starts with
	kOfs5SpellPower = 28,
	kOfs5ClassUse = 30,
	kOfs5IdentifyLevel = 32,
	kOfs5HealPoints = 34,
	kOfs5ProtectVs = 36,
	kOfs5Resist = 38,
	kOfs5ArmorMod = 40,
	kOfs5HitMod = 42,
	kOfs5Damage = 44,
	kOfs5Swings = 50,
	kOfs5DoubleDamageVs = 52,
	kOfs5ItemResistChance = 54,
	kOfs5Range = 56
};

// Wizardry V header record
enum {
	kOfsSpellHashes = 186,
	kOfsSpellLevels = 314,    // three bits each, five to a word
	kOfsSpellTargets = 340,   // two bits each, eight to a word
	kOfsLevelFlags = (1816 - 1759) * 2,
	kOfsKilled = (1848 - 1759) * 2
};

// Offsets in the two level records, the second after the first. The walls
// are [block][x] words of eight two-bit y fields.
enum {
	kOfsEastWalls = 0,
	kOfsNorthWalls = 256,
	kOfsBlockY = 512,            // a byte each
	kOfsBlockX = 528,
	kOfsAreaSeeds = 544,         // REWARDS 83: three sets of y, x words
	kOfsEncounterTableOf = 736,  // a word each, four bits for each table
	kOfsEncounterChance = 768,   // a byte pair each
	kOfsNoMalor = 800,           // a bit for each block
	kOfsEncounterTables = 802,   // twelve of five words
	kOfsSquareType = BlockMaze::kRecordSize,   // four bits each
	kOfsSquareY = kOfsSquareType + 48,         // three bits each, five to a word
	kOfsSquareX = kOfsSquareType + 88,
	kOfsSquareBlock = kOfsSquareType + 128,    // four bits each
	kOfsSquareFlag = kOfsSquareType + 176,     // six bits each, two to a word
	kOfsSquareA = kOfsSquareType + 272,
	kOfsSquareB = kOfsSquareType + 464,
	kOfsSquareC = kOfsSquareType + 560
};

/** A field of @p bits bits of an array of them, @p perWord to a word */
static uint getField(const byte *src, uint offset, uint index, uint perWord, uint bits) {
	return (READ_LE_UINT16(src + offset + index / perWord * 2) >> (index % perWord * bits)) & ((1 << bits) - 1);
}

static void orField(byte *dst, uint offset, uint index, uint perWord, uint bits, uint value) {
	byte *at = dst + offset + index / perWord * 2;
	WRITE_LE_UINT16(at, READ_LE_UINT16(at) | ((value & ((1 << bits) - 1)) << (index % perWord * bits)));
}

void DragonFormat::load(const ScenarioFile &file, ScenarioData &data) const {
	data.clear();
	data.title = file.title();

	if (_wizardry5)
		loadLevelsWizardry5(file, data);
	else
		loadLevels(file, data);

	const byte *stateLevel = _wizardry5 ? nullptr : file.record(kRecordMaze, WerdnaSaveGame::kLevelStateLevel - 1);
	if (stateLevel)
		data.stateLevelRecord = Common::Array<byte>(stateLevel, file.type(kRecordMaze).recordSize);

	const uint monsterSize = file.type(kRecordMonster).recordSize;
	if (monsterSize == kMonster4Size)
		loadMonstersWizardry4(file, data);
	else if (monsterSize == kMonster5Size)
		loadMonstersWizardry5(file, data);
	else
		loadMonsters(file, data, false);

	if (file.type(kRecordReward).recordSize == kReward5Size)
		loadRewardsWizardry5(file, data);
	else
		loadRewards(file, data);

	if (file.type(kRecordItem).recordSize == kItem5Size)
		loadItemsWizardry5(file, data);
	else
		loadItems(file, data);

	loadExperience(file, data);

	if (_wizardry5) {
		loadSpellTable(file, data);
		loadPeople(file, data);
		loadLevelFlags(file, data);
	} else {
		loadAdventurers(file, data);
	}
}

bool DragonFormat::loadPlayers(const byte *src, uint size, uint count, ScenarioData &data) const {
	return readPlayersWizardry5(src, size, count, data);
}

void DragonFormat::loadMonstersWizardry4(const ScenarioFile &file, ScenarioData &data) {
	const uint count = file.type(kRecordMonster).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		// No picture: IV draws the adventurers (character word 28) and the
		// pictures special squares name, never a monster's
		m.pictureId = 0;
		m.groupSize = readDice(src);
		m.hitDice = readDice(src + 6);
		m.monsterClass = READ_LE_INT16(src + 12);
		m.armorClass = READ_LE_INT16(src + 14);
		m.attackCount = READ_LE_INT16(src + 16);
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 18 + a * 6);
		m.levelDrain = READ_LE_INT16(src + 60);
		m.regeneration = READ_LE_INT16(src + 62);
		m.mageSpellLevel = READ_LE_INT16(src + 64);
		m.priestSpellLevel = READ_LE_INT16(src + 66);
		m.breathType = READ_LE_INT16(src + 68);
		m.magicResistance = READ_LE_INT16(src + 70);
		m.elementResist = READ_LE_UINT16(src + 72);
		m.flags = READ_LE_UINT16(src + 74);
		data.monsters.push_back(m);
	}
}

void DragonFormat::loadAdventurers(const ScenarioFile &file, ScenarioData &data) {
	loadCharacters(file, data, 0);
	for (uint i = 0; i < data.characters.size(); ++i) {
		const byte *src = file.record(kRecordCharacter, i);
		ScenarioData::Adventurer a;
		a.picture = READ_LE_INT16(src + kWordPicture * 2);
		a.next = READ_LE_INT16(src + kWordNext * 2);
		data.adventurers.push_back(a);
	}
}

void DragonFormat::loadLevelsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	// A level is two records of the same number
	const ScenarioFile::Type &type = file.type(kRecordMaze);
	if (type.count && (type.recordSize < BlockMaze::kRecordSize ||
			file.type(kRecordMazeExtra).recordSize < BlockMaze::kExtraSize)) {
		data.unknownLayouts |= 1 << kRecordMaze;
		return;
	}
	byte level[BlockMaze::kDataSize];
	for (uint i = 0; i < type.count; ++i) {
		const byte *first = file.record(kRecordMaze, i);
		const byte *second = file.record(kRecordMazeExtra, i);
		if (!first || !second)
			break;
		memcpy(level, first, BlockMaze::kRecordSize);
		memcpy(level + BlockMaze::kRecordSize, second, BlockMaze::kExtraSize);
		data.blockLevels.push_back(BlockMaze());
		readLevel(level, data.blockLevels.back());
	}
}

void DragonFormat::loadMonstersWizardry5(const ScenarioFile &file, ScenarioData &data) {
	const uint count = file.type(kRecordMonster).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		m.pictureId = READ_LE_INT16(src + kOfs5Picture);
		m.groupSize = readDice(src + kOfs5GroupSize);
		m.hitDice = readDice(src + kOfs5HitDice);
		m.monsterClass = READ_LE_INT16(src + kOfs5Class);
		m.armorClass = READ_LE_INT16(src + kOfs5ArmorClass);
		m.attackCount = READ_LE_INT16(src + kOfs5AttackCount);
		for (uint a = 0; a < kAttackSlots5; ++a)
			m.attackDamage[a] = readDice(src + kOfs5Attacks + a * 6);
		m.keptExperience = readSignedLong(src + kOfs5Experience);
		m.levelDrain = READ_LE_INT16(src + kOfs5LevelDrain);
		m.attributeDrain = READ_LE_INT16(src + kOfs5AttributeDrain);
		m.regeneration = READ_LE_INT16(src + kOfs5Regeneration);
		m.rewardWandering = READ_LE_INT16(src + kOfs5RewardWandering);
		m.rewardLair = READ_LE_INT16(src + kOfs5RewardLair);
		for (uint p = 0; p < Monster::kPartners; ++p)
			m.partners[p] = READ_LE_INT16(src + kOfs5Partners + p * 2);
		m.partnerId = m.partners[0];
		m.partnerChance = READ_LE_INT16(src + kOfs5PartnerChance);
		m.mageSpellLevel = src[kOfs5SpellLevels];
		m.priestSpellLevel = src[kOfs5SpellLevels + 1];
		m.breathType = READ_LE_INT16(src + kOfs5BreathType);
		m.resistChance[0] = src[kOfs5ResistChance];
		m.resistChance[1] = src[kOfs5ResistChance + 1];
		m.magicResistance = m.resistChance[0];
		m.elementResist = READ_LE_UINT16(src + kOfs5ElementResist);
		m.flags = READ_LE_UINT16(src + kOfs5Flags);
		for (uint c = 0; c < ARRAYSIZE(m.actionChances); ++c)
			m.actionChances[c] = src[kOfs5ActionChances + c];
		m.personFlags = READ_LE_UINT16(src + kOfs5Person);
		if (m.personFlags & 1)
			m.person = READ_LE_INT16(src + kOfs5Person + 2);
		data.monsters.push_back(m);
	}
}

void DragonFormat::loadRewardsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	// The records of I to IV with six entries
	const uint count = file.type(kRecordReward).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = file.record(kRecordReward, i);
		if (!src)
			break;
		Reward r;
		readReward(src, kRewardEntries5, r);
		data.rewards.push_back(r);
	}
}

void DragonFormat::loadItemsWizardry5(const ScenarioFile &file, ScenarioData &data) {
	const uint count = file.type(kRecordItem).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = file.record(kRecordItem, i);
		if (!src)
			break;

		Item item;
		const uint flags = READ_LE_UINT16(src + kOfs5ItemFlags);
		item.kind = READ_LE_INT16(src + kOfs5Kind);
		item.alignment = READ_LE_INT16(src + kOfs5Alignment);
		item.cursed = (flags & 1) != 0;
		item.criticalHits = (flags & 2) != 0;
		item.knownWhenFound = (flags & 4) != 0;
		item.specialPower = READ_LE_INT16(src + kOfs5SpecialPower);
		item.changeTo = READ_LE_INT16(src + kOfs5ChangeTo);
		item.changeChance = READ_LE_INT16(src + kOfs5ChangeChance);
		// SHOPS 22 and REWARDS 42
		item.price = readLong(src + kOfs5Price);
		if (!item.price) {
			item.price = readLong(src + kOfs5UniquePrice);
			item.onePerParty = item.price > 0;
		}
		item.stock = READ_LE_INT16(src + kOfs5Stock);
		item.spellPower = READ_LE_INT16(src + kOfs5SpellPower);
		item.classUse = READ_LE_UINT16(src + kOfs5ClassUse);
		item.identifyLevel = READ_LE_INT16(src + kOfs5IdentifyLevel);
		item.healPoints = READ_LE_INT16(src + kOfs5HealPoints);
		item.protectVs = READ_LE_UINT16(src + kOfs5ProtectVs);
		item.resist = READ_LE_UINT16(src + kOfs5Resist);
		item.armorMod = READ_LE_INT16(src + kOfs5ArmorMod);
		item.hitMod = READ_LE_INT16(src + kOfs5HitMod);
		item.damage = readDice(src + kOfs5Damage);
		item.swings = READ_LE_INT16(src + kOfs5Swings);
		item.doubleDamageVs = READ_LE_UINT16(src + kOfs5DoubleDamageVs);
		item.resistChance[0] = src[kOfs5ItemResistChance];
		item.resistChance[1] = src[kOfs5ItemResistChance + 1];
		item.range = READ_LE_INT16(src + kOfs5Range);
		data.items.push_back(item);
	}
}

void DragonFormat::loadSpellTable(const ScenarioFile &file, ScenarioData &data) {
	const byte *src = file.record(kRecordHeader, 0);
	if (!src || file.type(kRecordHeader).recordSize < kHeaderTableEnd)
		return;

	ScenarioData::SpellTable &t = data.spellTable;
	for (uint i = 0; i < ScenarioData::kSpells; ++i) {
		t.hashes[i] = READ_LE_UINT16(src + kOfsSpellHashes + i * 2);
		t.levels[i] = (READ_LE_UINT16(src + kOfsSpellLevels + i / 5 * 2) >> (i % 5 * 3)) & 7;
		t.targets[i] = (READ_LE_UINT16(src + kOfsSpellTargets + i / 8 * 2) >> (i % 8 * 2)) & 3;
	}
	data.hasSpellTable = true;
}

void DragonFormat::loadPeople(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordPerson);
	if (type.count && type.recordSize < kPersonSize) {
		data.unknownLayouts |= 1 << kRecordPerson;
		return;
	}
	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordPerson, i);
		if (!src)
			break;
		data.people.push_back(Common::Array<byte>(src, kPersonSize));
	}
}

void DragonFormat::loadLevelFlags(const ScenarioFile &file, ScenarioData &data) {
	// Globals kept at the start of the file. The killed are a set of
	// Pascal: word w bit b is element 16 w + b.
	const byte *killed = file.bytes(kOfsKilled, 8);
	if (killed) {
		for (uint w = 0; w < 4; ++w)
			data.killedPeople |= (uint64)READ_LE_UINT16(killed + w * 2) << (w * 16);
	}

	const byte *flags = file.bytes(kOfsLevelFlags, sizeof(data.levelFlags));
	if (!flags)
		return;
	for (uint i = 0; i < ScenarioData::kFlagLevels; ++i) {
		for (uint w = 0; w < ScenarioData::kFlagWords; ++w)
			data.levelFlags[i][w] = READ_LE_UINT16(flags + (i * ScenarioData::kFlagWords + w) * 2);
	}
}

void DragonFormat::readLevel(const byte *src, BlockMaze &level) {
	enum {
		kBlocks = BlockMaze::kBlocks,
		kBlockSize = BlockMaze::kBlockSize
	};

	level = BlockMaze();
	for (uint b = 0; b < kBlocks; ++b) {
		level.setBlock(b, src[kOfsBlockX + b], src[kOfsBlockY + b]);
		for (int bx = 0; bx < kBlockSize; ++bx) {
			for (int by = 0; by < kBlockSize; ++by) {
				level.setBlockWall(b, bx, by, false, getField(src, kOfsEastWalls + (b * kBlockSize + bx) * 2, by, 8, 2));
				level.setBlockWall(b, bx, by, true, getField(src, kOfsNorthWalls + (b * kBlockSize + bx) * 2, by, 8, 2));
			}
		}
		for (uint set = 0; set < BlockMaze::kAreaSets; ++set) {
			const uint offset = kOfsAreaSeeds + set * 64 + b * 2;
			for (uint n = 0; n < BlockMaze::kAreaSeeds; ++n)
				level.setAreaSeed(set, b, n, getField(src, offset + 32, n, 5, 3), getField(src, offset, n, 5, 3));
		}
		for (uint t = 0; t < BlockMaze::kTablesOfBlock; ++t)
			level.setEncounterTableOf(b, t, getField(src, kOfsEncounterTableOf + b * 2, t, 4, 4));
		level.setEncounterChance(b, 0, src[kOfsEncounterChance + b * 2]);
		level.setEncounterChance(b, 1, src[kOfsEncounterChance + b * 2 + 1]);
		level.setNoMalor(b, getField(src, kOfsNoMalor, b, 16, 1) != 0);
	}
	for (uint t = 0; t < BlockMaze::kEncounterTables; ++t) {
		for (uint f = 0; f < BlockMaze::kEncounterFields; ++f)
			level.setEncounterTable(t, f, READ_LE_INT16(src + kOfsEncounterTables + (t * BlockMaze::kEncounterFields + f) * 2));
	}

	for (uint i = 0; i < BlockMaze::kSquares; ++i) {
		BlockMaze::Square s;
		s.type = getField(src, kOfsSquareType, i, 4, 4);
		s.x = getField(src, kOfsSquareX, i, 5, 3);
		s.y = getField(src, kOfsSquareY, i, 5, 3);
		s.block = getField(src, kOfsSquareBlock, i, 4, 4);
		s.flag = getField(src, kOfsSquareFlag, i, 2, 6);
		s.a = READ_LE_INT16(src + kOfsSquareA + i * 2);
		s.b = src[kOfsSquareB + i];
		s.c = READ_LE_INT16(src + kOfsSquareC + i * 2);
		level.setSquare(i, s);
	}
}

void DragonFormat::writeLevel(const BlockMaze &level, byte *dst) {
	enum {
		kBlocks = BlockMaze::kBlocks,
		kBlockSize = BlockMaze::kBlockSize
	};

	memset(dst, 0, BlockMaze::kDataSize);
	for (uint b = 0; b < kBlocks; ++b) {
		dst[kOfsBlockX + b] = level.blockX(b);
		dst[kOfsBlockY + b] = level.blockY(b);
		for (int bx = 0; bx < kBlockSize; ++bx) {
			for (int by = 0; by < kBlockSize; ++by) {
				orField(dst, kOfsEastWalls + (b * kBlockSize + bx) * 2, by, 8, 2, level.blockWall(b, bx, by, false));
				orField(dst, kOfsNorthWalls + (b * kBlockSize + bx) * 2, by, 8, 2, level.blockWall(b, bx, by, true));
			}
		}
		for (uint set = 0; set < BlockMaze::kAreaSets; ++set) {
			const uint offset = kOfsAreaSeeds + set * 64 + b * 2;
			for (uint n = 0; n < BlockMaze::kAreaSeeds; ++n) {
				int x, y;
				level.areaSeed(set, b, n, x, y);
				orField(dst, offset + 32, n, 5, 3, x);
				orField(dst, offset, n, 5, 3, y);
			}
		}
		for (uint t = 0; t < BlockMaze::kTablesOfBlock; ++t)
			orField(dst, kOfsEncounterTableOf + b * 2, t, 4, 4, level.encounterTableOf(b, t));
		dst[kOfsEncounterChance + b * 2] = level.encounterChance(b, 0);
		dst[kOfsEncounterChance + b * 2 + 1] = level.encounterChance(b, 1);
		orField(dst, kOfsNoMalor, b, 16, 1, level.noMalor(b) ? 1 : 0);
	}
	for (uint t = 0; t < BlockMaze::kEncounterTables; ++t) {
		for (uint f = 0; f < BlockMaze::kEncounterFields; ++f)
			WRITE_LE_INT16(dst + kOfsEncounterTables + (t * BlockMaze::kEncounterFields + f) * 2, level.encounterTable(t, f));
	}

	for (uint i = 0; i < BlockMaze::kSquares; ++i) {
		const BlockMaze::Square &s = level.square(i);
		orField(dst, kOfsSquareType, i, 4, 4, s.type);
		orField(dst, kOfsSquareX, i, 5, 3, s.x);
		orField(dst, kOfsSquareY, i, 5, 3, s.y);
		orField(dst, kOfsSquareBlock, i, 4, 4, s.block);
		orField(dst, kOfsSquareFlag, i, 2, 6, s.flag);
		WRITE_LE_INT16(dst + kOfsSquareA + i * 2, s.a);
		dst[kOfsSquareB + i] = s.b;
		WRITE_LE_INT16(dst + kOfsSquareC + i * 2, s.c);
	}
}

} // End of namespace Wizardry
