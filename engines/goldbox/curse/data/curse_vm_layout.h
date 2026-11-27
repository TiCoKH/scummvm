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

#ifndef GOLDBOX_CURSE_DATA_CURSE_VM_LAYOUT_H
#define GOLDBOX_CURSE_DATA_CURSE_VM_LAYOUT_H

#include "goldbox/core/vm_layout.h"
#include "goldbox/ecl/runtime_layout.h"

namespace Goldbox {
namespace Curse {

// VM banks: world 4B00-4EFF, data 7C00-7FFF, heap 7A00-7BFF, script 8000-9DFF.
const uint16 kWorldBankStart = 0x4B00;
const uint16 kDatBankStart = 0x7C00;
const uint16 kHeapBankStart = 0x7A00;
const uint16 kScriptStart = 0x8000;
const uint16 kScriptSize = 0x1E00;

/**
 * Curse's VM fields. The world and data records have Pool's layout, moved:
 * the fields the original names (GEO_MAP_ID, CLOCK_HOURS, TRAIN_MASK, ...)
 * confirm a shift of 0x200 in the world bank and 0x1100 in the data bank.
 * Fields only Pool has are not mapped.
 */
class CurseVmLayout : public VmLayout {
public:
	const char *layoutName() const override { return "curse"; }
	VmFieldLocation field(VmFieldId fieldId) const override;
};

class CurseGlobalVmLayout : public VmGlobalLayout {
public:
	const char *layoutName() const override { return "curse-global"; }
	VmFieldLocation field(VmGlobalFieldId fieldId) const override;
};

/** The interpreter's own state, kept clear of Curse's banks. */
class CurseEclRuntimeLayout : public ECL::EclRuntimeLayout {
public:
	const char *layoutName() const override { return "curse-ecl-runtime"; }
	uint16 field(ECL::EclRuntimeFieldId fieldId) const override;
};

const VmLayout &getCurseVmLayout();
const VmGlobalLayout &getCurseGlobalVmLayout();
const ECL::EclRuntimeLayout &getCurseEclRuntimeLayout();

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_DATA_CURSE_VM_LAYOUT_H
