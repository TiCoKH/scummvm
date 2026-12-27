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

#include "wizardry/detection.h"

/*
 * Detection works on the files of the game's UCSD Pascal volume, copied out
 * into a folder (SYSTEM.PASCAL, SCENARIO.DATA, 200.MONSTERS, ...).  Disk
 * images of these releases are not read by the engine.
 *
 * A release is identified by its messages and its monster pictures, which
 * the game never writes to.  The interpreter is no use as a key: the same
 * data came with several.  Nor is SCENARIO.DATA: it is the same file on
 * several machines and the game stores the characters in it.
 *
 * TODO: add an extractor to scummvm-tools.  What it has to do is known:
 *  - The directory is at volume block 2 (blocks are 512 bytes): 26-byte
 *    entries holding first block, end block, kind and name.
 *  - IBM-PC Wizardry II-V: 720 KB images in which the volume uses 8 of every
 *    9 sectors; volume block L is image sector L + L / 8.
 *  - FM-7, PC-88 and X1 Wizardry IV, and PC-88 Wizardry V: one volume spread
 *    over 3 or 4 disks.  SYSTEM.RELOC on disk 1 lists, for each disk, runs of
 *    (first volume block, first block on that disk, block count).  Volume
 *    block 0 is at byte 0x2200 (FM-7) or 0x2000 (PC-88, X1) of each disk.
 *
 * TODO: PC-88, FM-7, Sharp X1 and MSX2 releases.  They need platform values
 * that common/platform.h does not have yet.
 */

namespace Wizardry {

const PlainGameDescriptor wizardryGames[] = {
	{ "wizardry1", "Wizardry: Proving Grounds of the Mad Overlord" },
	{ "wizardry2", "Wizardry II: The Knight of Diamonds" },
	{ "wizardry3", "Wizardry III: Legacy of Llylgamyn" },
	{ "wizardry4", "Wizardry IV: The Return of Werdna" },
	{ "wizardry5", "Wizardry V: Heart of the Maelstrom" },
	{ 0, 0 }
};

const WizardryGameDescription gameDescriptions[] = {
	// IBM-PC. Only the releases with 400.MONSTERS offer the two-colour mode
	{
		{
			"wizardry1",
			nullptr,
			AD_ENTRY2s("ASCII.KRN", "75282a470526423bbd748ba80e37039a", 27648,
			           "200.MONSTERS", "2056c8ca397f2018b5af9db9f9d69051", 15360),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO9(GUIO_RENDERCGA, GUIO_RENDERCGABW, GAMEOPTION_CGA_PALETTE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry1
	},

	// The later program, with redrawn creatures and no 400.MONSTERS
	{
		{
			"wizardry1",
			"1987-09-05",
			AD_ENTRY2s("ASCII.KRN", "ec5f7cb107a1d21253dddcc005f0787a", 27648,
			           "200.MONSTERS", "a9209b54420a453251263279efbd4fe6", 16384),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO8(GUIO_RENDERCGA, GAMEOPTION_CGA_PALETTE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry1
	},

	{
		{
			"wizardry2",
			nullptr,
			AD_ENTRY2s("ASCII.KRN", "941f88681c79eaa78f2d92ed89d1308f", 27648,
			           "200.MONSTERS", "a2dcc63b732919ee964fb8dd4a3e738f", 21504),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO8(GUIO_RENDERCGA, GAMEOPTION_CGA_PALETTE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry2
	},

	{
		{
			"wizardry3",
			nullptr,
			AD_ENTRY2s("ASCII.KRN", "f0619227e9121210dfbf50d771f623aa", 27136,
			           "200.MONSTERS", "4eb8fc1c4921613aa9a7e833b5a44023", 21504),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO8(GUIO_RENDERCGA, GAMEOPTION_CGA_PALETTE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry3
	},

	{
		{
			"wizardry4",
			nullptr,
			AD_ENTRY2s("ASCII.KRN", "93ddf0f197eef2bad8e42d0d9110b0e0", 58368,
			           "200.MONSTERS", "148c7d4cb484da9cfa81dfe1668b2a0b", 61440),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO5(GUIO_RENDERCGA, GAMEOPTION_CGA_PALETTE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_KEY_EXPERIENCE, GAMEOPTION_RESTORE_MAZE)
		},
		kWizardry4
	},

	{
		{
			"wizardry5",
			nullptr,
			AD_ENTRY2s("ASCII.KRN", "5b862bcd9491d2b5e0c05e0d72a51a36", 55296,
			           "200.MONSTERS", "50767b706c55a96ba81c6133bcae4ad9", 254976),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO6(GUIO_RENDERCGA, GAMEOPTION_CGA_PALETTE, GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_LEVEL_READY)
		},
		kWizardry5
	},

	// NEC PC-98
	{
		{
			"wizardry1",
			nullptr,
			AD_ENTRY2s("KANJI.KRN", "e8e2b2ec30dfa96d7d26334cf4520c5a", 28672,
			           "400.MONSTERS", "c3798505c2faa362807f95caf524fae7", 92160),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO10(GUIO_RENDERPC98_8C, GAMEOPTION_HIRES, GAMEOPTION_TEXT_LANGUAGE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_DOS_TRAINING, GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry1
	},

	{
		{
			"wizardry2",
			nullptr,
			AD_ENTRY2s("KANJI.KRN", "677b6f4680ae308404e5aec78ec19434", 27136,
			           "400.MONSTERS", "c3798505c2faa362807f95caf524fae7", 125952),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO9(GUIO_RENDERPC98_8C, GAMEOPTION_HIRES, GAMEOPTION_TEXT_LANGUAGE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry2
	},

	{
		{
			"wizardry3",
			nullptr,
			AD_ENTRY2s("KANJI.KRN", "59d2625c828a3b63b413154eedb222f6", 27648,
			           "400.MONSTERS", "c3798505c2faa362807f95caf524fae7", 125952),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO9(GUIO_RENDERPC98_8C, GAMEOPTION_HIRES, GAMEOPTION_TEXT_LANGUAGE, GAMEOPTION_AUTOMAP,
				GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_SPELL_PICKER,
				GAMEOPTION_LEVEL_READY)
		},
		kWizardry3
	},

	{
		{
			"wizardry4",
			nullptr,
			AD_ENTRY2s("KANJI.KRN", "47c92fd59ebca0d7fefabbad285495ce", 67072,
			           "400.MONSTERS", "f131c9294d83a1832243d679768d44c7", 368640),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO4(GUIO_RENDERPC98_8C, GAMEOPTION_AUTOMAP, GAMEOPTION_KEY_EXPERIENCE,
				GAMEOPTION_RESTORE_MAZE)
		},
		kWizardry4
	},

	{
		{
			"wizardry5",
			nullptr,
			AD_ENTRY2s("KANJI.KRN", "c924dfec6314b2e2c7108a5531f23d86", 70144,
			           "400.MONSTERS", "32ca79218f78d65b94b169fd8d434cb5", 506368),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO5(GUIO_RENDERPC98_8C, GAMEOPTION_MAZE_SAVE,
				GAMEOPTION_TRAP_PICKER, GAMEOPTION_CHEST_NOTES, GAMEOPTION_LEVEL_READY)
		},
		kWizardry5
	},

	{ AD_TABLE_END_MARKER, 0 }
};

} // End of namespace Wizardry
