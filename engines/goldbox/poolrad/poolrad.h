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

#ifndef GOLDBOX_POOLRAD_POOLRAD_H
#define GOLDBOX_POOLRAD_POOLRAD_H

#include "common/hashmap.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/poolrad/overland_map.h"
#include "goldbox/poolrad/poolrad_profile.h"
#include "goldbox/poolrad/wilderness_atlas.h"
#include "goldbox/poolrad/wilderness_travel.h"

namespace Goldbox {
namespace Poolrad {

namespace Views {
struct Views;
}

/** Pool of Radiance: tile wilderness, PC-98 text, its files and saves. */
class PoolradEngine : public Classic::ClassicEngine {
public:
	PoolradEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~PoolradEngine() override;
	void initializePath(const Common::FSNode &gamePath) override;
	Classic::LocationKind classifyLocation(uint8 eclId, uint8 view3dFlag) const override;

	bool saveGameSlotX86(char slotLetter, Common::String &errorMessage) override;
	bool saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) override;
	bool loadGameSlotX86(char slotLetter, Common::String &errorMessage) override;

	bool isSaveSlotUsed(char slotLetter) const override;
	Common::String saveFileName(char slotLetter) const override;
	Common::String rosterListFile() const override;
	::Goldbox::Data::ADnDCharacter *loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) override;
	bool saveNewCharacter(::Goldbox::Data::ADnDCharacter *character,
		const Common::Path &savePath) override;
	void drawOverland(Surface &s, uint8 mapType, const TilePos &pos) override;
	Classic::Views::Dialogs::CharacterProfile *createCharacterProfile(
			const Common::String &name) const override;

	/**
	 * Native (ScummVM) save/load serializer override. Drives the
	 * versioned NativeSave schema against this engine's authoritative state.
	 * Distinct from the legacy DOS path above.
	 */
	Common::Error syncGameState(Common::Serializer &s) override;

	/**
	 * Native LOAD is transactional. We override loadGameStream
	 * so the load runs over the RAW stream (readInto -> validate -> commit)
	 * instead of through the Serializer seam used for saving: a Serializer
	 * hides the stream, and a short read on a MemoryReadStream sets only eos()
	 * (not err()), so end-of-stream truncation would otherwise be invisible. A
	 * failed load leaves the previous game fully usable. Saving still routes
	 * through the base saveGameStream -> syncGame -> syncGameState path.
	 */
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	/**
	 * Native save is only offered at a stable save boundary, through
	 * Engine::nativeSaveAllowed(context): never in combat/rest/modal contexts.
	 */
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Loading replaces the party, so it is only offered where nothing still
	 * holds the old one: at a save boundary, or in the menus before the game.
	 */
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * True only when the current context
	 * supports a clean native save (stable dungeon/wilderness map state, VM not
	 * suspended mid-script, no unresolved host request / pending transaction).
	 * Feeds canSaveGameStateCurrently so saving is DISABLED, not advertised, in
	 * unsupported combat/rest/modal contexts.
	 */
	bool isSaveBoundaryStable() const;

protected:
	bool initializeGameData() override;
	bool loadGameAssets() override;
	const Gfx::PointerSet *mousePointers() const override;
	void loadDaxFiles();
	/** PC-98 Japanese: japanese_global_strings.yml over the English strings. */
	void loadJapaneseStrings();
	/** PC-98 English translation: poolrad98english.dat, the scripts' English. */
	void loadEnglishScripts();
	/** The English of a PC-98 script string by its 0x80 tag address. */
	static bool translateScriptString(uint16 tagAddr, Common::String &text);
	Common::HashMap<uint32, Common::String> _englishScripts;
	bool _pc98English = false;
	GUI::Debugger *getConsole() override;
	void createViews() override;
	void initGameDefaults() override;
	bool hasEnding() const override { return true; }
	void showEnding() override;
	// Opens the river once Yarash is beaten.
	void onLocationChanged() override;
	void beginTravelStep(::Goldbox::Data::PlayerCharacter *selection) override;
	// MovePartyWilderness tail after ONMOVE: the step, then ONSEARCH.
	void finishTravelStep() override;

private:
	/** Write SAVGAMx.DAT and the party files in a platform's save format. */
	bool saveLegacyGame(char slotLetter, const Common::Path &savePath,
		const ::Goldbox::Data::DaxFormat &format, Common::String &errorMessage);

	PoolradProfile _poolradProfile;
	Poolrad::Views::Views *_views = nullptr;
	WildernessAtlas _wildernessAtlas;
	OverlandMap _overlandMap;
	// The wilderness step in progress.
	WildernessTravel::Compass _travelDir = WildernessTravel::Compass();
	::Goldbox::Data::PlayerCharacter *_travelSelection = nullptr;

	void loadWildernessAtlas();
};

// Referencing this symbol from metaengine.cpp forces the archive member
// containing this file's GameFactory::Registrar to be linked into static
// builds (module.mk builds each engine as a real .a, so otherwise nothing
// would pull in an object whose only effect is a static initializer).
extern int kForceLinkPoolrad;

} // namespace Poolrad
} // namespace Goldbox

#endif
