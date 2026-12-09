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
 * Detection works on the files of the game's UCSD Pascal volume, copied out into a folder.
 * SCENARIO.DATA is no key: the game stores the characters in it.
 *
 * TODO: add an extractor to scummvm-tools
 * TODO: PC-88, FM-7, Sharp X1 and MSX2 releases, once common/platform.h has them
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

	// Sony PlayStation: Llylgamyn Saga, the three scenarios on one disc
	{
		{
			"wizardry1",
			"Llylgamyn Saga",
			AD_ENTRY2s("WIZ/W1/WIZ.DAT", "4bd2d25542b1285cb7f32bc3c54d0799", 29564,
			           "WIZ/FONT.MTM", "0db99f5eec9536e4b9ab70b2f8ec5686", 96992),
			Common::JA_JPN,
			Common::kPlatformPSX,
			ADGF_UNSTABLE,
			GUIO1(GAMEOPTION_AUTOMAP)
		},
		kWizardry1
	},

	{
		{
			"wizardry2",
			"Llylgamyn Saga",
			AD_ENTRY2s("WIZ/W2/WIZ.DAT", "d6bf954ea0b35dac9fd6a5b9f7900674", 24720,
			           "WIZ/FONT.MTM", "0db99f5eec9536e4b9ab70b2f8ec5686", 96992),
			Common::JA_JPN,
			Common::kPlatformPSX,
			ADGF_UNSTABLE,
			GUIO1(GAMEOPTION_AUTOMAP)
		},
		kWizardry2
	},

	{
		{
			"wizardry3",
			"Llylgamyn Saga",
			AD_ENTRY2s("WIZ/W3/WIZ.DAT", "92ce28654907b7aea80080ec5eb2cbf3", 23860,
			           "WIZ/FONT.MTM", "0db99f5eec9536e4b9ab70b2f8ec5686", 96992),
			Common::JA_JPN,
			Common::kPlatformPSX,
			ADGF_UNSTABLE,
			GUIO1(GAMEOPTION_AUTOMAP)
		},
		kWizardry3
	},

	// Windows New Age of Llylgamyn: the PlayStation data of Wizardry IV, V
	// and IV arranged, in the folder "wiz" of the installed game
	{
		{
			"wizardry4",
			"New Age of Llylgamyn",
			AD_ENTRY2s("wiz/W4/WIZ.DAT", "a1b7a3b1af813791dbe86672e3f421af", 117452,
			           "wiz/FONT.MTM", "3bf33bfb1b427b04a5d6637907e159f3", 89376),
			Common::JA_JPN,
			Common::kPlatformWindows,
			ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_AUTOMAP, GAMEOPTION_KEY_EXPERIENCE)
		},
		kWizardry4,
		kEditionOriginal
	},

	{
		{
			"wizardry4",
			"New Age of Llylgamyn, arranged",
			AD_ENTRY2s("wiz/W6/WIZ.DAT", "ce7365d38f83ef28a3aa34aa175fa207", 126684,
			           "wiz/FONT.MTM", "3bf33bfb1b427b04a5d6637907e159f3", 89376),
			Common::JA_JPN,
			Common::kPlatformWindows,
			ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_AUTOMAP, GAMEOPTION_KEY_EXPERIENCE)
		},
		kWizardry4,
		kEditionArranged
	},

	{
		{
			"wizardry5",
			"New Age of Llylgamyn",
			AD_ENTRY2s("wiz/W5/Wiz.dat", "8a8baab02ffd5f394613d345a2446c0f", 71204,
			           "wiz/W5/FONT.MTM", "0f5c64f85ae23d9f623f689f3c0b6515", 95848),
			Common::JA_JPN,
			Common::kPlatformWindows,
			ADGF_UNSTABLE,
			GUIO0()
		},
		kWizardry5,
		kEditionOriginal
	},

	{ AD_TABLE_END_MARKER, 0, 0 }
};

} // End of namespace Wizardry
