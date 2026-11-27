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

#include "goldbox/curse/curse_profile.h"
#include "common/textconsole.h"
#include "goldbox/curse/data/curse_rules_provider.h"

namespace Goldbox {
namespace Curse {

ECL::GameConfig &CurseProfile::gameConfig() {
	error("Curse: the ECL configuration is not supported yet");
}

Data::ADnDCharacter *CurseProfile::createCharacter() const {
	error("Curse: characters are not supported yet");
}

Data::Rules::RulesProvider &CurseProfile::rules() const {
	return _rules;
}

const Combat::TilePropertyProvider &CurseProfile::tileProperties() const {
	error("Curse: combat terrain is not supported yet");
}

Data::Effects::EffectHandlerBase *CurseProfile::createEffectHandler() const {
	error("Curse: effects are not supported yet");
}

const char *CurseProfile::stringsFile() const {
	error("Curse: texts are not supported yet");
}

} // namespace Curse
} // namespace Goldbox
