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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_TOWNS_TILES_H
#define ULTIMA_ULTIMA1_GFX_FMT_TOWNS_TILES_H

#include "common/array.h"
#include "ultima/shared/fmt/towns_map_tiles.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/** Map tiles and sprites of the FM Towns version */
class TownsTiles : public Shared::TownsMapTiles {
public:
	TownsTiles() : TownsMapTiles(2 * kTilesPerSet, true) {}

	bool load();

	void drawTile(byte *dest, int pitch, int tile) const;

protected:
	const byte *getSpriteImage(int sprite) const override;

private:
	Common::Array<byte> _mapTiles;
	Common::Array<byte> _sprites;		// Both sprite sets
};

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
