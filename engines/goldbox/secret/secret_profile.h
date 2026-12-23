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

#ifndef GOLDBOX_SECRET_SECRET_PROFILE_H
#define GOLDBOX_SECRET_SECRET_PROFILE_H

#include "goldbox/game_profile.h"
#include "goldbox/secret/ecl/secret_game_config.h"

namespace Goldbox {
namespace Secret {

/** What the shared code asks of Silver Blades. */
class SecretProfile : public GameProfile {
public:
	ECL::GameConfig &gameConfig() override { return _gameConfig; }
	Data::ADnDCharacter *createCharacter() const override;
	Data::Rules::RulesProvider &rules() const override;
	const Combat::TilePropertyProvider &tileProperties() const override;
	const Combat::CombatRules &combatRules() const override;
	const Spells::SpellRules &spellRules() const override;
	Data::Effects::EffectHandlerBase *createEffectHandler() const override;
	const char *stringsFile() const override { return "secret_global_strings.yml"; }
	bool inverseMenuHighlight() const override { return true; }
	bool partyMenuIsList() const override { return true; }
	bool arrowKeysMoveLists() const override { return true; }
	CreationFlow creationFlow() const override;
	/** PrintItemString: the plural ending goes on one of the fragments. */
	bool itemName(const Data::Items::CharacterItem &item,
			Common::String &name) const override;

private:
	SecretGameConfig _gameConfig;
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_PROFILE_H
