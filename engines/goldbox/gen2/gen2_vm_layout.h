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

#ifndef GOLDBOX_GEN2_GEN2_VM_LAYOUT_H
#define GOLDBOX_GEN2_GEN2_VM_LAYOUT_H

#include "goldbox/core/vm_layout.h"
#include "goldbox/ecl/runtime_layout.h"

namespace Goldbox {
namespace Gen2 {

// VM banks: world 4B00-4EFF, data 7C00-7FFF, heap 7A00-7BFF, script 8000-9DFF.
const uint16 kWorldBankStart = 0x4B00;
const uint16 kDatBankStart = 0x7C00;
const uint16 kHeapBankStart = 0x7A00;
const uint16 kScriptStart = 0x8000;
const uint16 kScriptSize = 0x1E00;

/**
 * The VM fields. The world and data records have the baseline layout, moved:
 * the fields the original names (GEO_MAP_ID, CLOCK_HOURS, TRAIN_MASK, ...)
 * confirm a shift of 0x200 in the world bank and 0x1100 in the data bank.
 * Fields that are gone since are not mapped.
 */
class Gen2VmLayout : public VmLayout {
public:
	const char *layoutName() const override { return "gen2"; }
	VmFieldLocation field(VmFieldId fieldId) const override;
};

class Gen2GlobalVmLayout : public VmGlobalLayout {
public:
	const char *layoutName() const override { return "gen2-global"; }
	VmFieldLocation field(VmGlobalFieldId fieldId) const override;
};

/** The interpreter's own state, kept clear of the banks. */
class Gen2EclRuntimeLayout : public ECL::EclRuntimeLayout {
public:
	const char *layoutName() const override { return "gen2-ecl-runtime"; }
	uint16 field(ECL::EclRuntimeFieldId fieldId) const override;
};

const VmLayout &gen2VmLayout();
const VmGlobalLayout &gen2GlobalVmLayout();
const ECL::EclRuntimeLayout &gen2EclRuntimeLayout();

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_VM_LAYOUT_H
