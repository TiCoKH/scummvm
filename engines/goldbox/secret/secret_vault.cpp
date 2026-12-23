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
#include "goldbox/secret/secret_vault.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/gen2/gen2_saves.h"
#include "goldbox/runtime/treasure_pool.h"
#include "goldbox/secret/secret_saves.h"

namespace Goldbox {
namespace Secret {

namespace {

// Seven 32-bit coin counts, then the items as in an items file.
const char *const kVaultFile = "VAULT.DAT";
const uint32 kCoinsSize = 4 * Data::VALUABLE_COUNT;

} // namespace

bool loadVault(const Common::Path &dir, Runtime::TreasurePool &pool) {
	pool.clear();
	Common::FSNode node = Gen2::findFile(dir, kVaultFile);
	if (!node.exists())
		return true;
	Common::ScopedPtr<Common::SeekableReadStream> in(node.createReadStream());
	if (!in || in->size() < (int64)kCoinsSize)
		return false;

	uint32 coins[Data::VALUABLE_COUNT];
	for (uint i = 0; i < ARRAYSIZE(coins); ++i)
		coins[i] = in->readUint32LE();
	Common::ScopedPtr<Common::SeekableReadStream> records(
		in->readStream((uint32)in->size() - kCoinsSize));
	Data::Items::CharacterInventory stored;
	if (in->err() || !records || !loadItems(*records, stored))
		return false;

	for (uint i = 0; i < ARRAYSIZE(coins); ++i)
		pool.setCoinWide((Data::ValuableType)i, coins[i]);
	for (const Data::Items::CharacterItem &item : stored.items())
		pool.depositItem(item);
	return true;
}

bool saveVault(const Common::Path &dir, const Runtime::TreasurePool &pool) {
	Common::ScopedPtr<Common::WriteStream> out(
		Gen2::findFile(dir, kVaultFile).createWriteStream());
	if (!out)
		return false;
	for (uint i = 0; i < Data::VALUABLE_COUNT; ++i)
		out->writeUint32LE(pool.coinWide((Data::ValuableType)i));

	// The pool shows its last item first.
	Data::Items::CharacterInventory stored;
	for (uint i = pool.items().size(); i > 0; --i)
		stored.items().push_back(pool.items()[i - 1]);
	saveItems(*out, stored);
	return out->flush() && !out->err();
}

} // namespace Secret
} // namespace Goldbox
