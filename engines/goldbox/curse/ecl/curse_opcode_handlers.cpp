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

#include "goldbox/curse/ecl/curse_opcode_handlers.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "goldbox/core/vm_layout.h"
#include "goldbox/ecl/ecl_engine_host.h"
#include "goldbox/ecl/ecl_vm.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"

namespace Goldbox {
namespace Curse {

using namespace ECL;

namespace {

// 0x34 CLOCK <amount> <unit>: GameTime.AdvanceTime(amount, unit). Pool's has
// one operand and no effect.
int handleClock(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)mem;
	(void)nextPc;
	(void)callStack;
	vm.getOperand(2);
	if (vm.decodeFailed())
		return VM_ERROR;

	const uint8 amount = static_cast<uint8>(vm.readVar(1));
	const uint8 unit = static_cast<uint8>(vm.readVar(2));
	EclEngineHost *host = syscalls ? syscalls->engineHost() : nullptr;
	if (host)
		return host->advanceClock(amount, unit);
	return VM_OK;
}

OpcodeHandler g_baselineNewEcl = nullptr;

// 0x20 NEWECL <id>: EclNewEcl keeps the running script as the previous one
// in PREV_SCRIPT; GameLoop and NewEclDone store the new one after its on-load
// entry (ClassicEngine::commitCurrentScriptId).
int handleNewEcl(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	const uint8 previous = vm.getScriptId();
	const int result = g_baselineNewEcl
		? g_baselineNewEcl(vm, mem, nextPc, callStack, syscalls) : VM_ERROR;
	const Goldbox::VmFieldLocation field =
		getOpcodeLayout().vmField(kVmFieldSavedEclId);
	if (result != VM_ERROR && Goldbox::VmLayout::isValid(field))
		mem.write8(field.vmAddr, previous);
	return result;
}

// 0x2D CALL <address>: EclCall's magic keys (address - $7FFF), at Curse's
// addresses. They map to the host's Pool call ids, whose keys match.
const uint16 kCallRedrawView = 0x2E10;  // $AE11, Pool's $2C90
const uint16 kCallSound = 0xB200;       // $3201, Pool's $BA03
const uint16 kCallAnimFrame = 0x6803;   // $E804
const uint16 kPoolCallSound = 0xBA03;
const uint16 kPoolCallWallAhead = 0xC018;

int handleCall(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)nextPc;
	(void)callStack;
	vm.getOperand(1);
	if (vm.decodeFailed())
		return VM_ERROR;
	const uint16 address = vm.getOpWord(1);
	EclEngineHost *host = syscalls ? syscalls->engineHost() : nullptr;
	if (!host)
		return VM_OK;

	switch (address) {
	case kCallRedrawView: {
		// Redraw the view after a picture or sprite, and the position line.
		const VmResult r = host->readGeoAtPosition();
		if (r != VM_OK)
			return r;
		return host->refreshViewport();
	}
	case kCallSound:
		return host->handleCallOpcode(kPoolCallSound);
	case kCallAnimFrame:
		warning("Curse: CALL animation frame is not supported yet");
		return VM_OK;
	case kPoolCallWallAhead:
		if (mem.read8(getOpcodeLayout().vmField(kVmFieldIndoorModeFlag).vmAddr) != 1)
			return VM_OK;
		return host->handleCallOpcode(address);
	default:
		// The arena keys and move forward sit where Pool's do.
		return host->handleCallOpcode(address);
	}
}

OperandType kNewEclOps[] = { OperandType::VAL8, OperandType::NONE };
OperandType kCallOps[] = { OperandType::ADDR16, OperandType::NONE };
OperandType kClockOps[] = { OperandType::VAL8, OperandType::VAL8, OperandType::NONE };

const OpcodeOverride kCurseOpcodes[] = {
	{ { 0x20, "NEWECL", kNewEclOps, "Load new ECL script" }, handleNewEcl },
	{ { 0x2D, "CALL", kCallOps, "Call machine code at address" }, handleCall },
	{ { 0x34, "CLOCK", kClockOps,
		"Advance the clock by amount units of a clock field" }, handleClock }
};

} // namespace

void registerCurseOpcodes() {
	g_baselineNewEcl = getOpcodeHandler(0x20);
	registerOpcodeOverrides(kCurseOpcodes, ARRAYSIZE(kCurseOpcodes));
}

} // namespace Curse
} // namespace Goldbox
