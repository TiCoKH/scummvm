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
#include "goldbox/data/format/vga_picture.h"

using namespace Goldbox;

class GoldboxVgaPictureTestSuite : public CxxTest::TestSuite {
private:
	typedef Common::Array<uint8> Bytes;

	static const uint kCommonHeader = 17;
	static const uint kCommonFrameHeader = 21;

	static void append(Bytes &data, const uint8 *src, uint count) {
		for (uint i = 0; i < count; ++i)
			data.push_back(src[i]);
	}

	/** Two colors (red and gray), their EGA colors and four unused bytes. */
	static void appendColors(Bytes &data) {
		const uint8 colors[11] = { 63, 0, 0, 21, 21, 21, 0x48, 9, 9, 9, 9 };
		append(data, colors, 11);
	}

	/** Pictures of eight pixels with the screen colors 32 and 33. */
	static Bytes still(uint pictures) {
		const uint8 header[10] = { 1, 1, 0, 0, 0, 0, (uint8)pictures,
			(uint8)(pictures >> 8), 32, 1 };
		Bytes data;
		append(data, header, 10);
		appendColors(data);
		for (uint i = 0; i < pictures * 8; ++i)
			data.push_back((i & 1) ? 33 : 4);
		return data;
	}

	static void checkColors(const Data::VgaColorsPtr &colors) {
		TS_ASSERT(colors.get() != nullptr);
		if (!colors)
			return;
		const uint8 rgb[6] = { 255, 0, 0, 85, 85, 85 };
		TS_ASSERT_EQUALS(colors->first, 32u);
		TS_ASSERT_EQUALS(colors->count(), 2u);
		for (uint i = 0; i < 6 && i < colors->rgb.size(); ++i)
			TS_ASSERT_EQUALS((uint)colors->rgb[i], (uint)rgb[i]);
	}

	static void checkFrame(const Bytes &data, uint frame, uint delay,
			const uint8 (&expected)[8]) {
		const uint start = 1 + frame * (kCommonFrameHeader + 8);
		TS_ASSERT(data.size() >= start + kCommonFrameHeader + 8);
		if (data.size() < start + kCommonFrameHeader + 8)
			return;
		TS_ASSERT_EQUALS((uint)data[start], delay);
		TS_ASSERT_EQUALS((uint)data[start + 4], 1u);
		TS_ASSERT_EQUALS((uint)data[start + 6], 1u);
		for (uint x = 0; x < 8; ++x)
			TS_ASSERT_EQUALS((uint)data[start + kCommonFrameHeader + x],
				(uint)expected[x]);
	}

public:
	void test_pixels_are_screen_colors() {
		Bytes data = still(1);
		Data::VgaColorsPtr colors;
		TS_ASSERT(Data::expandVga(data, colors));
		checkColors(colors);
		TS_ASSERT_EQUALS(data.size(), (uint)kCommonHeader + 8);
		TS_ASSERT_EQUALS((uint)data[0], 1u);
		TS_ASSERT_EQUALS((uint)data[2], 1u);
		TS_ASSERT_EQUALS((uint)data[8], 1u);
		TS_ASSERT_EQUALS((uint)data[kCommonHeader], 4u);
		TS_ASSERT_EQUALS((uint)data[kCommonHeader + 1], 33u);
	}

	void test_all_tiles_of_a_wall_set() {
		Bytes data = still(256);
		Data::VgaColorsPtr colors;
		TS_ASSERT(Data::expandVga(data, colors));
		TS_ASSERT_EQUALS(data.size(), (uint)kCommonHeader + 256 * 8);
	}

	void test_frames_change_the_key_frame() {
		const uint8 header[11] = { 1, 0, 1, 0, 0, 0, 0, 0, 2, 32, 2 };
		// Key frame 1, back to frame 0; a packed size and delay each
		const uint8 table[11] = { 1, 0, 4, 0, 5, 9, 0, 6, 2, 0, 7 };
		// Runs of 257 - code bytes, or code + 1 bytes as they are
		const uint8 frames[15] = {
			0xFD, 1, 0xFD, 0,
			7, 32, 33, 32, 33, 0, 1, 2, 3,
			0xF9, 0
		};
		Bytes data;
		append(data, header, 11);
		appendColors(data);
		append(data, table, 11);
		append(data, frames, 15);

		const uint8 first[8] = { 33, 32, 33, 32, 0, 1, 2, 3 };
		const uint8 key[8] = { 32, 33, 32, 33, 0, 1, 2, 3 };
		Data::VgaColorsPtr colors;
		TS_ASSERT(Data::expandVga(data, colors));
		checkColors(colors);
		TS_ASSERT_EQUALS((uint)data[0], 3u);
		checkFrame(data, 0, 5, first);
		checkFrame(data, 1, 6, key);
		checkFrame(data, 2, 7, key);
	}

	void test_colors_without_a_picture() {
		const uint8 header[10] = { 0, 0, 0, 0, 0, 0, 1, 0, 32, 1 };
		Bytes data;
		append(data, header, 10);
		appendColors(data);
		Data::VgaColorsPtr colors;
		TS_ASSERT(Data::expandVga(data, colors));
		checkColors(colors);
		TS_ASSERT(data.empty());
	}

	void test_other_pictures_stay() {
		// Four bits a pixel, then Gateway's colors without a picture
		Bytes ega;
		ega.resize(kCommonHeader + 4);
		ega[0] = 1;
		ega[2] = 1;
		ega[8] = 1;
		Bytes planes;
		planes.resize(10 + 24);
		planes[9] = 0x0C;
		const Bytes egaBefore = ega;
		const Bytes planesBefore = planes;

		Data::VgaColorsPtr colors;
		TS_ASSERT(!Data::expandVga(ega, colors));
		TS_ASSERT(!Data::expandVga(planes, colors));
		TS_ASSERT(ega == egaBefore);
		TS_ASSERT(planes == planesBefore);
		TS_ASSERT(!colors);
	}
};
