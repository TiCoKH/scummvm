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

#ifndef GOLDBOX_COMBAT_CLOUD_EFFECT_MANAGER_H
#define GOLDBOX_COMBAT_CLOUD_EFFECT_MANAGER_H

#include "common/list.h"
#include "common/scummsys.h"
#include "goldbox/core/coords.h"

namespace Goldbox {
namespace Data {
class PlayerCharacter;
namespace Effects {
class EffectHostBridge;
} // namespace Effects
} // namespace Data

namespace Combat {

/** What lies on the field; painted in this order, later ones on top. */
enum CloudKind : uint8 {
    kCloudKill,         // the center and its 8 neighbours
    kCloudStinking,     // the center, E, SE and S
    kCloudDelayedBlast, // the center only
    kCloudKindCount
};

/**
 * Persistent state for one active cloud.
 *
 * The cloud occupies up to 9 cells around its center (see CloudKind).
 * Cells blocked by impassable tiles are inactive (activeTile[i] == false).
 *
 * Power byte encoding: bits 0-3 = casting level, bits 4-7 = cloudIndex.
 * Both nibbles max at 15, preserving original behaviour.
 */
struct CloudEffect {
    static const int kMaxCells = 9;

    CloudKind kind;
    Data::PlayerCharacter *owner;
    TilePos center;
    uint8 cloudIndex;       // owner-relative index (effect power >> 4)
    uint8 savedTile[kMaxCells];     // original map tile under each cell before cloud placed
    uint8 occupantIcon[kMaxCells];  // combatant/terrain icon saved at each cell
    bool  activeTile[kMaxCells];    // true if cell is cloud-affected (not impassable)

    CloudEffect()
        : kind(kCloudStinking), owner(nullptr), center(), cloudIndex(0) {
        for (int i = 0; i < kMaxCells; ++i) {
            savedTile[i]    = 0;
            occupantIcon[i] = 0;
            activeTile[i]   = false;
        }
    }
};

/**
 * Manages all active clouds during combat.
 *
 * Lives as a member of CombatGlobals and is exposed via CombatContext::clouds.
 * Mirrors the original PTR_CLOUD_EFF_HANDLER linked list, using
 * Common::List to preserve the original traversal semantics.
 *
 * Responsibilities:
 *   - Allocate a cloud record and paint the initial tile overlay (create)
 *   - Restore tiles and rebuild overlays when a cloud expires (expire)
 *   - Answer queries used by the spell handler (countOwnedBy, findAtTile)
 */
class CloudEffectManager {
public:
    // Pool's tiles for the cloud and a downed member; the map's
    // TilePropertyProvider gives the game's own.
    static const uint8 kTileCloud  = 0x1E;
    static const uint8 kTileDowned = 0x1F;  // matches CombatantTable::TILE_DOWNED_MEMBER

    void reset();

    /**
     * Called by Spell_ID34_StinkingCloud.
     * Samples the cells around the center, saves their tiles, paints the
     * cloud on active cells, and appends the record.
     * Returns the cloudIndex assigned to this cloud (= countOwnedBy before insert).
     * Resolves BattlefieldMap and CombatantTable via g_engine->getCombatContext().
     */
    uint8 create(Data::PlayerCharacter *owner, TilePos center,
                 CloudKind kind = kCloudStinking);

    /**
     * Called by the E_IN_STINKING_CLOUD EFF_REMOVE handler.
     * Posts the expiry message via bridge, restores tiles, removes the
     * cloud record, then repaints all remaining clouds.
     * Resolves BattlefieldMap and CombatantTable via g_engine->getCombatContext().
     */
    void expire(Data::PlayerCharacter *owner, uint8 cloudIndex,
                Data::Effects::EffectHostBridge *bridge,
                CloudKind kind = kCloudStinking);

    /** Number of clouds of one kind currently owned by this character. */
    uint8 countOwnedBy(const Data::PlayerCharacter *owner,
                       CloudKind kind = kCloudStinking) const;

    /** The owner's cloud of this kind and index, or nullptr. */
    const CloudEffect *find(const Data::PlayerCharacter *owner,
                            uint8 cloudIndex, CloudKind kind) const;

    const Common::List<CloudEffect> &clouds() const { return _clouds; }

    /** Whether one of the cloud's active cells is pos. */
    bool covers(const CloudEffect &cloud, TilePos pos) const;

    static int cellCount(CloudKind kind);
    /** The position of a cell; it may lie outside the field. */
    static void getCellPos(const CloudEffect &c, int cell, TilePos &out);

    /**
     * Find the first cloud whose active cells include (x, y).
     * Optionally excludes one entry (used during create to skip self).
     */
    const CloudEffect *findAtTile(TilePos pos,
                                  const CloudEffect *exclude = nullptr) const;

    bool isEmpty() const { return _clouds.empty(); }

private:
    Common::List<CloudEffect> _clouds;

    void rebuildOverlays() const;
};

} // namespace Combat
} // namespace Goldbox

#endif // GOLDBOX_COMBAT_CLOUD_EFFECT_MANAGER_H
