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

// Empty plugin tables, so that tests can link code that refers to the plugin
// managers without every engine's detection tables.

#include "audio/musicplugin.h"
#include "base/plugins.h"
#include "engines/game.h"
#include "engines/metaengine.h"
#include "graphics/scalerplugin.h"

namespace Common {
DECLARE_SINGLETON(EngineManager);
DECLARE_SINGLETON(MusicManager);
DECLARE_SINGLETON(ScalerManager);
}

static const PluginList kNoPlugins;

PluginType Plugin::getType() const {
	return _type;
}

const char *Plugin::getName() const {
	return "";
}

PluginManager &PluginManager::instance() {
	error("No plugins in the tests");
}

const Plugin *PluginManager::findEnginePlugin(const Common::String &engineId) {
	return nullptr;
}

const PluginList &EngineManager::getPlugins(const PluginType fetchPluginType) const {
	return kNoPlugins;
}

const Plugin *EngineManager::findDetectionPlugin(const Common::String &engineId) const {
	return nullptr;
}

QualifiedGameDescriptor EngineManager::findTarget(const Common::String &target) const {
	return QualifiedGameDescriptor();
}

DetectionResults EngineManager::detectGames(const Common::FSList &fslist, uint32 skipADFlags, bool skipIncomplete) {
	return DetectionResults(DetectedGames());
}

Common::String EngineManager::createTargetForGame(const DetectedGame &game) {
	return Common::String();
}

void EngineManager::upgradeTargetIfNecessary(const Common::String &target) const {
}

const PluginList &MusicManager::getPlugins() const {
	return kNoPlugins;
}

const PluginList &ScalerManager::getPlugins() const {
	return kNoPlugins;
}
