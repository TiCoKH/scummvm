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

#include <cxxtest/TestSuite.h>

#include "common/array.h"
#include "goldbox/data/format/planes_picture.h"
#include "goldbox/data/picture_format.h"

using namespace Goldbox;

class GoldboxPlanesPictureTestSuite : public CxxTest::TestSuite {
private:
	typedef Common::Array<uint8> Bytes;

	static const uint kCommonHeader = 17;
	static const uint kCommonFrameHeader = 21;

	static void append(Bytes &data, const uint8 *src, uint count) {
		for (uint i = 0; i < count; ++i)
			data.push_back(src[i]);
	}

	/** Eight pixels of five bits as one row of planes. */
	static void appendRow(Bytes &data, const uint8 (&pixels)[8]) {
		for (uint plane = 0; plane < 5; ++plane) {
			uint8 bits = 0;
			for (uint x = 0; x < 8; ++x)
				bits |= ((pixels[x] >> plane) & 1) << (7 - x);
			data.push_back(bits);
		}
	}

	/** 16 red, 17 gray, 18 yellow, 19 dark brown, 20 black, 24 blue. */
	static void appendRgb(Bytes &data) {
		const uint8 rgb[24] = {
			0x0F, 0x00, 0xF0, 0x0A, 0x0A, 0x0A, 0x0F, 0x0F, 0x00, 0x05, 0x02, 0x01
		};
		append(data, rgb, 24);
	}

	/** A picture of eight pixels. */
	static Bytes still(uint8 flags) {
		const uint8 header[10] = { 1, 0, 1, 0, 0, 0, 0, 0, 1, flags };
		Bytes data;
		append(data, header, 10);
		return data;
	}

	static void appendFrame(Bytes &data, uint8 flags) {
		const uint8 header[14] = { 5, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, flags };
		append(data, header, 14);
	}

	static void checkPixels(const Bytes &data, uint start,
			const uint8 (&expected)[8]) {
		TS_ASSERT(data.size() >= start + 8);
		for (uint x = 0; x < 8 && data.size() >= start + 8; ++x)
			TS_ASSERT_EQUALS((uint)data[start + x], (uint)expected[x]);
	}

	/** The RGB value of a screen color as 0xRRGGBB. */
	static uint rgbOf(const Data::PictureColors &colors, uint8 screenColor) {
		const uint entry = screenColor - Data::PictureColors::kFirst;
		if (entry >= colors.count())
			return 0xFFFFFFFF;
		const byte *rgb = colors.rgb() + entry * 3;
		return rgb[0] << 16 | rgb[1] << 8 | rgb[2];
	}

public:
	void test_a_picture_keeps_its_rgb_colors() {
		// The screen colors follow the order of first use.
		const uint8 pixels[8] = { 0, 13, 19, 16, 20, 24, 19, 15 };
		const uint8 expected[8] = { 0, 13, 16, 17, 18, 19, 16, 15 };
		Bytes data = still(0x0C);
		appendRgb(data);
		appendRow(data, pixels);
		Data::PictureColors colors;
		TS_ASSERT(Data::expandPlanes(data, false, colors));
		TS_ASSERT_EQUALS(data.size(), (uint)kCommonHeader + 8);
		checkPixels(data, kCommonHeader, expected);
		TS_ASSERT_EQUALS(colors.count(), 4u);
		TS_ASSERT_EQUALS(rgbOf(colors, 16), 0x552211u);
		TS_ASSERT_EQUALS(rgbOf(colors, 17), 0xFF0000u);
		TS_ASSERT_EQUALS(rgbOf(colors, 18), 0x000000u);
		TS_ASSERT_EQUALS(rgbOf(colors, 19), 0x0000FFu);
	}

	void test_maps_for_cga_and_ega_are_left_out() {
		const uint8 pixels[8] = { 0, 1, 4, 13, 15, 16, 20, 8 };
		const uint8 expected[8] = { 0, 1, 4, 13, 15, 16, 17, 8 };
		Bytes data = still(0x0F);
		data.resize(data.size() + 8 + 16);
		appendRgb(data);
		appendRow(data, pixels);
		Data::PictureColors colors;
		TS_ASSERT(Data::expandPlanes(data, false, colors));
		checkPixels(data, kCommonHeader, expected);
		TS_ASSERT_EQUALS(rgbOf(colors, 16), 0xFF0000u);
	}

	void test_later_frames_change_the_first() {
		const uint8 first[8] = { 0, 1, 2, 16, 16, 0, 0, 0 };
		const uint8 change[8] = { 0, 0, 1, 16, 1, 0, 0, 24 };
		Bytes data;
		data.push_back(2);
		appendFrame(data, 0x0C);
		appendRgb(data);
		appendRow(data, first);
		appendFrame(data, 0x04);
		appendRow(data, change);
		Bytes complete = data;

		// Red, then gray (16 ^ 1 = 17) and blue.
		const uint start = 1 + kCommonFrameHeader + 8 + kCommonFrameHeader;
		const uint8 changed[8] = { 0, 1, 3, 0, 17, 0, 0, 18 };
		Data::PictureColors colors;
		TS_ASSERT(Data::expandPlanes(data, true, colors));
		TS_ASSERT_EQUALS(data.size(), start + 8);
		checkPixels(data, start, changed);
		TS_ASSERT_EQUALS(rgbOf(colors, 17), 0xAAAAAAu);
		TS_ASSERT_EQUALS(rgbOf(colors, 18), 0x0000FFu);

		// Without changes a frame is as it is stored.
		const uint8 stored[8] = { 0, 0, 1, 16, 1, 0, 0, 18 };
		TS_ASSERT(Data::expandPlanes(complete, false, colors));
		checkPixels(complete, start, stored);
		TS_ASSERT_EQUALS(colors.count(), 3u);
	}

	void test_a_full_palette_gives_the_nearest_color() {
		const uint maxCount = Data::PictureColors::kMaxCount;
		Data::PictureColors colors;
		for (uint i = 0; i < maxCount; ++i)
			TS_ASSERT_EQUALS((uint)colors.screenColor(i, 0, 0), 16 + i);
		TS_ASSERT_EQUALS((uint)colors.screenColor(100, 3, 0), 116u);
		TS_ASSERT_EQUALS((uint)colors.screenColor(255, 0, 0), 254u);
		TS_ASSERT_EQUALS(colors.count(), maxCount);
	}

	void test_other_pictures_stay() {
		Bytes data;
		data.resize(kCommonHeader + 4);
		data[0] = 1;
		data[2] = 1;
		data[8] = 1;
		data[kCommonHeader] = 0x5D;
		const Bytes before = data;
		Data::PictureColors colors;
		TS_ASSERT(!Data::expandPlanes(data, false, colors));
		TS_ASSERT(data == before);
	}
};
