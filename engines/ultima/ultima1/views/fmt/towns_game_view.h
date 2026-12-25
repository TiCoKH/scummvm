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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_GAME_VIEW_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_GAME_VIEW_H

#include "ultima/shared/fmt/towns_view.h"
#include "ultima/ultima1/towns_music.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

using namespace Graphics::Views;

/** Base class for the views of the FM Towns game (DARKNESS) */
class TownsGameView : public Shared::TownsView {
protected:
	Shared::TownsScreen &screen() const override;
	Shared::TownsSound &sound() const override;

public:
	TownsGameView(const Common::String &name);
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
