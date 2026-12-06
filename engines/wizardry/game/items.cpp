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

#include "common/endian.h"
#include "wizardry/game/items.h"

namespace Wizardry {

enum {
	kOfsKind = 0,
	kOfsAlignment = 2,
	kOfsCursed = 4,
	kOfsSpecialPower = 6,
	kOfsChangeTo = 8,
	kOfsChangeChance = 10,
	kOfsHealPoints = 24,
	kOfsProtectVs = 26,
	kOfsResist = 28,
	kOfsArmorMod = 30,
	kOfsHitMod = 32,
	kOfsDamage = 34,
	kOfsSwings = 40,
	kOfsCriticalHits = 42,
	kOfsDoubleDamageVs = 44,
	kOfsPrice = 12,   // three words of four decimal digits, lowest first
	kOfsStock = 18,
	kOfsSpellPower = 20,
	kOfsClassUse = 22
};

// Wizardry V: words 4 and 16 are not read yet
enum {
	kOfs5Kind = 0,
	kOfs5Alignment = 2,
	kOfs5Flags = 4,        // 1 cursed, 2 critical hits, 4 identified when found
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
	kOfs5ResistChance = 54,
	kOfs5Range = 56
};

// Three words of four decimal digits, lowest first
static int64 readLong(const byte *src) {
	return READ_LE_UINT16(src) + READ_LE_UINT16(src + 2) * (int64)10000 +
		READ_LE_UINT16(src + 4) * (int64)100000000;
}

bool ItemList::load(const ScenarioFile &scenario) {
	_items.clear();

	const ScenarioFile::Type &type = scenario.type(kRecordItem);
	if (type.recordSize == Item::kRecordSizeWizardry5)
		return loadWizardry5(scenario);
	// Japanese Wizardry I keeps the two names in front, as on the Apple II
	const uint names = (type.recordSize == Item::kRecordSize + Item::kNameBytes) ? Item::kNameBytes : 0;
	if (type.recordSize != Item::kRecordSize + names)
		return false;

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = scenario.record(kRecordItem, i);
		if (!src)
			break;
		src += names;

		Item item;
		item.kind = READ_LE_INT16(src + kOfsKind);
		item.cursed = (READ_LE_UINT16(src + kOfsCursed) & 1) != 0;
		item.price = readLong(src + kOfsPrice);
		item.stock = READ_LE_INT16(src + kOfsStock);
		item.spellPower = READ_LE_INT16(src + kOfsSpellPower);
		item.classUse = READ_LE_UINT16(src + kOfsClassUse);
		item.alignment = READ_LE_INT16(src + kOfsAlignment);
		item.specialPower = READ_LE_INT16(src + kOfsSpecialPower);
		item.changeTo = READ_LE_INT16(src + kOfsChangeTo);
		item.changeChance = READ_LE_INT16(src + kOfsChangeChance);
		item.healPoints = READ_LE_INT16(src + kOfsHealPoints);
		item.protectVs = READ_LE_UINT16(src + kOfsProtectVs);
		item.resist = READ_LE_UINT16(src + kOfsResist);
		item.armorMod = READ_LE_INT16(src + kOfsArmorMod);
		item.hitMod = READ_LE_INT16(src + kOfsHitMod);
		item.damage.count = READ_LE_INT16(src + kOfsDamage);
		item.damage.sides = READ_LE_INT16(src + kOfsDamage + 2);
		item.damage.bonus = READ_LE_INT16(src + kOfsDamage + 4);
		item.swings = READ_LE_INT16(src + kOfsSwings);
		item.criticalHits = (READ_LE_UINT16(src + kOfsCriticalHits) & 1) != 0;
		item.doubleDamageVs = READ_LE_UINT16(src + kOfsDoubleDamageVs);
		_items.push_back(item);
	}

	return true;
}

bool ItemList::loadWizardry5(const ScenarioFile &scenario) {
	const uint count = scenario.type(kRecordItem).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = scenario.record(kRecordItem, i);
		if (!src)
			break;

		Item item;
		const uint flags = READ_LE_UINT16(src + kOfs5Flags);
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
		item.damage.count = READ_LE_INT16(src + kOfs5Damage);
		item.damage.sides = READ_LE_INT16(src + kOfs5Damage + 2);
		item.damage.bonus = READ_LE_INT16(src + kOfs5Damage + 4);
		item.swings = READ_LE_INT16(src + kOfs5Swings);
		item.doubleDamageVs = READ_LE_UINT16(src + kOfs5DoubleDamageVs);
		item.resistChance[0] = src[kOfs5ResistChance];
		item.resistChance[1] = src[kOfs5ResistChance + 1];
		item.range = READ_LE_INT16(src + kOfs5Range);
		_items.push_back(item);
	}

	return true;
}

bool ItemList::synchronize(Common::Serializer &s) {
	uint16 count = _items.size();
	s.syncAsUint16LE(count);
	if (count != _items.size())
		return false;

	for (uint i = 0; i < count; ++i)
		s.syncAsSint16LE(_items[i].stock);

	return true;
}

} // End of namespace Wizardry
