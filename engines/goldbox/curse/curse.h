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

#ifndef GOLDBOX_CURSE_CURSE_H
#define GOLDBOX_CURSE_CURSE_H

#include "goldbox/classic/classic_engine.h"
#include "goldbox/curse/curse_view3d.h"
#include "goldbox/curse/curse_profile.h"

namespace Goldbox {
namespace Curse {

namespace Views {
struct Views;
}

/**
 * Curse of the Azure Bonds (DOS v1.3). So far: its files, rules, title,
 * credits and the party menu. Characters, saves and scripts follow.
 */
class CurseEngine : public Classic::ClassicEngine {
public:
	CurseEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~CurseEngine() override;

	Classic::LocationKind classifyLocation(uint8 eclId, uint8 view3dFlag) const override;

	bool saveGameSlotX86(char slotLetter, Common::String &errorMessage) override;
	bool saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) override;
	bool loadGameSlotX86(char slotLetter, Common::String &errorMessage) override;
	bool isSaveSlotUsed(char slotLetter) const override;
	Common::String saveFileName(char slotLetter) const override;
	Common::String rosterListFile() const override;
	Data::ADnDCharacter *loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) override;
	bool saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) override;

	bool listRoster(const Common::Path &dir,
		Common::StringArray &names) const override;
	bool partyCommandAvailable(char command) const override;
	uint8 startScriptId(uint8 savedId) override;
	Classic::Views::Dialogs::CharacterProfile *createCharacterProfile(
			const Common::String &name) const override;
	bool drawGameFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) override;
	void drawViewBackdrop(Surface &s, uint8 dir) override;

	/** The SAVGAM file of the current game, as saving it to slot would write. */
	bool buildGameFile(char slot, Common::Array<byte> &out) const;

protected:
	GUI::Debugger *getConsole() override;
	bool initializeGameData() override;
	bool loadGameAssets() override;
	void createViews() override;
	void initGameDefaults() override;

private:
	CurseProfile _curseProfile;
	Backdrop _backdrop;
	Views::Views *_views = nullptr;
	// The SAVGAM tail and name table as loaded, written back unchanged
	// until the scripts keep them.
	Common::Array<byte> _savedTail;
	Common::Array<byte> _savedNames;
};

// Referencing this symbol from metaengine.cpp forces the archive member
// containing this file's GameFactory::Registrar to be linked into static
// builds (module.mk builds each engine as a real .a, so otherwise nothing
// would pull in an object whose only effect is a static initializer).
extern int kForceLinkCurse;

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_H
