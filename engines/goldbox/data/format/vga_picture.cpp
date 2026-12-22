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
#include "goldbox/data/format/vga_picture.h"
#include "common/endian.h"
#include "common/util.h"
#include "goldbox/data/picture_format.h"

namespace Goldbox {
namespace Data {

namespace {

const uint kStillHeaderSize = 10;
const uint kAnimHeaderSize = 11;

// The common layout's headers
const uint kCommonStillHeader = 17;
const uint kCommonFrameHeader = 21;

VgaColorsPtr readColors(const uint8 *src, uint first, uint count) {
	VgaColorsPtr colors(new VgaColors());
	colors->first = first;
	for (uint i = 0; i < count * 3; ++i) {
		const uint8 level = src[i] & 0x3F;
		colors->rgb.push_back((level << 2) | (level >> 4));
	}
	return colors;
}

void expandStill(Common::Array<uint8> &data, VgaColorsPtr &colors) {
	const uint height = data[0];
	const uint columns = data[1];
	const uint pictures = READ_LE_UINT16(&data[6]);
	colors = readColors(&data[kStillHeaderSize], data[8], data[9] + 1);

	const uint32 pixels = height * columns * 8 * pictures;
	Common::Array<uint8> out;
	out.resize(kCommonStillHeader + pixels);
	out[0] = height;
	out[2] = columns;
	memcpy(&out[4], &data[2], 4);
	out[8] = MIN<uint>(pictures, 255);
	// The pixels end the block; what is before them differs in length.
	memcpy(&out[kCommonStillHeader], &data[data.size() - pixels], pixels);
	data = out;
}

/** Unpack a frame, whose runs have been checked by identifyPicture(). */
void unpackFrame(const uint8 *src, const uint8 *end,
		Common::Array<uint8> &pixels) {
	pixels.clear();
	while (src < end) {
		const uint8 code = *src++;
		if (code < 0x80) {
			for (uint i = 0; i <= code; ++i)
				pixels.push_back(*src++);
		} else {
			for (uint i = 0; i < 257u - code; ++i)
				pixels.push_back(*src);
			++src;
		}
	}
}

void expandAnimation(Common::Array<uint8> &data, VgaColorsPtr &colors) {
	const uint frameCount = data[8] + 1;
	const uint colorCount = data[10];
	colors = readColors(&data[kAnimHeaderSize], data[9], colorCount);

	// The EGA colors and four unused bytes, then the key frame and the frame
	// that the animation goes back to.
	const uint keyPos = kAnimHeaderSize + colorCount * 3
		+ (colorCount + 1) / 2 + 4;
	const uint keyFrame = data[keyPos];
	const uint8 *entry = &data[keyPos + 2];
	const uint8 *src = entry + frameCount * 3;

	Common::Array<Common::Array<uint8> > frames;
	frames.resize(frameCount);
	for (uint frame = 0; frame < frameCount; ++frame) {
		const uint size = READ_LE_UINT16(entry + frame * 3);
		unpackFrame(src, src + size, frames[frame]);
		src += size;
	}

	Common::Array<uint8> out;
	out.push_back(frameCount);
	for (uint frame = 0; frame < frameCount; ++frame) {
		uint8 header[kCommonFrameHeader] = {};
		header[0] = entry[frame * 3 + 2];
		memcpy(header + 4, &data[0], 8);
		header[12] = 1;
		for (uint i = 0; i < kCommonFrameHeader; ++i)
			out.push_back(header[i]);

		// The other frames hold the change against the key frame.
		const bool changes = keyFrame < frameCount && frame != keyFrame;
		for (uint i = 0; i < frames[frame].size(); ++i)
			out.push_back(frames[frame][i] ^ (changes ? frames[keyFrame][i] : 0));
	}
	data = out;
}

/** Colors without a picture; Gateway's have another header. */
bool isColorsOnly(const Common::Array<uint8> &data) {
	const uint count = data[9] + 1;
	return data.size() >= kStillHeaderSize + count * 3 + (count + 1) / 2;
}

} // anonymous namespace

bool expandVga(Common::Array<uint8> &data, VgaColorsPtr &colors) {
	switch (identifyPicture(data)) {
	case PictureFormat::kVga:
		expandStill(data, colors);
		return true;
	case PictureFormat::kVgaAnim:
		expandAnimation(data, colors);
		return true;
	case PictureFormat::kPaletteOnly:
		if (!isColorsOnly(data))
			return false;
		colors = readColors(&data[kStillHeaderSize], data[8], data[9] + 1);
		data.clear();
		return true;
	default:
		return false;
	}
}

} // namespace Data
} // namespace Goldbox
