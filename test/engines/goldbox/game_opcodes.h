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
#include "common/span.h"
#include "common/str.h"
#include "common/util.h"
#include "goldbox/curse/ecl/curse_game_config.h"
#include "goldbox/data/script_format.h"
#include "goldbox/ecl/ecl_engine_host.h"
#include "goldbox/ecl/ecl_vm.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"
#include "goldbox/poolrad/ecl/poolrad_game_config.h"

using namespace Goldbox;

class GoldboxGameOpcodesTestSuite : public CxxTest::TestSuite {
private:
	class Host : public ECL::EclEngineHost {
	public:
		void printText(const Common::String &, bool) override {}
		void clearTextBox() override {}
		int16 inputNumber(uint8) override { return 0; }
		Common::String inputString(uint8) override { return Common::String(); }
		int16 verticalMenu(const Common::String &,
				const Common::Array<Common::String> &) override {
			return 0;
		}
		int16 horizontalMenu(const Common::Array<Common::String> &) override {
			return 0;
		}
		VmResult displayPicture(uint8) override { return VM_OK; }
		VmResult loadScript(uint8) override { return VM_OK; }
		VmResult startCombat() override { return VM_OK; }
		VmResult executeProgram(uint8) override { return VM_OK; }

		VmResult advanceClock(uint8 amount, uint8 unit) override {
			clockAmount = amount;
			clockUnit = unit;
			return VM_OK;
		}

		int clockAmount = -1;
		int clockUnit = -1;
	};

	// The five entry points come first.
	static const uint kCodeStart = 20;

	template<class Config>
	struct Machine {
		Config config;
		Host host;
		ECL::EclVM vm;

		Machine(const uint8 *code, uint size) : vm(&config, &host) {
			const uint16 start = config.getScriptVmStart() + kCodeStart;
			Common::Array<uint8> block;
			for (uint i = 0; i < 5; ++i) {
				block.push_back(0);
				block.push_back(1);
				block.push_back(start & 0xFF);
				block.push_back(start >> 8);
			}
			for (uint i = 0; i < size; ++i)
				block.push_back(code[i]);
			vm.loadProgram(Common::Span<const uint8>(block.data(), block.size()), 1);
			vm.setPC(start);
		}

		/** Bytes the next instruction took, or -1 when it failed. */
		int step() {
			const uint16 pc = vm.getPC();
			return vm.step() == VM_OK ? vm.getPC() - pc : -1;
		}
	};

	/** Bytes that a failed IF and the instruction behind it take. */
	template<class Config>
	static int failedIf(uint8 opcode) {
		uint8 code[20] = { 0x16, opcode };
		Machine<Config> machine(code, sizeof(code));
		machine.vm.setCmpFlags(0);
		return machine.step();
	}

	template<class Config>
	static int run(uint8 opcode) {
		uint8 code[20] = { opcode };
		return Machine<Config>(code, sizeof(code)).step();
	}

	/** The opcodes of a game against the counts its scripts decode with. */
	template<class Config>
	static void checkOpcodes(const char *gameId) {
		Config config;
		config.registerDialect();
		Data::ScriptFormat format;
		TS_ASSERT(Data::getScriptFormat(gameId, format));

		const uint last = config.getMaxOpcodeTableByte();
		for (uint op = 0; op <= 0xFF; ++op) {
			const ECL::OpcodeInfo *info = ECL::getOpcodeInfo(static_cast<uint8>(op));
			const bool handled = ECL::getOpcodeHandler(static_cast<uint8>(op)) != nullptr;
			TS_ASSERT_EQUALS(handled, op <= last);
			TS_ASSERT_EQUALS(info != nullptr, op <= last);
			if (!info || op >= ARRAYSIZE(format.operands))
				continue;

			TS_ASSERT_EQUALS((uint)info->opcode, op);
			const uint8 expected = format.operands[op];
			if (expected & Data::ScriptFormat::kMoreOperands)
				continue; // Variable, or no such opcode
			if (info->operands[0] == ECL::OperandType::VARARGS)
				continue;
			uint count = 0;
			while (info->operands[count] != ECL::OperandType::NONE)
				++count;
			TSM_ASSERT_EQUALS(info->name, count, (uint)expected);
		}
	}

public:
	void test_opcodes_match_the_scripts() {
		checkOpcodes<Poolrad::PoolradGameConfig>("poolrad");
		checkOpcodes<Curse::CurseGameConfig>("curse");
	}

	void test_failed_if_follows_the_game() {
		// Pool leaves the third operand of SETUP MONSTER behind.
		TS_ASSERT_EQUALS(failedIf<Poolrad::PoolradGameConfig>(0x0C), 6);
		TS_ASSERT_EQUALS(failedIf<Curse::CurseGameConfig>(0x0C), 8);
		TS_ASSERT_EQUALS(failedIf<Curse::CurseGameConfig>(0x3F), 4);
		TS_ASSERT_EQUALS(failedIf<Curse::CurseGameConfig>(0x40), 4);
		// Both step over one operand of ADD NPC only.
		TS_ASSERT_EQUALS(failedIf<Poolrad::PoolradGameConfig>(0x36), 4);
		TS_ASSERT_EQUALS(failedIf<Curse::CurseGameConfig>(0x36), 4);
	}

	void test_opcodes_behind_the_last_one_fail() {
		TS_ASSERT_EQUALS(run<Curse::CurseGameConfig>(0x3E), 1);
		TS_ASSERT_EQUALS(run<Curse::CurseGameConfig>(0x41), -1);
		TS_ASSERT_EQUALS(run<Poolrad::PoolradGameConfig>(0x3E), -1);
	}

	void test_clock_belongs_to_the_game() {
		const uint8 code[] = { 0x34, 0, 5, 0, 2 };
		Machine<Curse::CurseGameConfig> curse(code, sizeof(code));
		TS_ASSERT_EQUALS(curse.step(), 5);
		TS_ASSERT_EQUALS(curse.host.clockAmount, 5);
		TS_ASSERT_EQUALS(curse.host.clockUnit, 2);

		// Pool started after Curse gets the core's opcode back.
		Machine<Poolrad::PoolradGameConfig> pool(code, sizeof(code));
		TS_ASSERT_EQUALS(pool.step(), 3);
		TS_ASSERT_EQUALS(pool.host.clockAmount, -1);
	}
};
