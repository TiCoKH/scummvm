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

// Wire-format directions for the four cloud cells: NoMove(8), E(2), SE(3), S(4).
const uint8 CloudEffectManager::kCloudDirections[4] = { 8, 2, 3, 4 };

static uint8 cloudTileOf(const BattlefieldMap &map) {
    const TilePropertyProvider *props = map.getTilePropertyProvider();
    return props ? props->stinkingCloudTile()
                 : (uint8)CloudEffectManager::kTileCloud;
}

void CloudEffectManager::reset() {
    _clouds.clear();
}

void CloudEffectManager::getCellPos(const CloudEffect &c, int dir,
                                    TilePos &out) const {
    const uint8 wireDir = kCloudDirections[dir];
    out.col = (uint8)(c.center.col + kDirDeltaX[wireDir]);
    out.row = (uint8)(c.center.row + kDirDeltaY[wireDir]);
}

uint8 CloudEffectManager::create(Data::PlayerCharacter *owner,
                                 TilePos center) {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return 0;

    BattlefieldMap &map = ctx->map;

    CloudEffect cloud;
    cloud.owner      = owner;
    cloud.center     = center;
    cloud.cloudIndex = countOwnedBy(owner);

    const TilePropertyProvider *props = map.getTilePropertyProvider();
    const uint8 cloudTile = cloudTileOf(map);

    for (int dir = 0; dir < 4; ++dir) {
        TilePos cell;
        getCellPos(cloud, dir, cell);

        const uint8 rawTile = map.getRawTile(cell);
        cloud.savedTile[dir] = rawTile;

        if (props && props->isImpassable(rawTile)) {
            cloud.activeTile[dir]   = false;
            cloud.occupantIcon[dir] = 0;
            continue;
        }

        cloud.activeTile[dir] = true;

        uint8 icon = rawTile;

        if (rawTile == cloudTile) {
            const CloudEffect *other = findAtTile(cell, nullptr);
            if (other) {
                for (int od = 0; od < 4; ++od) {
                    if (!other->activeTile[od])
                        continue;
                    TilePos oc;
                    getCellPos(*other, od, oc);
                    if (oc == cell && other->occupantIcon[od] != cloudTile) {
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
                                Data::Effects::EffectHostBridge *bridge) {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return;

    BattlefieldMap &map = ctx->map;
    Common::List<CloudEffect>::iterator it = _clouds.begin();
    for (; it != _clouds.end(); ++it) {
        if (it->owner == owner && it->cloudIndex == cloudIndex)
            break;
    }
    if (it == _clouds.end())
        return;

    if (bridge)
        bridge->postEffectMessage(owner, VmInterface::getString("effects.airclears"), true);

    // Restore the four cells covered by this cloud.
    const Common::Array<CombatGlobals::DownedMemberRecord> &downed =
        ctx->globals.downedMembers;

    for (int dir = 0; dir < 4; ++dir) {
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

uint8 CloudEffectManager::countOwnedBy(const Data::PlayerCharacter *owner) const {
    uint8 count = 0;
    for (const CloudEffect &c : _clouds) {
        if (c.owner == owner)
            ++count;
    }
    return count;
}

const CloudEffect *CloudEffectManager::findAtTile(TilePos pos,
                                                   const CloudEffect *exclude) const {
    for (const CloudEffect &c : _clouds) {
        if (&c == exclude)
            continue;
        for (int dir = 0; dir < 4; ++dir) {
            if (!c.activeTile[dir])
                continue;
            TilePos cell;
            getCellPos(c, dir, cell);
            if (cell == pos)
                return &c;
        }
    }
    return nullptr;
}

void CloudEffectManager::rebuildOverlays() const {
    CombatContext *ctx = Goldbox::g_engine->getCombatContext();
    if (!ctx)
        return;
    BattlefieldMap &map = ctx->map;
    for (const CloudEffect &c : _clouds) {
        for (int dir = 0; dir < 4; ++dir) {
            if (!c.activeTile[dir])
                continue;
            TilePos cell;
            getCellPos(c, dir, cell);
            map.setRawTile(cell, cloudTileOf(map));
        }
    }
}

} // namespace Combat
} // namespace Goldbox
