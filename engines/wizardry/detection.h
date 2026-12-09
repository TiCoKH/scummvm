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

#ifndef WIZARDRY_DETECTION_H
#define WIZARDRY_DETECTION_H

#include "engines/advancedDetector.h"

namespace Wizardry {

enum WizardryDebugChannels {
	kDebugGraphics = 1,
	kDebugPath,
	kDebugScan,
	kDebugFilePath,
	kDebugScript,
};

enum GameType {
	kWizardryNone = 0,
	kWizardry1,
	kWizardry2,
	kWizardry3,
	kWizardry4,
	kWizardry5
};

/** Releases of one game on one machine that differ in their data */
enum Edition {
	kEditionOriginal = 0,
	kEditionArranged      ///< New Age of Llylgamyn: Wizardry IV arranged
};

struct WizardryGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);
	ADGameDescription desc;
	uint8 game;      ///< GameType
	uint8 edition;   ///< Edition
};

extern const PlainGameDescriptor wizardryGames[];

extern const WizardryGameDescription gameDescriptions[];

#define GAMEOPTION_ORIGINAL_SAVELOAD GUIO_GAMEOPTIONS1
#define GAMEOPTION_HIRES             GUIO_GAMEOPTIONS2
#define GAMEOPTION_CGA_PALETTE       GUIO_GAMEOPTIONS3
#define GAMEOPTION_TEXT_LANGUAGE     GUIO_GAMEOPTIONS4
#define GAMEOPTION_AUTOMAP           GUIO_GAMEOPTIONS5
#define GAMEOPTION_DOS_TRAINING      GUIO_GAMEOPTIONS6
#define GAMEOPTION_KEY_EXPERIENCE    GUIO_GAMEOPTIONS7
#define GAMEOPTION_MAZE_SAVE         GUIO_GAMEOPTIONS8
#define GAMEOPTION_TRAP_PICKER       GUIO_GAMEOPTIONS9
#define GAMEOPTION_CHEST_NOTES       GUIO_GAMEOPTIONS10
#define GAMEOPTION_SPELL_PICKER      GUIO_GAMEOPTIONS11
#define GAMEOPTION_LEVEL_READY       GUIO_GAMEOPTIONS12
#define GAMEOPTION_RESTORE_MAZE      GUIO_GAMEOPTIONS13

/** CGA palettes at high intensity; the number is the value of "cga_palette" */
enum CgaPalette {
	kCgaPalette0 = 0,   ///< green, red, yellow
	kCgaPalette1 = 1,   ///< cyan, magenta, white: the original with Ctrl held at start-up
	kCgaPalette3 = 3    ///< cyan, red, white: mode 5, the original's own choice
};

/** The number is the value of the game option "text_language" */
enum TextLanguage {
	kTextEnglish = 0,
	kTextKana = 1,      ///< hiragana and katakana, from the character set
	kTextKanji = 2      ///< with kanji, from a PC-98 font ROM or ScummVM's Shift-JIS font
};

} // End of namespace Wizardry

class WizardryMetaEngineDetection : public AdvancedMetaEngineDetection<Wizardry::WizardryGameDescription> {
	static const DebugChannelDef debugFlagList[];

public:
	WizardryMetaEngineDetection();
	~WizardryMetaEngineDetection() override {}

	const char *getName() const override {
		return "wizardry";
	}

	const char *getEngineName() const override {
		return "Wizardry";
	}

	const char *getOriginalCopyright() const override {
		return "Wizardry (C)";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

#endif // WIZARDRY_DETECTION_H
