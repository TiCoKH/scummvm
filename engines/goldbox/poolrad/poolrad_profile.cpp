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

#include "goldbox/poolrad/poolrad_profile.h"
#include "goldbox/poolrad/data/poolrad_character.h"
#include "goldbox/poolrad/data/poolrad_rules_provider.h"
#include "goldbox/poolrad/data/poolrad_tile_props.h"
#include "goldbox/poolrad/effect_handler.h"

namespace Goldbox {
namespace Poolrad {

Goldbox::Data::ADnDCharacter *PoolradProfile::createCharacter() const {
	return new Data::PoolradCharacter();
}

Goldbox::Data::Rules::RulesProvider &PoolradProfile::rules() const {
	return PoolradRulesProvider::instance();
}

const Combat::TilePropertyProvider &PoolradProfile::tileProperties() const {
	return PoolradTilePropertyProvider::instance();
}

Goldbox::Data::Effects::EffectHandlerBase *PoolradProfile::createEffectHandler() const {
	EffectHandler *handler = new EffectHandler();
	handler->setupHandlers();
	return handler;
}

} // namespace Poolrad
} // namespace Goldbox
