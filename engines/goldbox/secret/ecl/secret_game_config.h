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

#ifndef GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H
#define GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H

#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"
#include "goldbox/gen2/gen2_game_config.h"

namespace Goldbox {
namespace Secret {

/** Silver Blades' ECL setup. Its own opcodes are not there yet. */
class SecretGameConfig : public Gen2::Gen2GameConfig {
public:
	/** SpecialReadZ1: the last character field is the movement at 0x11B. */
	uint16 getCharacterSize() const override { return 0x11C; }

	Common::String getGameName() const override { return "Secret of the Silver Blades"; }

	void registerDialect() const override {
		ECL::setOpcodeLayout(getVmLayout(), getVmGlobalLayout(),
			getEclRuntimeLayout(), getCharacterBase(), getCharacterSize());
		ECL::registerBaselineOpcodeTable(*this);
		ECL::registerBaselineOpcodeHandlers(*this);
	}
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H
