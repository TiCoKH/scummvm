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

#include "common/debug.h"
#include "common/file.h"
#include "goldbox/data/pascal_string_buffer.h"
#include "goldbox/data/items/character_inventory.h"

namespace Goldbox {
namespace Data {
namespace Items {

bool CharacterInventory::loadFromStream(Common::SeekableReadStream &s,
        const RecordLayout &layout) {
    clear();

    // DOS 63 bytes; the Amiga record pads weight and value to even offsets.
    const int recSize = layout.alignWords ? 65 : 63;
    const int total = s.size();

    bool complete = (total % recSize) == 0;
    if (!complete) {
        debug(4, "CharacterInventory::loadFromStream: size=%d not multiple of recSize=%d",
              total, recSize);
    }

    while (s.pos() + recSize <= total) {
        CharacterItem it;
        RecordReader in(s, layout);

        it.name = in.readName(41);
        // --- dynamic fields at offsets 0x2A-0x3E ---
        it.nextAddress = in.readUint32();
        it.typeIndex   = in.readByte();
        it.nameCode1   = in.readByte();
        it.nameCode2   = in.readByte();
        it.nameCode3   = in.readByte();
        it.bonus       = in.readByte();
        it.saveBonus   = in.readByte();
        it.readied     = in.readByte();
        it.hidden      = in.readByte();
        it.cursed      = in.readByte();

        it.weight      = in.readUint16();
        it.stackSize   = in.readByte();
        it.value       = in.readUint16();

        it.effect1     = in.readByte();
        it.effect2     = in.readByte();
        it.effect3     = in.readByte();

        _items.push_back(it);
    }

    debug(4, "CharacterInventory::loadFromStream: loaded %u items",
          (unsigned)_items.size());
    return complete && !s.err();
}

bool CharacterInventory::load(const Common::String &filename,
        const RecordLayout &layout) {
    clear();

    Common::File file;
    if (!file.open(filename.c_str())) {
        debug(4, "CharacterInventory::load: missing .ITM file '%s'", filename.c_str());
        return false;  // no .ITM -> empty inventory
    }

    debug(4, "CharacterInventory::load: file '%s' size=%d",
          filename.c_str(), (int)file.size());

    loadFromStream(file, layout);
    file.close();
    return true;
}

bool CharacterInventory::save(const Common::String &filename,
        const RecordLayout &layout) const {
    Common::DumpFile file;
    if (!file.open(filename.c_str()))
        return false;

    for (const auto &it : _items) {
        RecordWriter out(file, layout);
        out.writeName(it.name, 41);

        out.writeUint32(it.nextAddress);
        out.writeByte(it.typeIndex);
        out.writeByte(it.nameCode1);
        out.writeByte(it.nameCode2);
        out.writeByte(it.nameCode3);
        out.writeByte(it.bonus);
        out.writeByte(it.saveBonus);
        out.writeByte(it.readied);
        out.writeByte(it.hidden);
        out.writeByte(it.cursed);

        out.writeUint16(it.weight);
        out.writeByte(it.stackSize);
        out.writeUint16(it.value);

        out.writeByte(it.effect1);
        out.writeByte(it.effect2);
        out.writeByte(it.effect3);
    }

    file.flush();
    file.close();
    return true;
}

void CharacterInventory::debugPrint() const {
    size_t i = 0;
    for (const CharacterItem &item : _items) {
        item.debugPrint(i);
        ++i;
    }
}

uint16 CharacterInventory::calcItemEncumbrance(const CharacterItem &item) {
    uint8 stack = item.stackSize == 0 ? 1 : item.stackSize;
    uint32 total = (uint32)item.weight * (uint32)stack;
    if (total > 0xFFFF)
        total = 0xFFFF;
    return (uint16)total;
}

bool CharacterInventory::meetsClassRestriction(const CharacterItem &item,
                                               const Rules &rules) {
    const uint8 mask = item.prop().classMask;
    if (mask == 0)
        return true;
    return (mask & rules.allowedClassMask) != 0;
}

uint16 CharacterInventory::totalEncumbrance() const {
    uint32 total = 0;
    for (const CharacterItem &item : _items) {
        total += calcItemEncumbrance(item);
        if (total > 0xFFFF)
            return 0xFFFF;
    }
    return (uint16)total;
}

bool CharacterInventory::canCarryItem(const CharacterItem &item,
                                      const Rules &rules) const {
    if (_items.size() >= rules.maxItems)
        return false;
    if (!meetsClassRestriction(item, rules))
        return false;

    if (rules.maxEncumbrance == 0)
        return true;

    int capacity = (int)rules.maxEncumbrance + rules.capacityModifier;
    if (capacity < 0)
        capacity = 0;

    uint32 total = (uint32)totalEncumbrance() + calcItemEncumbrance(item);
    return total <= (uint32)capacity;
}

void CharacterInventory::captureEquippedLegacyOffsets(
    const Common::Array<CharacterItem *> &equippedSlots,
    Common::Array<uint32> &offsetsOut) {
    offsetsOut.clear();
    offsetsOut.resize(equippedSlots.size());
    for (uint i = 0; i < equippedSlots.size(); ++i) {
        offsetsOut[i] = equippedSlots[i] ? equippedSlots[i]->nextAddress : 0;
    }
}

void CharacterInventory::remapEquippedByLegacyOffsets(
    Common::Array<CharacterItem *> *equippedSlots,
    const Common::Array<uint32> &offsets) {
    if (!equippedSlots)
        return;
    if (equippedSlots->size() != offsets.size())
        equippedSlots->resize(offsets.size());

    for (uint i = 0; i < offsets.size(); ++i) {
        if (offsets[i] == 0) {
            (*equippedSlots)[i] = nullptr;
            continue;
        }
        (*equippedSlots)[i] = findByLegacyAddress(offsets[i]);
    }
}

bool CharacterInventory::addItem(
    const CharacterItem &item, const Rules &rules,
    Common::Array<CharacterItem *> *equippedSlots) {
    if (!canCarryItem(item, rules))
        return false;

    Common::Array<uint32> offsets;
    if (equippedSlots)
        captureEquippedLegacyOffsets(*equippedSlots, offsets);

    _items.push_back(item);

    if (equippedSlots)
        remapEquippedByLegacyOffsets(equippedSlots, offsets);
    return true;
}

bool CharacterInventory::removeItem(
    CharacterItem *item,
    Common::Array<CharacterItem *> *equippedSlots) {
    if (!item) {
        debug(1, "CharacterInventory::removeItem: nil item pointer");
        return false;
    }

    Common::Array<uint32> offsets;
    if (equippedSlots)
        captureEquippedLegacyOffsets(*equippedSlots, offsets);

    if (equippedSlots) {
        for (uint i = 0; i < equippedSlots->size(); ++i) {
            if ((*equippedSlots)[i] == item) {
                if (item->cursed)
                    return false;
                break;
            }
        }
    }

    for (Common::List<CharacterItem>::iterator it = _items.begin();
            it != _items.end(); ++it) {
        if (&(*it) == item) {
            _items.erase(it);
            if (equippedSlots)
                remapEquippedByLegacyOffsets(equippedSlots, offsets);
            return true;
        }
    }

    debug(1, "CharacterInventory::removeItem: item not found in inventory");
    return false;
}

CharacterItem *CharacterInventory::findByLegacyAddress(uint32 legacyAddr) {
    for (CharacterItem &item : _items) {
        if (item.nextAddress == legacyAddr)
            return &item;
    }
    return nullptr;
}

const CharacterItem *CharacterInventory::findByLegacyAddress(
    uint32 legacyAddr) const {
    for (const CharacterItem &item : _items) {
        if (item.nextAddress == legacyAddr)
            return &item;
    }
    return nullptr;
}

void CharacterInventory::recomputeEquippedTotals(
    const Common::Array<CharacterItem *> &equippedSlots,
    uint8 *handsUsed, uint8 *saveBonus) const {
    int hands = 0;
    int saves = 0;

    for (uint i = 0; i < equippedSlots.size(); ++i) {
        const CharacterItem *item = equippedSlots[i];
        if (!item)
            continue;
        const ItemProperty &prop = item->prop();
        hands += prop.hands;
        saves += item->saveBonus;
        if (hands > 255)
            hands = 255;
        if (saves > 255)
            saves = 255;
    }

    if (handsUsed)
        *handsUsed = (uint8)hands;
    if (saveBonus)
        *saveBonus = (uint8)saves;
}

void CharacterInventory::clearMemorizedSpellFlagsOnEligibleItems() {
    for (CharacterItem &item : _items) {
        if (item.shouldClearMemorizedSpellFlags())
            item.clearMemorizedSpellFlags();
    }
}

bool CharacterInventory::consumeItemUse(CharacterItem &item,
        Common::Array<CharacterItem *> *equippedSlots) {
    if (item.effect1 == 0)
        return false;
    if (item.stackSize < 2) {
        --item.effect1;
        if (item.effect1 == 0)
            return removeItem(&item, equippedSlots);
    } else {
        --item.stackSize;
    }
    return false;
}

bool CharacterInventory::removeEffectTag(CharacterItem &item, uint8 tag,
        Common::Array<CharacterItem *> *equippedSlots) {
    uint8 *effects[3] = { &item.effect1, &item.effect2, &item.effect3 };
    int matchIndex = -1;
    for (int i = 0; i < 3; ++i) {
        if ((*effects[i] & 0x7F) == (tag & 0x7F))
            matchIndex = i;
    }
    if (matchIndex < 0)
        return false;

    *effects[matchIndex] = 0;
    if (item.nameCode2 > 0)
        --item.nameCode2;

    if (item.nameCode2 < 0xD2)
        return removeItem(&item, equippedSlots);

    return false;
}

bool CharacterInventory::equipItem(
    CharacterItem *item, Slot slot,
    Common::Array<CharacterItem *> &equippedSlots,
    uint8 *handsUsed, uint8 *saveBonus) {
    if (!item)
        return false;

    if (equippedSlots.size() != (uint)Slot::SLOT_COUNT)
        equippedSlots.resize((uint)Slot::SLOT_COUNT);

    const ItemProperty &prop = item->prop();
    // slotID values outside the valid slot range indicate held magic items
    // (wands, rods, staves, etc.) that equip to S_MAIN_HAND.
    const Slot itemSlot = (prop.slotID < (uint8)Slot::SLOT_COUNT)
        ? static_cast<Slot>(prop.slotID)
        : Slot::S_MAIN_HAND;

    if (itemSlot == Slot::S_NONE)
        return false;
    if (itemSlot != slot)
        return false;

    const uint slotIndex = (uint)slot;

    // If item is already equipped elsewhere, unequip it first.
    for (uint i = 0; i < equippedSlots.size(); ++i) {
        if (equippedSlots[i] == item && i != slotIndex) {
            if (!unequipItem((Slot)i, equippedSlots, handsUsed, saveBonus))
                return false;
        }
    }

    // Unequip current item in slot, unless cursed
    if (equippedSlots[slotIndex]) {
        if (!unequipItem(slot, equippedSlots, handsUsed, saveBonus))
            return false;
    }

    // Off-hand cannot be equipped if main hand is two-handed
    if (slot == Slot::S_OFF_HAND) {
        CharacterItem *main = equippedSlots[(uint)Slot::S_MAIN_HAND];
        if (main && main->prop().hands == 2)
            return false;
    }

    // If two-handed, ensure off-hand is empty
    if (prop.hands == 2) {
        if (equippedSlots[(uint)Slot::S_OFF_HAND]) {
            if (!unequipItem(Slot::S_OFF_HAND, equippedSlots,
                             handsUsed, saveBonus))
                return false;
        }
    }

    equippedSlots[slotIndex] = item;
    item->readied = 1;

    recomputeEquippedTotals(equippedSlots, handsUsed, saveBonus);
    return true;
}

bool CharacterInventory::unequipItem(
    Slot slot, Common::Array<CharacterItem *> &equippedSlots,
    uint8 *handsUsed, uint8 *saveBonus) {
    if (equippedSlots.size() != (uint)Slot::SLOT_COUNT)
        equippedSlots.resize((uint)Slot::SLOT_COUNT);

    const uint slotIndex = (uint)slot;
    CharacterItem *item = equippedSlots[slotIndex];
    if (!item)
        return true;

    if (item->cursed)
        return false;

    equippedSlots[slotIndex] = nullptr;
    item->readied = 0;

    recomputeEquippedTotals(equippedSlots, handsUsed, saveBonus);
    return true;
}

void CharacterInventory::appendCopy(const CharacterItem &sourceItem) {
    _items.push_back(sourceItem);
    _items.back().nextAddress = 0;
}

bool CharacterInventory::halveItem(CharacterItem *item) {
    if (!item)
        return false;

    const uint8 originalStack = item->stackSize;
    const uint8 halfStack = originalStack / 2;

    if (halfStack == 0)
        return false;

    // Find the item's position in the list.
    Common::List<CharacterItem>::iterator it = _items.begin();
    while (it != _items.end() && &(*it) != item)
        ++it;
    if (it == _items.end())
        return false;

    // Build the split copy, then insert it directly after the original.
    CharacterItem splitItem = *item;
    splitItem.stackSize = halfStack;
    splitItem.readied = 0;

    item->stackSize = originalStack - halfStack;

    ++it;
    _items.insert(it, splitItem);
    return true;
}

void CharacterInventory::joinItem(CharacterItem *item) {
    if (!item)
        return;

    CharacterItem *accumulator = item;
    unsigned currentStack = item->stackSize;

    Common::List<CharacterItem>::iterator it = _items.begin();
    while (it != _items.end()) {
        CharacterItem *candidate = &(*it);
        ++it; // advance before possible removal

        if (candidate == accumulator || candidate->stackSize == 0)
            continue;

        if (*candidate != *accumulator || candidate->effect1 >= 2)
            continue;

        const unsigned combined = currentStack + candidate->stackSize;
        if (combined < 256) {
            currentStack = combined;
            // Remove candidate without invalidating our pre-advanced iterator.
            for (Common::List<CharacterItem>::iterator ri = _items.begin();
                    ri != _items.end(); ++ri) {
                if (&(*ri) == candidate) {
                    _items.erase(ri);
                    break;
                }
            }
        } else {
            accumulator->stackSize = 0xFF;
            currentStack = combined - 0xFF;
            accumulator = candidate;
        }
    }

    accumulator->stackSize = static_cast<uint8>(currentStack);
}

} // namespace Items
} // namespace Data
} // namespace Goldbox
