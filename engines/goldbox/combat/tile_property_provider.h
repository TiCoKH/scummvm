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

#ifndef GOLDBOX_COMBAT_TILE_PROPERTY_PROVIDER_H
#define GOLDBOX_COMBAT_TILE_PROPERTY_PROVIDER_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Combat {

/**
 * Tile property entry describing passability and obstacle type.
 *
 * Game-specific tile property tables map tile indices to their
 * combat-relevant attributes (passability, blocking behavior).
 */
struct TileProp {
    int8  passable;       // movement cost: 0x01 = walkable, -1 (0xFF) = blocked/impassable
    uint8 terrainHeight;  // obstacle height for LOS: low obstacles (e.g. bush) don't block spells/projectiles
    uint8 obstacleWidth;  // obstacle width: 0x02 = full-width wall, 0x00 = half-width (e.g. door)
    uint8 blockID;        // graphic/sprite block ID
};

/**
 * Abstract interface for querying tile properties during combat.
 *
 * Each game provides its own implementation with game-specific
 * tile property tables. The combat system and tilemap renderer
 * query this interface rather than owning the data directly.
 */
class TilePropertyProvider {
public:
    virtual ~TilePropertyProvider() {}

    /** Number of entries in the tile property table. */
    virtual int getTilePropCount() const = 0;

    /** Get tile property by index. Returns nullptr if out of range. */
    virtual const TileProp *getTileProp(int index) const = 0;

    // Raw values of the tiles the fight itself puts down; Pool's by default.
    virtual uint8 stinkingCloudTile() const { return 0x1E; }
    virtual uint8 corpseTile() const { return 0x1F; }
    /** A petrified member; the corpse tile where the game has none. */
    virtual uint8 petrifiedTile() const { return corpseTile(); }
    /** A deadly cloud, or 0 for none. */
    virtual uint8 cloudkillTile() const { return 0; }
    /** A fireball waiting to go off, or 0 for none. */
    virtual uint8 delayedBlastTile() const { return 0; }

    /** Whether a stinking cloud hides the terrain under a larger creature. */
    virtual bool cloudHidesTerrain() const { return true; }

    /** Number of dungeon tile pictures. */
    virtual int getDungeonTileCount() const { return 25; }

    /** Whether plants and rubble are scattered over the open floor. */
    virtual bool scattersFloorTiles() const { return true; }

    /** Tiles for the decorated cells of a map: the middle and its sides. */
    struct FloorDecoration {
        uint8 floorGfx;     // the picture of plain floor
        uint8 centerTile;
        uint8 sideTile;
        uint8 eventFlag;    // the map event bit that marks such a cell
    };
    /** The decoration, or nullptr when the game has none. */
    virtual const FloorDecoration *floorDecoration() const { return nullptr; }

    uint8 bodyTile(bool petrified) const {
        return petrified ? petrifiedTile() : corpseTile();
    }

    /** Whether a raw tile shows a member lying on the ground. */
    bool isBodyTile(uint8 rawTile) const {
        return rawTile != 0 && (rawTile == corpseTile() || rawTile == petrifiedTile());
    }

    /** Convenience: check if a 1-based raw tile value is impassable. */
    bool isImpassable(uint8 rawTile) const {
        if (rawTile == 0 || rawTile > getTilePropCount())
            return true;
        const TileProp *prop = getTileProp(rawTile - 1);
        return prop && prop->passable == -1;
    }

    /** Convenience: get blockID for a 0-based tile index. Returns 0xFF on failure. */
    uint8 getGfxID(int index) const {
        const TileProp *prop = getTileProp(index);
        return prop ? prop->blockID : 0xFF;
    }
};

} // namespace Combat
} // namespace Goldbox

#endif // GOLDBOX_COMBAT_TILE_PROPERTY_PROVIDER_H
