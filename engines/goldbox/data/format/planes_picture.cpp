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

#include "goldbox/data/format/planes_picture.h"
#include "common/endian.h"
#include "common/util.h"
#include "goldbox/data/picture_format.h"

namespace Goldbox {
namespace Data {

namespace {

const uint kPlaneCount = 5;
const uint kColorCount = 32;
const uint kFixedColors = 16;
const uint kCgaMapSize = 8;
const uint kEgaMapSize = 16;
const uint kRgbSize = 24;

// Headers up to the flags; the common layout has the CGA map there.
const uint kStillHeaderSize = 9;
const uint kFrameHeaderSize = 13;

enum PartFlag {
	kPartCgaMap = 0x01,
	kPartEgaMap = 0x02,
	kPartPlanes = 0x04,
	kPartRgb = 0x08
};

/** The RGB values of colors 16-31, 4 bits each. */
struct OwnColors {
	uint8 rgb[kColorCount - kFixedColors][3];
};

/**
 * Read the flags and their parts, moving src on. The CGA and EGA maps only
 * reduce the picture to what those cards show, so they are left out.
 */
void readColors(const uint8 *&src, OwnColors &colors) {
	const uint8 flags = *src++;
	memset(&colors, 0, sizeof(colors));

	if (flags & kPartCgaMap)
		src += kCgaMapSize;
	if (flags & kPartEgaMap)
		src += kEgaMapSize;
	if (flags & kPartRgb) {
		// Colors 16-23 are the low nibbles, 24-31 the high ones.
		for (uint i = 0; i < kRgbSize; ++i) {
			colors.rgb[i / 3][i % 3] = src[i] & 0x0F;
			colors.rgb[8 + i / 3][i % 3] = src[i] >> 4;
		}
		src += kRgbSize;
	}
}

/** One byte a pixel; the planes of a row follow each other. */
void readPlanes(const uint8 *&src, uint rows, uint columns,
		Common::Array<uint8> &pixels) {
	pixels.resize(rows * columns * 8);
	uint pos = 0;
	for (uint y = 0; y < rows; ++y) {
		for (uint x = 0; x < columns * 8; ++x) {
			uint8 pixel = 0;
			for (uint plane = 0; plane < kPlaneCount; ++plane) {
				const uint8 bits = src[plane * columns + x / 8];
				pixel |= ((bits >> (7 - (x & 7))) & 1) << plane;
			}
			pixels[pos++] = pixel;
		}
		src += columns * kPlaneCount;
	}
}

void appendHeader(const uint8 *src, uint size, Common::Array<uint8> &out) {
	for (uint i = 0; i < size; ++i)
		out.push_back(src[i]);
	out.resize(out.size() + kCgaMapSize);
}

void appendPixels(const Common::Array<uint8> &pixels, const OwnColors &colors,
		PictureColors &screenColors, Common::Array<uint8> &out) {
	// Only colors that a pixel shows take a screen color.
	uint8 screen[kColorCount];
	bool known[kColorCount];
	for (uint i = 0; i < kColorCount; ++i) {
		screen[i] = i;
		known[i] = i < kFixedColors;
	}

	for (uint i = 0; i < pixels.size(); ++i) {
		const uint8 pixel = pixels[i];
		if (!known[pixel]) {
			const uint8 *rgb = colors.rgb[pixel - kFixedColors];
			screen[pixel] = screenColors.screenColor(rgb[0] * 17,
				rgb[1] * 17, rgb[2] * 17);
			known[pixel] = true;
		}
		out.push_back(screen[pixel]);
	}
}

void expandStill(Common::Array<uint8> &data, PictureColors &screenColors) {
	const uint rows = READ_LE_UINT16(&data[0]) * data[8];
	const uint columns = READ_LE_UINT16(&data[2]);
	Common::Array<uint8> out;
	appendHeader(data.data(), kStillHeaderSize, out);

	const uint8 *src = data.data() + kStillHeaderSize;
	OwnColors colors;
	readColors(src, colors);
	Common::Array<uint8> pixels;
	readPlanes(src, rows, columns, pixels);
	appendPixels(pixels, colors, screenColors, out);
	data = out;
}

void expandAnimation(Common::Array<uint8> &data, bool changes,
		PictureColors &screenColors) {
	const uint frameCount = data[0];
	Common::Array<uint8> out;
	out.push_back(data[0]);

	Common::Array<uint8> first;
	OwnColors colors;
	OwnColors firstColors;
	const uint8 *src = data.data() + 1;
	for (uint frame = 0; frame < frameCount; ++frame) {
		const uint height = READ_LE_UINT16(src + 4);
		const uint columns = READ_LE_UINT16(src + 6);
		appendHeader(src, kFrameHeaderSize, out);
		src += kFrameHeaderSize;

		// LoadAnimation: a frame without colors takes those of the first.
		const bool ownColors = frame == 0 || *src != kPartPlanes;
		readColors(src, colors);
		Common::Array<uint8> pixels;
		readPlanes(src, height, columns, pixels);
		if (frame == 0) {
			first = pixels;
			firstColors = colors;
		} else if (changes) {
			const uint count = MIN(pixels.size(), first.size());
			for (uint i = 0; i < count; ++i)
				pixels[i] ^= first[i];
		}
		appendPixels(pixels, ownColors ? colors : firstColors, screenColors,
			out);
	}
	data = out;
}

} // anonymous namespace

uint8 PictureColors::screenColor(uint8 red, uint8 green, uint8 blue) {
	uint nearest = 0;
	int nearestDistance = -1;
	for (uint i = 0; i < count(); ++i) {
		const int dr = _rgb[i * 3] - red;
		const int dg = _rgb[i * 3 + 1] - green;
		const int db = _rgb[i * 3 + 2] - blue;
		const int distance = dr * dr + dg * dg + db * db;
		if (nearestDistance < 0 || distance < nearestDistance) {
			nearest = i;
			nearestDistance = distance;
		}
	}

	if (nearestDistance != 0 && count() < kMaxCount) {
		nearest = count();
		_rgb.push_back(red);
		_rgb.push_back(green);
		_rgb.push_back(blue);
	}
	return static_cast<uint8>(kFirst + nearest);
}

bool expandPlanes(Common::Array<uint8> &data, bool changes,
		PictureColors &screenColors) {
	switch (identifyPicture(data)) {
	case PictureFormat::kPlanes:
		expandStill(data, screenColors);
		return true;
	case PictureFormat::kPlanesAnim:
		expandAnimation(data, changes, screenColors);
		return true;
	default:
		return false;
	}
}

} // namespace Data
} // namespace Goldbox
