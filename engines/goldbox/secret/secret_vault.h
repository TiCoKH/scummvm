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
#ifndef GOLDBOX_SECRET_SECRET_VAULT_H
#define GOLDBOX_SECRET_SECRET_VAULT_H

namespace Common {
class Path;
}

namespace Goldbox {

namespace Runtime {
class TreasurePool;
}

namespace Secret {

/**
 * Read vault.dat, the money and items the party stored, into the pool. An
 * empty vault when there is no file; false for a damaged one.
 */
bool loadVault(const Common::Path &dir, Runtime::TreasurePool &pool);
bool saveVault(const Common::Path &dir, const Runtime::TreasurePool &pool);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_VAULT_H
