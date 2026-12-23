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

#include "goldbox/combat/cloud_effect_manager.h"

#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/core/direction.h"
#include "goldbox/runtime/effect_host_bridge.h"
#include "goldbox/engine.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Combat {

static Direction cellDirection(CloudKind kind, int cell) {
    static const Direction kStinkingCells[4] = { DIR_NONE, DIR_E, DIR_SE, DIR_S };
    switch (kind) {
    case kCloudKill:
        return (Direction)cell;
    case kCloudDelayedBlast:
        return DIR_NONE;
    default:
        return kStinkingCells[cell];
    }
}

static uint8 cloudTileOf(const BattlefieldMap &map, CloudKind kind) {
    const TilePropertyProvider *props = map.getTilePropertyProvider();
    if (!props)
        return (uint8)CloudEffectManager::kTileCloud;
    switch (kind) {
    case kCloudKill:
        return props->cloudkillTile();
    case kCloudDelayedBlast:
        return props->delayedBlastTile();
    default:
        return props->stinkingCloudTile();
    }
}

static bool isCloudTile(const BattlefieldMap &map, uint8 rawTile) {
    for (int kind = 0; kind < kCloudKindCount; ++kind) {
        if (rawTile != 0 && rawTile == cloudTileOf(map, (CloudKind)kind))
            return true;
    }
    return false;
}

void CloudEffectManager::reset() {
    _clouds.clear();
}

uint8 CloudEffectManager::create(Data::PlayerCharacter *owner,
                                 TilePos center, CloudKind kind) {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return 0;

    BattlefieldMap &map = ctx->map;

    CloudEffect cloud;
    cloud.kind       = kind;
    cloud.owner      = owner;
    cloud.center     = center;
    cloud.cloudIndex = countOwnedBy(owner, kind);

    const TilePropertyProvider *props = map.getTilePropertyProvider();
    const uint8 cloudTile = cloudTileOf(map, kind);

    for (int dir = 0; dir < cellCount(kind); ++dir) {
        TilePos cell;
        getCellPos(cloud, dir, cell);
        if (!CombatContext::isValidTilePos(cell))
            continue;

        const uint8 rawTile = map.getRawTile(cell);
        cloud.savedTile[dir] = rawTile;

        if (props && props->isImpassable(rawTile)) {
            cloud.activeTile[dir]   = false;
            cloud.occupantIcon[dir] = 0;
            continue;
        }

        cloud.activeTile[dir] = true;

        uint8 icon = rawTile;

        if (isCloudTile(map, rawTile)) {
            const CloudEffect *other = findAtTile(cell, nullptr);
            if (other) {
                for (int od = 0; od < cellCount(other->kind); ++od) {
                    if (!other->activeTile[od])
                        continue;
                    TilePos oc;
                    getCellPos(*other, od, oc);
                    if (oc == cell && !isCloudTile(map, other->occupantIcon[od])) {
                        icon = other->occupantIcon[od];
                        break;
                    }
                }
            }
        } else if (props ? props->isBodyTile(rawTile) : rawTile == kTileDowned) {
            const Common::Array<CombatGlobals::DownedMemberRecord> &downed =
                ctx->globals.downedMembers;
            for (uint i = 0; i < downed.size(); ++i) {
                if (downed[i].pos == cell) {
                    icon = downed[i].savedTile;
                    break;
                }
            }
        }

        cloud.occupantIcon[dir] = icon;
        map.setRawTile(cell, cloudTile);
    }

    _clouds.push_back(cloud);
    return cloud.cloudIndex;
}

void CloudEffectManager::expire(Data::PlayerCharacter *owner,
                                uint8 cloudIndex,
                                Data::Effects::EffectHostBridge *bridge,
                                CloudKind kind) {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return;

    BattlefieldMap &map = ctx->map;
    Common::List<CloudEffect>::iterator it = _clouds.begin();
    for (; it != _clouds.end(); ++it) {
        if (it->owner == owner && it->cloudIndex == cloudIndex &&
                it->kind == kind)
            break;
    }
    if (it == _clouds.end())
        return;

    if (bridge && kind != kCloudDelayedBlast)
        bridge->postEffectMessage(owner, VmInterface::getString("effects.airclears"), true);

    // Restore the cells covered by this cloud.
    const Common::Array<CombatGlobals::DownedMemberRecord> &downed =
        ctx->globals.downedMembers;

    for (int dir = 0; dir < cellCount(kind); ++dir) {
        if (!it->activeTile[dir])
            continue;

        TilePos cell;
        getCellPos(*it, dir, cell);

        bool hasDowned = false;
        for (uint i = 0; i < downed.size(); ++i) {
            if (downed[i].pos == cell) {
                const Data::PlayerCharacter *member = downed[i].character;
                const TilePropertyProvider *props = map.getTilePropertyProvider();
                map.setRawTile(cell, props
                    ? props->bodyTile(member && member->healthStatus == Data::S_STONED)
                    : (uint8)kTileDowned);
                hasDowned = true;
                break;
            }
        }

        if (!hasDowned)
            map.setRawTile(cell, it->savedTile[dir]);
    }

    _clouds.erase(it);
    rebuildOverlays();
}

uint8 CloudEffectManager::countOwnedBy(const Data::PlayerCharacter *owner,
                                       CloudKind kind) const {
    uint8 count = 0;
    for (const CloudEffect &c : _clouds) {
        if (c.owner == owner && c.kind == kind)
            ++count;
    }
    return count;
}

const CloudEffect *CloudEffectManager::find(const Data::PlayerCharacter *owner,
                                            uint8 cloudIndex,
                                            CloudKind kind) const {
    for (const CloudEffect &c : _clouds) {
        if (c.owner == owner && c.cloudIndex == cloudIndex && c.kind == kind)
            return &c;
    }
    return nullptr;
}

bool CloudEffectManager::covers(const CloudEffect &cloud, TilePos pos) const {
    for (int dir = 0; dir < cellCount(cloud.kind); ++dir) {
        TilePos cell;
        getCellPos(cloud, dir, cell);
        if (cloud.activeTile[dir] && cell == pos)
            return true;
    }
    return false;
}

int CloudEffectManager::cellCount(CloudKind kind) {
    switch (kind) {
    case kCloudKill:
        return 9;
    case kCloudDelayedBlast:
        return 1;
    default:
        return 4;
    }
}

void CloudEffectManager::getCellPos(const CloudEffect &c, int cell,
                                    TilePos &out) {
    const Direction dir = cellDirection(c.kind, cell);
    out.col = (uint8)(c.center.col + kDirDeltaX[dir]);
    out.row = (uint8)(c.center.row + kDirDeltaY[dir]);
}

const CloudEffect *CloudEffectManager::findAtTile(TilePos pos,
                                                   const CloudEffect *exclude) const {
    for (const CloudEffect &c : _clouds) {
        if (&c != exclude && covers(c, pos))
            return &c;
    }
    return nullptr;
}

void CloudEffectManager::rebuildOverlays() const {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return;
    BattlefieldMap &map = ctx->map;
    for (int kind = 0; kind < kCloudKindCount; ++kind) {
        for (const CloudEffect &c : _clouds) {
            if (c.kind != kind)
                continue;
            for (int dir = 0; dir < cellCount(c.kind); ++dir) {
                if (!c.activeTile[dir])
                    continue;
                TilePos cell;
                getCellPos(c, dir, cell);
                map.setRawTile(cell, cloudTileOf(map, c.kind));
            }
        }
    }
}

} // namespace Combat
} // namespace Goldbox
