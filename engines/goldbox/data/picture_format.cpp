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

#include "goldbox/data/picture_format.h"
#include "common/endian.h"

namespace Goldbox {
namespace Data {

namespace {

const uint kMaxHeight = 200;
const uint kMaxColumns = 40;

bool sizeFits(uint height, uint columns) {
	return height <= kMaxHeight && columns <= kMaxColumns;
}

bool planesFlagsValid(uint8 flags) {
	return (flags & 0x04) && !(flags & 0xF0);
}

/** Bytes of the optional parts behind the flags of a five plane picture. */
uint planesExtraSize(uint8 flags) {
	return ((flags & 0x01) ? 8 : 0) + ((flags & 0x02) ? 16 : 0)
		+ ((flags & 0x08) ? 24 : 0);
}

/** VGA colors (3 bytes each) and their EGA colors (a nibble each). */
uint colorsSize(uint count) {
	return count * 3 + (count + 1) / 2;
}

PictureFormat identifyStill(const Common::Array<uint8> &data) {
	const uint32 size = data.size();
	if (size < 10)
		return PictureFormat::kUnknown;

	uint height = READ_LE_UINT16(&data[0]);
	uint columns = READ_LE_UINT16(&data[2]);
	if (sizeFits(height, columns)) {
		const uint32 frameCells = height * columns;
		const uint32 cells = frameCells * data[8];
		if (cells && size == 17 + cells * 4)
			return PictureFormat::kEga;
		// Wall sets of 256 tiles store the count as 255.
		if (frameCells && data[8] == 255 && size == 17 + frameCells * 256 * 4)
			return PictureFormat::kEga;

		const uint8 flags = data[9];
		if (planesFlagsValid(flags)
				&& size == 10 + planesExtraSize(flags) + cells * 5)
			return cells ? PictureFormat::kPlanes : PictureFormat::kPaletteOnly;
	}

	height = data[0];
	columns = data[1];
	const uint first = data[8];
	const uint count = data[9] + 1;
	if (sizeFits(height, columns) && first + count <= 256) {
		const uint32 pixels = height * columns * 8 * READ_LE_UINT16(&data[6]);
		// The wall tiles of Pools of Darkness have a longer gap here.
		const uint gap = (first == 0x20 && count == 0x70) ? 32 : 4;
		if (size == 10 + colorsSize(count) + gap + pixels)
			return pixels ? PictureFormat::kVga : PictureFormat::kPaletteOnly;
	}
	return PictureFormat::kUnknown;
}

/** Frames one after the other, each with its own header. */
bool isFrameChain(const Common::Array<uint8> &data, bool planes) {
	const uint32 size = data.size();
	const uint headerSize = planes ? 14 : 21;
	if (size == 0 || data[0] == 0)
		return false;

	uint32 pos = 1;
	for (uint frame = 0; frame < data[0]; ++frame) {
		if (pos + headerSize > size)
			return false;
		const uint height = READ_LE_UINT16(&data[pos + 4]);
		const uint columns = READ_LE_UINT16(&data[pos + 6]);
		if (!height || !columns || !sizeFits(height, columns))
			return false;
		if (planes) {
			const uint8 flags = data[pos + 13];
			if (!planesFlagsValid(flags))
				return false;
			pos += headerSize + planesExtraSize(flags) + height * columns * 5;
		} else {
			pos += headerSize + height * columns * 4;
		}
	}
	return pos == size;
}

/** Unpack a frame's runs without storing them; true if they fill it. */
bool frameUnpacks(const Common::Array<uint8> &data, uint32 pos, uint32 end,
		uint32 pixels) {
	uint32 unpacked = 0;
	while (pos < end) {
		const uint8 code = data[pos++];
		if (code < 0x80) {
			unpacked += code + 1;
			pos += code + 1;
		} else {
			unpacked += 257 - code;
			++pos;
		}
	}
	return pos == end && unpacked == pixels;
}

bool isVgaAnim(const Common::Array<uint8> &data) {
	const uint32 size = data.size();
	if (size < 11)
		return false;
	const uint height = READ_LE_UINT16(&data[0]);
	const uint columns = READ_LE_UINT16(&data[2]);
	const uint frames = data[8] + 1;
	if (!height || !columns || !sizeFits(height, columns)
			|| data[9] + data[10] > 256)
		return false;

	// Colors, four unknown bytes, the key frame and the loop frame, then
	// each frame's packed size and delay.
	const uint32 table = 11 + colorsSize(data[10]) + 6;
	uint32 pos = table + frames * 3;
	if (pos > size)
		return false;
	for (uint frame = 0; frame < frames; ++frame) {
		const uint32 end = pos + READ_LE_UINT16(&data[table + frame * 3]);
		if (end > size || !frameUnpacks(data, pos, end, height * columns * 8))
			return false;
		pos = end;
	}
	return pos == size;
}

} // anonymous namespace

PictureFormat identifyPicture(const Common::Array<uint8> &data) {
	const PictureFormat still = identifyStill(data);
	if (still != PictureFormat::kUnknown)
		return still;
	if (isFrameChain(data, false))
		return PictureFormat::kEgaAnim;
	if (isFrameChain(data, true))
		return PictureFormat::kPlanesAnim;
	if (isVgaAnim(data))
		return PictureFormat::kVgaAnim;
	return PictureFormat::kUnknown;
}

const char *pictureFormatName(PictureFormat format) {
	switch (format) {
	case PictureFormat::kPaletteOnly:
		return "palette only";
	case PictureFormat::kEga:
		return "EGA";
	case PictureFormat::kPlanes:
		return "5-plane";
	case PictureFormat::kVga:
		return "VGA";
	case PictureFormat::kEgaAnim:
		return "EGA animation";
	case PictureFormat::kPlanesAnim:
		return "5-plane animation";
	case PictureFormat::kVgaAnim:
		return "VGA animation";
	default:
		return "unknown";
	}
}

} // namespace Data
} // namespace Goldbox
