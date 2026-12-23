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

#include "goldbox/gen2/gen2_engine.h"
#include "goldbox/gen2/gen2_view3d.h"
#include "goldbox/secret/secret_profile.h"

namespace Goldbox {
namespace Secret {

namespace Views {
struct Views;
}

/**
 * Secret of the Silver Blades (DOS v1.3). So far: its files, rules, the
 * introduction, the party menu, characters, saves, scripts, exploring and
 * combat. Its magic follows.
 */
class SecretEngine : public Gen2::Gen2Engine {
public:
	SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~SecretEngine() override;

	Classic::LocationKind classifyLocation(uint8 eclId, uint8 view3dFlag) const override;

	Classic::Views::Dialogs::CharacterProfile *createCharacterProfile(
			const Common::String &name) const override;
	Classic::Views::Dialogs::ShopBaseDialog *createServiceDialog(
			uint8 shopType) const override;
	uint8 campPictureId() const override { return 59; }
	uint8 lootPictureId() const override { return 60; }
	bool isBigPicture(uint8 picId) const override;
	void adjustStatusLine(int &x, int &y, uint8 &dir, bool &hideCoords) const override;
	bool areaMapAvailable() const override;
	bool hasDifficultyLevels() const override { return true; }
	uint8 difficultyLevel() const override;
	void setDifficultyLevel(uint8 level) override;
	void adjustLoadedMonster(Data::ADnDCharacter &monster) const override;
	void preparePostCombat(Classic::PostCombatInput &input,
		const Common::Array<Data::PlayerCharacter *> &roster) const override;
	void finishPostCombat(const Classic::PostCombatResult &result) override;
	bool fallenPartyRecovers() const override;
	bool leaveDefeatedGame() override;
	Data::Items::CharacterItem rollTreasureItem(
			Data::Items::IItemRollSource &source) const override;
	uint8 startScriptId(uint8 savedId) override;
	void drawViewBackdrop(Surface &s, uint8 dir) override;
	bool drawMainScreenFrame(Surface &s, bool showView) override;
	bool drawGameFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) override;

protected:
	GUI::Debugger *getConsole() override;
	bool initializeGameData() override;
	bool loadGameAssets() override;
	void createViews() override;
	void initGameDefaults() override;
	bool tick() override;

	const Gen2::SaveFormat &saveFormat() const override;
	Common::String characterFileBase(const Common::String &name) const override;
	Data::ADnDCharacter *loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext,
		Common::String &errorMessage) const override;
	bool saveCharacterFiles(const Common::Path &dir, const Common::String &base,
		const char *ext, Data::ADnDCharacter &character) const override;
	void removeSideFiles(const Common::Path &dir,
		const Common::String &base) const override;

private:
	SecretProfile _secretProfile;
	Views::Views *_views = nullptr;
	Gen2::Backdrop _backdrop;
	/** Start over once the running script and views have returned. */
	bool _startOverPending = false;
};

// Referenced by metaengine.cpp, so that static builds link this file and its
// GameFactory::Registrar.
extern int kForceLinkSecret;

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_H
