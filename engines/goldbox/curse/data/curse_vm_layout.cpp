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

#include "goldbox/curse/data/curse_vm_layout.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::ECL;

VmFieldLocation CurseVmLayout::field(VmFieldId fieldId) const {
	switch (fieldId) {
	case kVmFieldWildernessX:                return {kVmBankWorld, 0x4BC2};
	case kVmFieldWildernessY:                return {kVmBankWorld, 0x4BC4};
	case kVmFieldGeoBlockId:                 return {kVmBankWorld, 0x4BC5}; // GEO_MAP_ID
	case kVmFieldClockMinuteOnes:            return {kVmBankWorld, 0x4BC7};
	case kVmFieldClockMinuteTens:            return {kVmBankWorld, 0x4BC8};
	case kVmFieldClockHour:                  return {kVmBankWorld, 0x4BC9}; // CLOCK_HOURS
	case kVmFieldClockDay:                   return {kVmBankWorld, 0x4BCA};
	case kVmFieldClockMonth:                 return {kVmBankWorld, 0x4BCB};
	case kVmFieldClockYearLo:                return {kVmBankWorld, 0x4BCC};
	case kVmFieldClockYearHi:                return {kVmBankWorld, 0x4BCD};
	case kVmFieldNoMagicFlag:                return {kVmBankWorld, 0x4BE5}; // ANTI_MAGIC
	case kVmFieldIndoorModeFlag:             return {kVmBankWorld, 0x4BE6}; // VIEW_3D
	case kVmFieldWallSetPrimary:             return {kVmBankWorld, 0x4BE7}; // AREA_GRAPHICS_1
	case kVmFieldWallSetSecondary:           return {kVmBankWorld, 0x4BE8}; // AREA_GRAPHICS_2
	case kVmFieldSavedMapX:                  return {kVmBankWorld, 0x4BF0}; // PRE_MOVE_X
	case kVmFieldSavedMapY:                  return {kVmBankWorld, 0x4BF1}; // PRE_MOVE_Y
	case kVmFieldSavedEclId:                 return {kVmBankWorld, 0x4BF2}; // PREV_SCRIPT
	case kVmFieldHideCoordsOrAutomapDisable: return {kVmBankWorld, 0x4BFB}; // NO_AUTOMAP
	case kVmFieldGameSpeed:                  return {kVmBankWorld, 0x4BFC};
	case kVmFieldSkyColor:                   return {kVmBankWorld, 0x4BFD};
	case kVmFieldCeilingColor:               return {kVmBankWorld, 0x4BFE};
	case kVmFieldOptionBits:                 return {kVmBankWorld, 0x4BFF};
	default:
		// The clock units (Pool's place holds GEO_MAP_ID), Pool's quest
		// words and the saved wall sets (GAME_WON is there) are not known.
		return VmLayout::invalidLocation();
	}
}

VmFieldLocation CurseGlobalVmLayout::field(VmGlobalFieldId fieldId) const {
	switch (fieldId) {
	case kVmGlobalFieldTrainingClasses:      return {kVmBankDat, 0x7EA8}; // TRAIN_MASK
	case kVmGlobalFieldSelectedPcIndex:      return {kVmBankDat, 0x7EB1};
	case kVmGlobalFieldMonsterDistanceReq:   return {kVmBankDat, 0x7EC0}; // MONSTER_DIST_REQUEST
	case kVmGlobalFieldMonsterDistance:      return {kVmBankDat, 0x7EC1}; // MONSTER_DIST
	case kVmGlobalFieldMoraleThreshold:      return {kVmBankDat, 0x7EC6}; // MORALE_THRESHOLD
	case kVmGlobalFieldCombatResult:         return {kVmBankDat, 0x7EC7};
	case kVmGlobalFieldCombatantCount:       return {kVmBankDat, 0x7EC8};
	case kVmGlobalFieldMovementBlock:        return {kVmBankDat, 0x7EC9}; // MOVE_LOCK
	case kVmGlobalFieldSearchFlags:          return {kVmBankDat, 0x7ECA}; // SEARCH_FLAGS
	case kVmGlobalFieldCombatIsAmbush:       return {kVmBankDat, 0x7ECB}; // SURPRISE
	case kVmGlobalFieldSpokespersonChaBonus: return {kVmBankDat, 0x7ECF};
	case kVmGlobalFieldRestSafeTime:         return {kVmBankDat, 0x7ED2};
	case kVmGlobalFieldRestInterruptChance:  return {kVmBankDat, 0x7ED3};
	case kVmGlobalFieldTriedToLeaveMap:      return {kVmBankDat, 0x7ED5}; // LEAVE_MAP
	case kVmGlobalFieldPictureHeadId:        return {kVmBankDat, 0x7EE1}; // PORTRAIT_HEAD
	case kVmGlobalFieldEnterTempleFlag:      return {kVmBankDat, 0x7EE2}; // ENTER_TEMPLE
	case kVmGlobalFieldNoItemCombatFlag:     return {kVmBankDat, 0x7EE3};
	case kVmGlobalFieldArenaMirror:          return {kVmBankDat, 0x7EE6}; // MIRROR_DUEL
	case kVmGlobalFieldPartyCount:           return {kVmBankDat, 0x7F3E}; // PARTY_SIZE
	case kVmGlobalFieldDivisionModulo:       return {kVmBankDat, 0x7F3F}; // DIVIDE_REMAINDER
	case kVmGlobalFieldShopFlag:             return {kVmBankDat, 0x7F6C}; // ENTER_SHOP
	case kVmGlobalFieldShopPriceMultiplier:  return {kVmBankDat, 0x7F6D};
	case kVmGlobalFieldMonsterThac0Bonus:    return {kVmBankDat, 0x7F70}; // MONSTER_THAC0_MODIFIER
	case kVmGlobalFieldPartyThac0DmgBonus:   return {kVmBankDat, 0x7F71}; // PARTY_THAC0_MODIFIER
	case kVmGlobalFieldPartyMoveModifier:    return {kVmBankDat, 0x7F72}; // PARTY_MOVE_MODIFIER
	case kVmGlobalFieldGeoEventId:           return {kVmBankDat, 0x7F82};

	// The engine's own system bank, as for Pool.
	case kVmGlobalFieldDungeonX:             return {kVmBankSystem, 0xC04B};
	case kVmGlobalFieldDungeonY:             return {kVmBankSystem, 0xC04C};
	case kVmGlobalFieldDungeonDir:           return {kVmBankSystem, 0xC04D};
	case kVmGlobalFieldMapWallType:          return {kVmBankSystem, 0xC04E};
	case kVmGlobalFieldMapSquareInfo:        return {kVmBankSystem, 0xC04F};
	case kVmGlobalFieldColorFlagFloor:       return {kVmBankSystem, 0xC059};
	case kVmGlobalFieldColorFlagHorizon:     return {kVmBankSystem, 0xC05F};
	default:
		return VmLayout::invalidLocation();
	}
}

uint16 CurseEclRuntimeLayout::field(EclRuntimeFieldId fieldId) const {
	// Pool's places, except the text and display flags, which would fall in
	// Curse's script bank.
	switch (fieldId) {
	case kEclRuntimeBreakFlag:           return 0x442E;
	case kEclRuntimeExitScript:          return 0x442F;
	case kEclRuntimeProgramState:        return 0x4430;
	case kEclRuntimeGameState:           return 0x4431;
	case kEclRuntimeMenuCombatState:     return 0x4432;
	case kEclRuntimeHaltFlag:            return 0x49FF;
	case kEclRuntimeSelectedCharPtr:     return 0x6000;
	case kEclRuntimeNextCharPtr:         return 0x6002;
	case kEclRuntimeTextBuffer:          return 0xA4C8;
	case kEclRuntimeTextPrintFlag:       return 0xA4DE;
	case kEclRuntimeTextOutputFlag:      return 0xA4DF;
	case kEclRuntimeSpriteState:         return 0xA4E3;
	case kEclRuntimeMenuStatus:          return 0xA4E4;
	case kEclRuntimeSkyboxRedrawFlag:    return 0xA4E5;
	case kEclRuntimePositionDirtyFlag:   return 0xA4E6;
	case kEclRuntimeCharacterRedrawFlag: return 0xA4E7;
	case kEclRuntimeStatusRedrawFlag:    return 0xA4E8;
	case kEclRuntimeUiFlag:              return 0xA4E9;
	case kEclRuntimeOperandBufferLow:    return 0x7046;
	case kEclRuntimeOperandBufferHigh:   return 0x7086;
	case kEclRuntimeMonsterLoadReady:    return 0x057E;
	case kEclRuntimeMonsterSlotId:       return 0x057F;
	case kEclRuntimeMonsterCount:        return 0x0580;
	case kEclRuntimeMonsterData:         return 0x0582;
	case kEclRuntimeEncounterFlags:      return 0x0594;
	case kEclRuntimePc:                  return 0x4426;
	case kEclRuntimeOnMoveEntry:         return 0x4433;
	case kEclRuntimeOnSearchEntry:       return 0x4435;
	case kEclRuntimeOnRestEntry:         return 0x4437;
	case kEclRuntimeOnRestInterruptEntry: return 0x4439;
	case kEclRuntimeOnInitEntry:         return 0x443B;
	default:
		return kInvalidVmAddr;
	}
}

const VmLayout &getCurseVmLayout() {
	static CurseVmLayout layout;
	return layout;
}

const VmGlobalLayout &getCurseGlobalVmLayout() {
	static CurseGlobalVmLayout layout;
	return layout;
}

const ECL::EclRuntimeLayout &getCurseEclRuntimeLayout() {
	static CurseEclRuntimeLayout layout;
	return layout;
}

} // namespace Curse
} // namespace Goldbox
