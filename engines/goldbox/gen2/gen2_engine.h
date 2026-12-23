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


#ifndef GOLDBOX_GEN2_GEN2_ENGINE_H
#define GOLDBOX_GEN2_GEN2_ENGINE_H

#include "goldbox/classic/classic_engine.h"

namespace Goldbox {
namespace Gen2 {

/** The end of a SAVGAM file before the party: position, state and wall sets. */
const uint32 kSaveTailSize = 5 + 2 + 12;

/** What differs between the games' saves. */
struct SaveFormat {
	const char *partyExt;         ///< A party member of a saved game
	const char *rosterExt;        ///< A character outside a party
	uint32 scriptSize;            ///< Script bytes in the SAVGAM file, may be 0
	byte newGameTail[kSaveTailSize];  ///< Written before any game was loaded
};

/** The second-generation games: their saved games and character files. */
class Gen2Engine : public Classic::ClassicEngine {
public:
	Gen2Engine(OSystem *syst, const GoldboxGameDescription *gameDesc);

	/** The SAVGAM file of the current game, as saving it to slot would write. */
	bool buildGameFile(char slot, Common::Array<byte> &out) const;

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
	bool rosterCharacterExists(const Common::String &name) const override;
	void removeRosterCharacter(const Common::String &name) override;
	bool partyCommandAvailable(char command) const override;
	const char *startMenuView() const override { return "Mainmenu"; }

protected:
	/**
	 * GameLoop's end and ResetGameState: the party is gone, and the party
	 * menu opens for a new game.
	 */
	void startOver();

	virtual const SaveFormat &saveFormat() const = 0;
	/** SanitizeFileName: a character's file name without extension. */
	virtual Common::String characterFileBase(const Common::String &name) const = 0;
	/** base + ext with its items and effects; nullptr and a message on failure. */
	virtual Data::ADnDCharacter *loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext,
		Common::String &errorMessage) const = 0;
	virtual bool saveCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext,
		Data::ADnDCharacter &character) const = 0;
	/** Delete the items and effects files of base. */
	virtual void removeSideFiles(const Common::Path &dir,
		const Common::String &base) const = 0;

private:
	/** The position, state and wall sets the running script left. */
	void buildSaveTail(byte *tail) const;
	/** The maps and wall sets a loaded game's script starts with. */
	void restoreMap();

	// The SAVGAM tail and name table as loaded.
	Common::Array<byte> _savedTail;
	Common::Array<byte> _savedNames;
};

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_ENGINE_H
