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

#include "wizardry/data/format/scenario_format.h"
#include "common/endian.h"
#include "wizardry/data/format/dragon_format.h"
#include "wizardry/data/format/pascal_format.h"

namespace Wizardry {

enum {
	kMonsterSize = 94,
	kMonsterNameBytes = 64,   // four names of 16 bytes in front on the Apple II
	kItemSize = 46,
	kItemNameBytes = 32,      // two names of 16 bytes in front on the Apple II
	kRewardSize = 168,
	kRewardEntries = 9,
	kRewardEntrySize = 18
};

// Item record offsets
enum {
	kOfsKind = 0,
	kOfsAlignment = 2,
	kOfsCursed = 4,
	kOfsSpecialPower = 6,
	kOfsChangeTo = 8,
	kOfsChangeChance = 10,
	kOfsPrice = 12,
	kOfsStock = 18,
	kOfsSpellPower = 20,
	kOfsClassUse = 22,
	kOfsHealPoints = 24,
	kOfsProtectVs = 26,
	kOfsResist = 28,
	kOfsArmorMod = 30,
	kOfsHitMod = 32,
	kOfsDamage = 34,
	kOfsSwings = 40,
	kOfsCriticalHits = 42,
	kOfsDoubleDamageVs = 44
};

ScenarioFormat *ScenarioFormat::create(GameType game) {
	switch (game) {
	case kWizardry4:
		return new DragonFormat(false);
	case kWizardry5:
		return new DragonFormat(true);
	default:
		return new PascalFormat(game == kWizardry2 || game == kWizardry3, itemBase(game));
	}
}

int16 ScenarioFormat::itemBase(GameType game) {
	// Wizardry III keeps the items carried as their number plus 1000
	return game == kWizardry3 ? 1000 : 0;
}

Dice3 ScenarioFormat::readDice(const byte *src) {
	const Dice3 d = { READ_LE_INT16(src), READ_LE_INT16(src + 2), READ_LE_INT16(src + 4) };
	return d;
}

int64 ScenarioFormat::readLong(const byte *src) {
	return READ_LE_UINT16(src) + READ_LE_UINT16(src + 2) * (int64)10000 +
		READ_LE_UINT16(src + 4) * (int64)100000000;
}

int64 ScenarioFormat::readSignedLong(const byte *src) {
	return READ_LE_INT16(src) + READ_LE_INT16(src + 2) * (int64)10000 +
		READ_LE_INT16(src + 4) * (int64)100000000;
}

void ScenarioFormat::loadLevels(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordMaze);
	// Wizardry IV pads the same layout to 1024 bytes
	if (type.count && type.recordSize < MazeLevel::kRecordSize) {
		data.unknownLayouts |= 1 << kRecordMaze;
		return;
	}
	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMaze, i);
		if (!src)
			break;
		data.levels.push_back(MazeLevel());
		PascalFormat::readLevel(src, data.levels.back());
	}
}

void ScenarioFormat::loadMonsters(const ScenarioFile &file, ScenarioData &data, bool keptExperience) {
	const ScenarioFile::Type &type = file.type(kRecordMonster);
	// Japanese Wizardry I keeps the four names in front, as on the Apple II;
	// the game takes them from its messages all the same
	const uint names = (type.recordSize == kMonsterSize + kMonsterNameBytes) ? kMonsterNameBytes : 0;
	if (type.recordSize != kMonsterSize + names) {
		data.unknownLayouts |= 1 << kRecordMonster;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordMonster, i);
		if (!src)
			break;
		src += names;

		Monster m;
		m.pictureId = READ_LE_INT16(src);
		m.groupSize = readDice(src + 2);
		m.hitDice = readDice(src + 8);
		m.monsterClass = READ_LE_INT16(src + 14);
		m.armorClass = READ_LE_INT16(src + 16);
		m.attackCount = READ_LE_INT16(src + 18);
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 20 + a * 6);
		m.levelDrain = READ_LE_INT16(src + 68);
		m.regeneration = READ_LE_INT16(src + 70);
		m.rewardWandering = READ_LE_INT16(src + 72);
		m.rewardLair = READ_LE_INT16(src + 74);
		m.partnerId = READ_LE_INT16(src + 76);
		m.partnerChance = READ_LE_INT16(src + 78);
		m.mageSpellLevel = READ_LE_INT16(src + 80);
		m.priestSpellLevel = READ_LE_INT16(src + 82);
		m.breathType = READ_LE_INT16(src + 86);
		m.magicResistance = READ_LE_INT16(src + 88);
		m.elementResist = READ_LE_UINT16(src + 90);
		m.flags = READ_LE_UINT16(src + 92);
		if (keptExperience)
			m.keptExperience = readSignedLong(src + 62);
		data.monsters.push_back(m);
	}
}

void ScenarioFormat::loadRewards(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordReward);
	if (type.recordSize != kRewardSize) {
		data.unknownLayouts |= 1 << kRecordReward;
		return;
	}
	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordReward, i);
		if (!src)
			break;
		Reward r;
		readReward(src, kRewardEntries, r);
		data.rewards.push_back(r);
	}
}

void ScenarioFormat::readReward(const byte *src, uint entries, Reward &r) {
	r.hasChest = (READ_LE_UINT16(src) & 1) != 0;
	r.traps = READ_LE_UINT16(src + 2);
	r.count = CLIP<int>(READ_LE_INT16(src + 4), 0, entries);
	for (uint e = 0; e < entries; ++e) {
		const byte *p = src + 6 + e * kRewardEntrySize;
		r.entries[e].chance = READ_LE_INT16(p);
		r.entries[e].isItem = READ_LE_INT16(p + 2);
		for (uint v = 0; v < 7; ++v)
			r.entries[e].values[v] = READ_LE_INT16(p + 4 + v * 2);
	}
}

void ScenarioFormat::loadItems(const ScenarioFile &file, ScenarioData &data) {
	const ScenarioFile::Type &type = file.type(kRecordItem);
	// Japanese Wizardry I keeps the two names in front, as on the Apple II
	const uint names = (type.recordSize == kItemSize + kItemNameBytes) ? kItemNameBytes : 0;
	if (type.recordSize != kItemSize + names) {
		data.unknownLayouts |= 1 << kRecordItem;
		return;
	}

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordItem, i);
		if (!src)
			break;
		src += names;

		Item item;
		item.kind = READ_LE_INT16(src + kOfsKind);
		item.alignment = READ_LE_INT16(src + kOfsAlignment);
		item.cursed = (READ_LE_UINT16(src + kOfsCursed) & 1) != 0;
		item.specialPower = READ_LE_INT16(src + kOfsSpecialPower);
		item.changeTo = READ_LE_INT16(src + kOfsChangeTo);
		item.changeChance = READ_LE_INT16(src + kOfsChangeChance);
		item.price = readLong(src + kOfsPrice);
		item.stock = READ_LE_INT16(src + kOfsStock);
		item.spellPower = READ_LE_INT16(src + kOfsSpellPower);
		item.classUse = READ_LE_UINT16(src + kOfsClassUse);
		item.healPoints = READ_LE_INT16(src + kOfsHealPoints);
		item.protectVs = READ_LE_UINT16(src + kOfsProtectVs);
		item.resist = READ_LE_UINT16(src + kOfsResist);
		item.armorMod = READ_LE_INT16(src + kOfsArmorMod);
		item.hitMod = READ_LE_INT16(src + kOfsHitMod);
		item.damage = readDice(src + kOfsDamage);
		item.swings = READ_LE_INT16(src + kOfsSwings);
		item.criticalHits = (READ_LE_UINT16(src + kOfsCriticalHits) & 1) != 0;
		item.doubleDamageVs = READ_LE_UINT16(src + kOfsDoubleDamageVs);
		data.items.push_back(item);
	}
}

void ScenarioFormat::loadCharacters(const ScenarioFile &file, ScenarioData &data, int16 itemBase) {
	const ScenarioFile::Type &type = file.type(kRecordCharacter);
	if (type.recordSize != Character::kRecordSize) {
		data.unknownLayouts |= 1 << kRecordCharacter;
		return;
	}
	for (uint i = 0; i < type.count; ++i) {
		const byte *src = file.record(kRecordCharacter, i);
		if (!src)
			break;
		data.characters.push_back(Character());
		data.characters.back().load(src, itemBase);
	}
}

void ScenarioFormat::loadExperience(const ScenarioFile &file, ScenarioData &data) {
	// Thirteen numbers for each class: what each level past 13 costs, then
	// the experience for levels 2 to 13
	const byte *src = file.record(kRecordExperience, 0);
	if (!src)
		return;
	for (uint c = 0; c < ScenarioData::kClasses; ++c) {
		for (uint n = 0; n < ScenarioData::kExperienceLevels; ++n)
			data.experience[c][n] = readLong(src + (c * ScenarioData::kExperienceLevels + n) * 6);
	}
	data.hasExperience = true;
}

bool ScenarioFormat::readPlayersWizardry5(const byte *src, uint size, uint count, ScenarioData &data) {
	data.characters.clear();
	if (!src || size < count * Character::kRecordSizeWizardry5)
		return false;
	for (uint i = 0; i < count; ++i) {
		data.characters.push_back(Character());
		data.characters.back().loadWizardry5(src + i * Character::kRecordSizeWizardry5);
	}
	return true;
}

} // End of namespace Wizardry
