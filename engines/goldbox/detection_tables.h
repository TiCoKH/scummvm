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

namespace Goldbox {

const PlainGameDescriptor goldboxGames[] = {
	{ "poolrad", "Pool of Radiance" },
	{ "curse", "Curse of the Azure Bonds" },
	{ "secsilbl", "Secret of the Silver Blades" },
	{ "ckrynn", "Champions of Krynn" },
	{ "dkkrynn", "Death Knights of Krynn" },
	{ "drkqueen", "The Dark Queen of Krynn" },
	{ "gatesf", "Gateway to the Savage Frontier" },
	{ "treassav", "Treasures of the Savage Frontier" },
	{ "pooldark", "Pools of Darkness" },
	{ "brcdoom", "Buck Rogers: Countdown to Doomsday" },
	{ "brmatrix", "Buck Rogers: Matrix Cubed" },
	{ "unlimadv", "Forgotten Realms: Unlimited Adventures" },
	{ 0, 0 }
};

const GoldboxGameDescription gameDescriptions[] = {
	{
		{
			"poolrad",
			"v1.0/v1.3",
			AD_ENTRY1s("title.dax", "2c065919198899a59bc3a16786b0212e", 33898),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_SOUND_MODE, GAMEOPTION_SKIP_CODEWHEEL,
				GAMEOPTION_MOUSE)
		},
		GAMETYPE_POOLRAD
	},

	{
		{
			"poolrad",
			"v1.0",
			AD_ENTRY1s("data/8x8d.dax", "d4133c59ac11056f33b42cdec6a83178", 30720),
			Common::EN_ANY,
			Common::kPlatformAmiga,
			ADGF_UNSTABLE,
			GUIO3(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_SKIP_CODEWHEEL,
				GAMEOPTION_SKIP_INTRO)
		},
		GAMETYPE_POOLRAD
	},

	{
		// PC-98 (Pony Canyon): Japanese text, 640x400 art in 8 colors. Its
		// credits give SSI's version 1.1, converted by Pony Canyon as 1.2.
		{
			"poolrad",
			"v1.2",
			AD_ENTRY1s("title1b.dax", "5705070b44df72e2d42459925480761f", 5734),
			Common::JA_JPN,
			Common::kPlatformPC98,
			ADGF_UNSTABLE,
			GUIO4(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_SKIP_CODEWHEEL,
				GAMEOPTION_PC98_ENGLISH, GAMEOPTION_MOUSE)
		},
		GAMETYPE_POOLRAD
	},

	{
		{
			"curse",
			"v1.2/v1.3",
			AD_ENTRY1s("title.dax", "bd33bd28f45c58481e313216b0b69c22", 65512),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO1(GAMEOPTION_SKIP_CODEWHEEL)
		},
		GAMETYPE_CURSE
	},

	{
		// v1.3
		{
			"secsilbl",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "f15a31d870e0f75d16206dff37218a11", 31457,
				"title.dax", "64d2d343c3feec7936f31fe526061db2", 55760),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_SECRET
	},

	{
		// v1.2
		{
			"ckrynn",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "16dd471e2d45d6f2df7d438b34c06c58", 31721,
				"title.dax", "4a1e4c8967cf97ac46cd03b744662dda", 57528),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_CHAMPIONS
	},

	{
		// v1.1
		{
			"dkkrynn",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "c2a12be12cb61af13650fdbff3fdb542", 42474,
				"title.dax", "46add4635bb777f5f940b1750b85c6d1", 68110),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_DEATH_KNIGHTS
	},

	{
		// v1.1
		{
			"drkqueen",
			_s("Not implemented yet"),
			AD_ENTRY2s("disk1/title.tlb", "d1e6d98cec8c6332e28bdf4a5f2591fa", 278502,
				"disk3/ecl.glb", "e8de58b3018639b3db85c9022fe50b79", 456526),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_DARK_QUEEN
	},

	{
		// v1.2
		{
			"gatesf",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl2.dax", "b9fb53f17610ae9fe396be5e19e308bd", 29277,
				"title.dax", "f972f748485f310f537fbac09b1e94c8", 88093),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_GATEWAY
	},

	{
		// v1.0
		{
			"treassav",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "7f184e423b6eb964e2a46d5f6b467d48", 251712,
				"title.dax", "ebcb40bb41454e1d10ad07db19af435e", 267780),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_TREASURES
	},

	{
		// v1.1
		{
			"pooldark",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "e83ec426cbceb7c9212894fdcd30d269", 329456,
				"title.dax", "13c67e50df2236f360c2343d8b624452", 158830),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_POOLS_OF_DARKNESS
	},

	{
		// v1.0
		{
			"brcdoom",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "57cf5beb35604ffe13ca5da8e1d5f78f", 14811,
				"title.dax", "d6f88a0f4667218bc515d69007fc5da5", 27058),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_COUNTDOWN
	},

	{
		// v1.0
		{
			"brmatrix",
			_s("Not implemented yet"),
			AD_ENTRY2s("ecl1.dax", "06d45b742f9bb859ca8d66337b95c3e4", 254032,
				"title.dax", "bfd4193554c9fcc7f991cdcddc956d15", 62042),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_MATRIX_CUBED
	},

	{
		// From a copy with the fan patch v1.3c
		{
			"unlimadv",
			_s("Not implemented yet"),
			AD_ENTRY2s("disk1/title.tlb", "c69ad339f5e7e9e550c62ae770a16138", 170940,
				"disk3/gen.tlb", "a65338b0d8c71911daee02a9ae1237c9", 28448),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSUPPORTED,
			GUIO0()
		},
		GAMETYPE_UNLIMITED_ADVENTURES
	},

	{AD_TABLE_END_MARKER,0}
};

} // End of namespace Goldbox
