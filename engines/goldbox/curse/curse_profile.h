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

#ifndef GOLDBOX_CURSE_CURSE_PROFILE_H
#define GOLDBOX_CURSE_CURSE_PROFILE_H

#include "goldbox/game_profile.h"
#include "goldbox/curse/ecl/curse_game_config.h"

namespace Goldbox {
namespace Curse {

/**
 * What the shared code asks of Curse. Combat terrain is not there yet.
 */
class CurseProfile : public GameProfile {
public:
	ECL::GameConfig &gameConfig() override { return _gameConfig; }
	Data::ADnDCharacter *createCharacter() const override;
	Data::Rules::RulesProvider &rules() const override;
	const Combat::TilePropertyProvider &tileProperties() const override;
	Data::Effects::EffectHandlerBase *createEffectHandler() const override;
	const char *stringsFile() const override { return "curse_global_strings.yml"; }
	CreationFlow creationFlow() const override;
	bool inverseMenuHighlight() const override { return true; }

private:
	CurseGameConfig _gameConfig;
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_PROFILE_H
