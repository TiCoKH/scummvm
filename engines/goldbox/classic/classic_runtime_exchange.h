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

#ifndef GOLDBOX_CLASSIC_CLASSIC_RUNTIME_EXCHANGE_H
#define GOLDBOX_CLASSIC_CLASSIC_RUNTIME_EXCHANGE_H

#include "goldbox/runtime/runtime_exchange.h"

namespace Goldbox {
namespace Classic {
class ClassicEngine;
}

namespace Poolrad {

class PoolradRuntimeExchange : public RuntimeExchange {
public:
	explicit PoolradRuntimeExchange(Classic::ClassicEngine *engine);
	~PoolradRuntimeExchange() override;

	bool captureMapSnapshot(::Goldbox::RuntimeMapSnapshot &out) const override;
	bool submitIntent(const Intent &intent) override;

private:
	Classic::ClassicEngine *_engine;
};

} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_CLASSIC_RUNTIME_EXCHANGE_H
