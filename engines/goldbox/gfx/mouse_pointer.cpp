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

#include "goldbox/gfx/mouse_pointer.h"

namespace Goldbox {
namespace Gfx {

void decodePointer(const PointerData &data, uint8 keyColor,
		const uint8 indices[3], Graphics::ManagedSurface &dst) {
	dst.create(kPointerWidth, kPointerHeight,
		Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < kPointerHeight; ++y) {
		const uint16 plane0 = data[y * 2];
		const uint16 plane1 = data[y * 2 + 1];
		byte *row = (byte *)dst.getBasePtr(0, y);
		for (int x = 0; x < kPointerWidth; ++x) {
			const int bit = 15 - x;
			const int color = ((plane0 >> bit) & 1) | (((plane1 >> bit) & 1) << 1);
			row[x] = color ? indices[color - 1] : keyColor;
		}
	}
}

} // namespace Gfx
} // namespace Goldbox
