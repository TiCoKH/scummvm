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
#include "goldbox/data/picture_format.h"
#include "goldbox/data/script_format.h"

using namespace Goldbox;

class GoldboxDataCheckTestSuite : public CxxTest::TestSuite {
private:
	// Five entry points, all at the first instruction behind them.
	static const uint kCodeStart = 20;

	static Common::Array<uint8> script(const uint8 *code, uint size,
			uint16 origin) {
		Common::Array<uint8> block;
		const uint16 entry = origin + kCodeStart;
		for (uint i = 0; i < 5; ++i) {
			block.push_back(0);
			block.push_back(1);
			block.push_back(entry & 0xFF);
			block.push_back(entry >> 8);
		}
		for (uint i = 0; i < size; ++i)
			block.push_back(code[i]);
		return block;
	}

	static Data::ScriptCheck check(const char *gameId, const uint8 *code,
			uint size) {
		Data::ScriptFormat format;
		TS_ASSERT(Data::getScriptFormat(gameId, format));
		const Common::Array<uint8> block = script(code, size, format.origin);
		return Data::checkScript(format, block.data(), block.size());
	}

	static Common::Array<uint8> zeros(uint size) {
		Common::Array<uint8> data;
		data.resize(size);
		return data;
	}

public:
	void test_clock_operands_differ_between_games() {
		const uint8 code[] = { 0x34, 0x00, 0x01, 0x00, 0x05, 0x00 };
		// Pool reads one operand, then EXIT; Curse reads two.
		TS_ASSERT_EQUALS(check("poolrad", code, 6).instructions, 2u);
		TS_ASSERT(!check("curse", code, 6).problem);
		TS_ASSERT(check("curse", code, 5).problem);
	}

	void test_unknown_instruction_is_reported() {
		const uint8 code[] = { 0x3D, 0x7F };
		const Data::ScriptCheck result = check("curse", code, 2);
		TS_ASSERT(result.problem);
		TS_ASSERT_EQUALS(result.address, 0x8000 + 21);
	}

	void test_data_behind_on_goto_is_no_problem() {
		// ON GOTO with one target, a table, then EXIT as the target
		const uint8 code[] = { 0x25, 0x00, 0x00, 0x00, 0x01, 0x01, 0x1E, 0x80,
			0x7F, 0x7F, 0x00 };
		const Data::ScriptCheck result = check("curse", code, 11);
		TS_ASSERT(!result.problem);
		TS_ASSERT_EQUALS(result.dataTables, 1u);
	}

	void test_buck_rogers_long_operands() {
		const uint8 code[] = { 0x09, 0x04, 0x40, 0x42, 0x0F, 0x00,
			0x05, 0xE6, 0x4C, 0x42 };
		TS_ASSERT(!check("brcdoom", code, 10).problem);
		TS_ASSERT(check("curse", code, 10).problem);
	}

	void test_picture_formats() {
		Common::Array<uint8> ega = zeros(17 + 8 * 1 * 4 * 2);
		ega[0] = 8;
		ega[2] = 1;
		ega[8] = 2;
		TS_ASSERT(Data::identifyPicture(ega) == Data::PictureFormat::kEga);
		ega.push_back(0);
		TS_ASSERT(Data::identifyPicture(ega) == Data::PictureFormat::kUnknown);

		Common::Array<uint8> planes = zeros(10 + 16 + 8 * 5);
		planes[0] = 8;
		planes[2] = 1;
		planes[8] = 1;
		planes[9] = 0x06;
		TS_ASSERT(Data::identifyPicture(planes) == Data::PictureFormat::kPlanes);

		// 16 colors: 48 bytes of VGA and 8 of EGA values, a gap of 4
		Common::Array<uint8> vga = zeros(10 + 48 + 8 + 4 + 64);
		vga[0] = 8;
		vga[1] = 1;
		vga[6] = 1;
		vga[9] = 15;
		TS_ASSERT(Data::identifyPicture(vga) == Data::PictureFormat::kVga);
	}

	void test_empty_picture() {
		TS_ASSERT(Data::identifyPicture(zeros(0)) == Data::PictureFormat::kUnknown);
	}
};
