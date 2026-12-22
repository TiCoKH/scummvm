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

#ifndef GOLDBOX_SECRET_SECRET_H
#define GOLDBOX_SECRET_SECRET_H

#include "goldbox/classic/classic_engine.h"
#include "goldbox/secret/secret_profile.h"

namespace Goldbox {
namespace Secret {

namespace Views {
struct Views;
}

/**
 * Secret of the Silver Blades (DOS v1.3). So far: its files, rules, the
 * introduction and the party menu. Characters, saves and scripts follow.
 */
class SecretEngine : public Classic::ClassicEngine {
public:
	SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~SecretEngine() override;

	// There is no game to save yet.
	bool hasFeature(EngineFeature f) const override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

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
	bool drawGameFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) override;

protected:
	GUI::Debugger *getConsole() override;
	bool initializeGameData() override;
	bool loadGameAssets() override;
	void createViews() override;
	void initGameDefaults() override;

private:
	SecretProfile _secretProfile;
	Views::Views *_views = nullptr;
};

// Referenced by metaengine.cpp, so that static builds link this file and its
// GameFactory::Registrar.
extern int kForceLinkSecret;

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_H
