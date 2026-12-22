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

#include "goldbox/ecl/script_format.h"
#include "common/array.h"
#include "common/util.h"

namespace Goldbox {
namespace ECL {

namespace {

const uint8 kNone = ScriptFormat::kUndefined;
const uint8 kMore = ScriptFormat::kMoreOperands;

// Operand counts of Curse of the Azure Bonds and of the opcode 41 that later
// games add. Each count is what the game's own handler loads.
const uint8 kBaseOperands[ScriptFormat::kOpcodeCount] = {
	0, 1, 1, 2, 3, 3, 3, 3, 2, 2, 1, 3, 3, 0, 1, 2,                      // 00
	2, 1, 1, 0, 4, 3 | kMore, 0, 0, 0, 0, 0, 0, 0, 1, 6, kNone,          // 10
	1, 3, 2, 4, 0, 2 | kMore, 2 | kMore, 8, 3, 14, 3, 2 | kMore, 6, 1, 5, 3, // 20
	3, 0, 1, 0, 2, 3, 2, 3, 1, 1, 0, 3, 1, 0, 0, 1,                      // 30
	1, 2, kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone // 40
};

// What a failed IF steps over is a list of its own (SkipEclCmd) and does not
// always agree with the handlers.
const uint8 kBaseSkips[ScriptFormat::kOpcodeCount] = {
	0, 1, 1, 2, 3, 3, 3, 3, 2, 2, 1, 3, 3, 0, 1, 2,  // 00
	2, 1, 1, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 1, 6, 2,  // 10
	1, 3, 2, 4, 0, 0, 0, 8, 3, 14, 3, 0, 6, 1, 5, 3, // 20
	3, 0, 1, 0, 1, 3, 1, 3, 1, 1, 0, 3, 1, 0, 0, 1,  // 30
	1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0            // 40
};

struct OpcodeChange {
	uint8 opcode;
	uint8 operands;
	uint8 skip;
};

const OpcodeChange kNoChange = { ScriptFormat::kNoOpcode, 0, 0 };

const OpcodeChange kSetBChanges[] = {
	{ 0x0C, 4, 3 }, { 0x1D, 0, 0 }, { 0x1F, 1, 1 }, { 0x22, 0, 0 },
	{ 0x23, 0, 0 }, { 0x27, 4 | kMore, 0 }, { 0x29, 0, 0 }, { 0x2C, 1, 1 },
	{ 0x31, 2 | kMore, 0 }, { 0x41, 2, 2 }, kNoChange
};

const OpcodeChange kSetCChanges[] = {
	{ 0x0C, 4, 3 }, { 0x1D, 2, 2 }, { 0x1F, 4, 2 }, { 0x22, 3, 3 },
	{ 0x23, 3, 3 }, { 0x27, 2 | kMore, 0 }, { 0x29, 0, 0 }, { 0x2C, 0, 0 },
	{ 0x31, 2 | kMore, 0 }, { 0x3B, 0, 3 }, { 0x3C, 0, 1 }, { 0x3F, 2, 2 },
	{ 0x40, 2, 2 }, { 0x41, 2, 2 }, { 0x42, 0, 0 }, { 0x43, 1, 1 },
	{ 0x44, 0, 0 }, { 0x45, 2, 2 }, { 0x46, 2, 2 }, { 0x47, 0, 0 },
	{ 0x48, 1, 1 }, { 0x49, 6, 6 }, { 0x4A, 0, 0 }, { 0x4B, 1, 1 },
	{ 0x4C, 2, 2 }, kNoChange
};

const OpcodeChange kPoolChanges[] = {
	{ 0x0C, 3, 2 }, { 0x34, 1, 1 }, kNoChange
};

const OpcodeChange kSilverBladesChanges[] = {
	{ 0x3C, 0, 1 }, { 0x41, 2, 2 }, kNoChange
};

const OpcodeChange kGatewayChanges[] = {
	{ 0x32, 4, 1 }, { 0x40, 4, 1 }, kNoChange
};

const OpcodeChange kDarknessChanges[] = {
	{ 0x0C, 4, 4 }, { 0x21, 2, 2 }, { 0x37, 2, 2 }, kNoChange
};

const OpcodeChange kTreasuresChanges[] = {
	{ 0x0C, 4, 4 }, { 0x21, 2, 2 }, { 0x37, 2, 2 }, { 0x42, 4, 4 },
	{ 0x43, 4, 4 }, { 0x44, 4, 4 }, kNoChange
};

const ScriptBank kPoolBanks[] = {
	{ 0x4900, 0x4CFF }, { 0x6B00, 0x6EFF }, { 0x9700, 0x98FF }, { 0x9900, 0xB6FF }
};

const ScriptBank kCurseBanks[] = {
	{ 0x4B00, 0x4EFF }, { 0x7C00, 0x7FFF }, { 0x7A00, 0x7BFF }, { 0x8000, 0x9DFF }
};

const ScriptBank kBuckRogersBanks[] = {
	{ 0x4B00, 0x4EFF }, { 0x7C00, 0x7FFF }, { 0x7A00, 0x7BFF }, { 0x8000, 0xA400 }
};

const ScriptBank kDarknessBanks[] = {
	{ 0x0001, 0x0400 }, { 0x0401, 0x0800 }, { 1, 0 }, { 0x8000, 0x9DFF }
};

const ScriptBank kTreasuresBanks[] = {
	{ 0x0001, 0x0400 }, { 0x0401, 0x0800 }, { 1, 0 }, { 0x8000, 0xB6B0 }
};

struct GameScripts {
	const char *gameId;
	OpcodeSet opcodeSet;
	uint8 lastOpcode;
	const ScriptBank *banks;
	const OpcodeChange *changes; // On top of the set's, or nullptr
};

const GameScripts kGameScripts[] = {
	{ "poolrad", kOpcodeSetA, 0x3D, kPoolBanks, kPoolChanges },
	{ "curse", kOpcodeSetA, 0x40, kCurseBanks, nullptr },
	{ "secsilbl", kOpcodeSetA, 0x41, kCurseBanks, kSilverBladesChanges },
	{ "ckrynn", kOpcodeSetA, 0x41, kCurseBanks, kSilverBladesChanges },
	{ "gatesf", kOpcodeSetA, 0x41, kCurseBanks, kGatewayChanges },
	{ "dkkrynn", kOpcodeSetB, 0x41, kCurseBanks, nullptr },
	{ "pooldark", kOpcodeSetB, 0x41, kDarknessBanks, kDarknessChanges },
	{ "treassav", kOpcodeSetB, 0x44, kTreasuresBanks, kTreasuresChanges },
	{ "brcdoom", kOpcodeSetC, 0x4C, kBuckRogersBanks, nullptr },
	{ "brmatrix", kOpcodeSetC, 0x4C, kBuckRogersBanks, nullptr }
};

void applyChanges(ScriptFormat &format, const OpcodeChange *change) {
	for (; change && change->opcode != ScriptFormat::kNoOpcode; ++change) {
		format.operands[change->opcode] = change->operands;
		format.skips[change->opcode] = change->skip;
	}
}

struct Operand {
	uint8 kind;
	uint16 value;
};

class ScriptWalker {
public:
	ScriptWalker(const ScriptFormat &format, const uint8 *code, uint32 size) :
		_format(format), _code(code), _size(size) {
		_seen.resize(size);
	}

	ScriptCheck run();

private:
	static const uint kEntryCount = 5;

	struct Start {
		uint32 pos;
		uint32 from;
	};

	const ScriptFormat &_format;
	const uint8 *_code;
	uint32 _size;
	Common::Array<bool> _seen;
	Common::Array<Start> _sure;     // reached for certain
	Common::Array<Start> _doubtful; // behind an ON GOTO that may never fall through

	bool readOperands(uint32 &pos, uint count, Common::Array<Operand> &operands) const;
	bool decode(uint32 &pos, Common::Array<Operand> &operands) const;
	bool endsPath(uint8 opcode) const;
	uint32 target(const Operand &operand) const;
	uint16 address(uint32 pos) const { return (uint16)(_format.origin + pos); }
};

bool ScriptWalker::readOperands(uint32 &pos, uint count,
		Common::Array<Operand> &operands) const {
	for (uint i = 0; i < count; ++i) {
		if (pos + 2 > _size)
			return false;
		Operand operand;
		operand.kind = _code[pos];
		operand.value = _code[pos + 1];
		pos += 2;

		const bool isLong = _format.longOperands
			&& (operand.kind == 4 || operand.kind == 5);
		if ((operand.kind >= 1 && operand.kind <= 3) || operand.kind == 0x81
				|| isLong) {
			if (pos >= _size)
				return false;
			operand.value |= _code[pos] << 8;
			pos += operand.kind == 4 ? 3 : 1;
		} else if (operand.kind == 0x80) {
			pos += operand.value;
		} else if (operand.kind != 0) {
			return false;
		}
		if (pos > _size)
			return false;
		operands.push_back(operand);
	}
	return true;
}

bool ScriptWalker::decode(uint32 &pos, Common::Array<Operand> &operands) const {
	operands.clear();
	if (pos >= _size || _code[pos] >= ScriptFormat::kOpcodeCount)
		return false;
	const uint8 layout = _format.operands[_code[pos]];
	if (layout == ScriptFormat::kUndefined)
		return false;

	++pos;
	if (!readOperands(pos, layout & ~ScriptFormat::kMoreOperands, operands))
		return false;
	if (!(layout & ScriptFormat::kMoreOperands))
		return true;
	if (operands.back().kind != 0)
		return false;
	return readOperands(pos, operands.back().value, operands);
}

bool ScriptWalker::endsPath(uint8 opcode) const {
	return opcode == 0x00 || opcode == 0x01 || opcode == 0x13
		|| opcode == 0x20 || opcode == _format.endOpcode;
}

uint32 ScriptWalker::target(const Operand &operand) const {
	// An address below the origin becomes a position past the end.
	return (uint32)operand.value - _format.origin;
}

ScriptCheck ScriptWalker::run() {
	ScriptCheck result;
	Common::Array<Operand> operands;

	// Five entry addresses, each after a filler byte.
	uint32 pos = 0;
	for (uint i = 0; i < kEntryCount; ++i) {
		++pos;
		operands.clear();
		if (!readOperands(pos, 1, operands)) {
			result.problem = "bad entry point";
			result.address = address(pos);
			return result;
		}
		const Start start = { target(operands[0]), 0 };
		_sure.push_back(start);
	}

	// Doubtful code comes last, so what is surely code is marked by then.
	while (!_sure.empty() || !_doubtful.empty()) {
		const bool doubtful = _sure.empty();
		Common::Array<Start> &paths = doubtful ? _doubtful : _sure;
		const Start start = paths.back();
		paths.pop_back();

		const char *problem = start.pos >= _size ? "jump out of the script" : nullptr;
		pos = start.pos;
		while (!problem && pos < _size && !_seen[pos]) {
			_seen[pos] = true;
			uint32 next = pos;
			if (!decode(next, operands)) {
				problem = "unknown instruction";
				break;
			}
			++result.instructions;

			const uint8 opcode = _code[pos];
			if (opcode == 0x01 || opcode == 0x02) {
				const Start jump = { target(operands[0]), pos };
				paths.push_back(jump);
			} else if (opcode == 0x25 || opcode == 0x26) {
				for (uint i = 2; i < operands.size(); ++i) {
					const Start jump = { target(operands[i]), pos };
					paths.push_back(jump);
				}
			} else if (opcode >= 0x16 && opcode <= 0x1B) {
				// The path on which IF skips the next instruction
				const Start skipped = { next, pos };
				Start after = skipped;
				if (decode(after.pos, operands))
					paths.push_back(after);
			}

			if (opcode == 0x25) {
				const Start behind = { next, pos };
				_doubtful.push_back(behind);
				break;
			}
			if (endsPath(opcode))
				break;
			pos = next;
			if (pos >= _size)
				problem = "runs past the end";
		}

		if (!problem)
			continue;
		if (doubtful) {
			++result.dataTables;
			continue;
		}
		result.problem = problem;
		result.address = address(pos);
		result.from = start.from ? address(start.from) : 0;
		return result;
	}
	return result;
}

} // anonymous namespace

ScriptFormat::ScriptFormat() {
	for (uint i = 0; i < kBankCount; ++i) {
		banks[i].first = 1;
		banks[i].last = 0;
	}
	for (uint i = 0; i < kOpcodeCount; ++i) {
		operands[i] = kUndefined;
		skips[i] = 0;
	}
}

bool getScriptFormat(const Common::String &gameId, ScriptFormat &format) {
	for (uint i = 0; i < ARRAYSIZE(kGameScripts); ++i) {
		const GameScripts &game = kGameScripts[i];
		if (gameId != game.gameId)
			continue;

		format.opcodeSet = game.opcodeSet;
		format.lastOpcode = game.lastOpcode;
		format.byteCells = game.opcodeSet != kOpcodeSetA;
		format.longOperands = game.opcodeSet == kOpcodeSetC;
		for (uint b = 0; b < ScriptFormat::kBankCount; ++b)
			format.banks[b] = game.banks[b];
		format.origin = format.banks[ScriptFormat::kBankCount - 1].first;

		for (uint op = 0; op < ScriptFormat::kOpcodeCount; ++op) {
			format.operands[op] = op <= game.lastOpcode ? kBaseOperands[op] : kNone;
			format.skips[op] = kBaseSkips[op];
		}
		format.endOpcode = ScriptFormat::kNoOpcode;
		if (game.opcodeSet == kOpcodeSetB) {
			format.endOpcode = 0x23;
			applyChanges(format, kSetBChanges);
		} else if (game.opcodeSet == kOpcodeSetC) {
			format.endOpcode = 0x42;
			applyChanges(format, kSetCChanges);
		}
		applyChanges(format, game.changes);
		return true;
	}
	return false;
}

ScriptCheck checkScript(const ScriptFormat &format, const uint8 *code,
		uint32 size) {
	return ScriptWalker(format, code, size).run();
}

} // namespace ECL
} // namespace Goldbox
