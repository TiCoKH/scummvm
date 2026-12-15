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

#include "common/savefile.h"
#include "common/system.h"
#include "wizardry/game/transfer.h"
#include "wizardry/detection.h"
#include "wizardry/game/block_spells.h"

namespace Wizardry {

const char *const TransferFile::kFileName = "wizardry-tomove.dat";

namespace {

enum {
	kVersion = 2,
	kFirstVersion = 1,
	kNameBytes = 16,
	kPasswordWord = 8,
	kAttributeWord = 22,
	kAttributeBits = 5,
	kAttributesPerWord = 3,
	kSlotsWizardry5 = 114,   // the mage's bytes, then the priest's
	kSlotsPriestWizardry5 = 122,
	kSpellLevels = 7
};

/** GAMEUTIL 19: each attribute's least for a race, from human on */
const char *const kRaceLeast[] = {
	"885889", "7::696", ":7::56", "77:8:7", "5776:?"
};

uint16 word(const byte *r, uint n) {
	return READ_LE_UINT16(r + n * 2);
}

void setWord(byte *r, uint n, uint16 value) {
	WRITE_LE_UINT16(r + n * 2, value);
}

/** SAS 15: the string, and nothing after it */
void copyString(byte *dst, const byte *src) {
	memcpy(dst, src, MIN<uint>(src[0], kNameBytes - 1) + 1);
}

const char kMagic[4] = { 'W', 'Z', 'M', 'V' };

} // End of anonymous namespace

bool TransferFile::load() {
	_entries.clear();

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (!saves->exists(kFileName))
		return true;

	Common::InSaveFile *in = saves->openForLoading(kFileName);
	if (!in)
		return false;

	char magic[4];
	bool ok = in->read(magic, 4) == 4 && !memcmp(magic, kMagic, 4);
	const uint version = ok ? in->readUint16LE() : 0;
	const uint count = ok ? in->readUint16LE() : 0;
	ok = ok && version >= kFirstVersion && version <= kVersion && count <= kMaxEntries;

	for (uint i = 0; ok && i < count; ++i) {
		Entry e;
		e.game = in->readByte();
		in->readByte();
		if (version >= 2 && e.game == kWizardry5) {
			byte record[Character::kRecordSizeWizardry5];
			ok = in->read(record, sizeof(record)) == sizeof(record);
			e.character.loadWizardry5(record);
		} else {
			byte record[Character::kRecordSize];
			ok = in->read(record, sizeof(record)) == sizeof(record);
			e.character.load(record);
		}
		_entries.push_back(e);
	}

	ok = ok && !in->err();
	delete in;
	if (!ok)
		_entries.clear();
	return ok;
}

bool TransferFile::save() const {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (_entries.empty())
		return !saves->exists(kFileName) || saves->removeSavefile(kFileName);

	// Not compressed, so that it can be copied by hand between save folders
	Common::OutSaveFile *out = saves->openForSaving(kFileName, false);
	if (!out)
		return false;

	out->write(kMagic, 4);
	out->writeUint16LE(kVersion);
	out->writeUint16LE(_entries.size());
	for (const Entry &e : _entries) {
		Character c = e.character;
		out->writeByte(e.game);
		out->writeByte(0);
		if (e.game == kWizardry5) {
			byte record[Character::kRecordSizeWizardry5];
			c.saveWizardry5(record);
			out->write(record, sizeof(record));
		} else {
			byte record[Character::kRecordSize];
			c.save(record);
			out->write(record, sizeof(record));
		}
	}

	out->finalize();
	const bool ok = !out->err();
	delete out;
	return ok;
}

Character TransferFile::toWizardry5(const Character &c, Dice &dice) {
	Character from = c;
	byte s[Character::kRecordSize];
	from.save(s);
	byte v[Character::kRecordSizeWizardry5] = {};

	copyString(v, s);
	copyString(v + kPasswordWord * 2, s + kPasswordWord * 2);
	setWord(v, 16, word(s, 17));   // race
	setWord(v, 17, word(s, 18));   // class
	setWord(v, 18, word(s, 21));   // alignment
	setWord(v, 20, word(s, 20));   // status
	setWord(v, 21, word(s, 19));   // age
	setWord(v, 22, word(s, 22));
	setWord(v, 23, word(s, 23));

	// GAMEUTIL 20: halfway down to the race's least
	const uint race = word(v, 16);
	if (race >= 1 && race <= ARRAYSIZE(kRaceLeast)) {
		for (uint i = 0; i < kAttributeCount; ++i) {
			const uint w = kAttributeWord + i / kAttributesPerWord;
			const uint shift = (i % kAttributesPerWord) * kAttributeBits;
			const int least = kRaceLeast[race - 1][i] - '0';
			int value = (word(v, w) >> shift) & 0x1f;
			value = MAX(value, least);
			value = (value - least) / 2 + least;
			setWord(v, w, (word(v, w) & ~(0x1f << shift)) | (value << shift));
		}
	}

	setWord(v, 24, word(s, 24));   // saving throws
	setWord(v, 25, word(s, 25));
	setWord(v, 49, 1);             // the highest level
	setWord(v, 50, 1);             // level

	const uint type = word(v, 17);
	uint hp = 0;
	switch (type) {
	case kClassFighter:
	case kClassLord:
		hp = 7 + dice.roll(4);
		break;
	case kClassMage:
		hp = 4;
		break;
	case kClassPriest:
		hp = 5 + dice.roll(4);
		break;
	case kClassThief:
	case kClassBishop:
		hp = 5 + dice.roll(3);
		break;
	case kClassSamurai:
		hp = 6 + dice.roll(6) + dice.roll(6);
		break;
	case kClassNinja:
		hp = 8;
		break;
	default:
		break;
	}
	setWord(v, 51, hp);
	setWord(v, 52, hp);

	setWord(v, 65, 1);
	setWord(v, 66, 10);            // armour class
	setWord(v, 70, type == kClassNinja ? 1 : 0);
	setWord(v, 71, 1);             // swings
	setWord(v, 72, 2);             // damage dice
	setWord(v, 73, 2);

	// KATINO and HALITO, or DIOS and BADIOS, with two of the first level
	Character spells;
	spells.loadWizardry5(v);
	if (type == kClassMage || type == kClassBishop) {
		spells.learnSpellWizardry5(BlockSpells::kKatino);
		spells.learnSpellWizardry5(BlockSpells::kHalito);
		spells.saveWizardry5(v);
		v[kSlotsWizardry5] = 2;
	} else if (type == kClassPriest) {
		spells.learnSpellWizardry5(BlockSpells::kDios);
		spells.learnSpellWizardry5(BlockSpells::kBadios);
		spells.saveWizardry5(v);
		v[kSlotsPriestWizardry5] = 2;
	}

	// The class's weapon and armour, known but not equipped
	static const uint16 kStartItems[][2] = {
		{ 7, 16 }, { 4, 15 }, { 5, 15 }, { 6, 16 }, { 5, 15 }, { 7, 16 }, { 7, 16 }
	};
	if (type < ARRAYSIZE(kStartItems)) {
		for (uint i = 0; i < 2; ++i) {
			setWord(v, 30 + i * 2, kStartItems[type][i]);
			setWord(v, 31 + i * 2, 1 << 1);
		}
		setWord(v, 29, 2);
	}

	setWord(v, 86, word(s, 103));  // honours

	Character result;
	result.loadWizardry5(v);
	return result;
}

Character TransferFile::fromWizardry5(const Character &c) {
	Character from = c;
	byte v[Character::kRecordSizeWizardry5];
	from.saveWizardry5(v);
	byte s[Character::kRecordSize] = {};

	copyString(s, v);
	copyString(s + kPasswordWord * 2, v + kPasswordWord * 2);
	setWord(s, 17, word(v, 16));   // race
	setWord(s, 18, word(v, 17));   // class
	setWord(s, 21, word(v, 18));   // alignment
	setWord(s, 20, word(v, 20));   // status
	setWord(s, 19, word(v, 21));   // age
	for (uint i = 0; i < 4; ++i)   // attributes, saving throws
		setWord(s, 22 + i, word(v, 22 + i));
	for (uint i = 0; i < 3; ++i)   // experience
		setWord(s, 62 + i, word(v, 46 + i));
	for (uint i = 0; i < 4; ++i)   // highest level, level, hit points
		setWord(s, 65 + i, word(v, 49 + i));

	setWord(s, 87, 1);
	setWord(s, 88, 10);            // armour class
	setWord(s, 90, word(v, 17) == kClassNinja ? 1 : 0);
	setWord(s, 91, 1);
	setWord(s, 92, 2);
	setWord(s, 93, 2);
	for (uint i = 0; i < kSpellLevels; ++i) {
		setWord(s, 73 + i, v[kSlotsWizardry5 + i]);
		setWord(s, 80 + i, v[kSlotsPriestWizardry5 + i]);
	}
	setWord(s, 103, word(v, 86));  // honours

	Character result;
	result.load(s);
	return result;
}

} // End of namespace Wizardry
