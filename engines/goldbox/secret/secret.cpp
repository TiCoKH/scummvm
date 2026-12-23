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

#include "goldbox/secret/secret.h"
#include "common/file.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/game_factory.h"
#include "goldbox/gen2/gen2_console.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/runtime/treasure_pool.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/data/secret_random_item.h"
#include "goldbox/secret/secret_frames.h"
#include "goldbox/secret/secret_saves.h"
#include "goldbox/secret/views/dialogs/secret_character_profile.h"
#include "goldbox/secret/views/dialogs/secret_store_dialog.h"
#include "goldbox/secret/views/dialogs/secret_temple_dialog.h"
#include "goldbox/secret/views/dialogs/secret_vault_dialog.h"
#include "goldbox/secret/views/views.h"

namespace Goldbox {
namespace Secret {

namespace {

const uint16 kDifficultyAddr = 0x4CF4;
// PrintPositionAndTime: a position to show instead of the party's, 255 for
// none, and quarter turns to add to its direction.
const uint16 kStatusXAddr = 0x4CFD;
const uint16 kStatusYAddr = 0x4CFE;
const uint16 kFacingOffsetAddr = 0x4CFF;
const uint8 kNoStatusX = 0xFF;
// What a script asks of a fight, and what it learns afterwards.
const uint16 kNoExperienceAddr = 0x4CF5;
const uint16 kFirstFoeDownAddr = 0x4CF8;
const uint16 kMonstersDefeatedAddr = 0x7EC8;
const uint16 kNoCombatItemsAddr = 0x7EE3;
const uint16 kMirrorDuelAddr = 0x7EE6;
const uint16 kMonsterThac0Addr = 0x7F70;
const uint16 kPartyThac0Addr = 0x7F71;
const uint16 kPartyMoveAddr = 0x7F72;

// Creatures' own weapons, never part of the treasure.
const uint8 kFirstNaturalWeapon = 55;
const uint8 kLastNaturalWeapon = 57;

const uint8 kFirstDataFile = 2;
const uint8 kFirstScript = 17;

const uint8 kFirstBigPicture = 112;
const uint8 kLastBigPicture = 119;

} // namespace

SecretEngine::SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Gen2::Gen2Engine(syst, gameDesc) {
	setProfile(&_secretProfile);
}

SecretEngine::~SecretEngine() {
	delete _views;
}

GUI::Debugger *SecretEngine::getConsole() {
	return new Gen2::Console();
}

bool SecretEngine::initializeGameData() {
	Common::File items;
	if (!items.open("items")) {
		warning("Cannot open the ITEMS file");
		return false;
	}
	Engine::gItemProps.load(items);
	items.close();

	if (!_strings.load(profile().stringsFile()))
		error("Failed to open %s", profile().stringsFile());
	return true;
}

bool SecretEngine::loadGameAssets() {
	Surface::setupPalette();

	// DAX families by file number, a bit each. Areas 1-6 share files 1-3 two
	// by two, and a block number is almost always in one file only.
	static const uint16 kFile1 = 0x02;
	static const uint16 kFiles1To3 = 0x0E;
	static const Data::DaxFileManager::Family kFamilies[] = {
		{ Data::DaxFamily::k8x8d, 0x2E }, // 1-3, and 5 with the font
		{ Data::DaxFamily::kDungcom, 0 },
		{ Data::DaxFamily::kSky, 0 },
		{ Data::DaxFamily::kGeo, kFiles1To3 },
		{ Data::DaxFamily::kPic, 0x3E }, // 1-5
		{ Data::DaxFamily::kBigpic, kFiles1To3 },
		{ Data::DaxFamily::kCPic, kFile1 },
		{ Data::DaxFamily::kMonCha, kFile1 },
		{ Data::DaxFamily::kMonItm, kFile1 },
		{ Data::DaxFamily::kMonSpc, kFile1 },
		{ Data::DaxFamily::kItem, kFiles1To3 },
		{ Data::DaxFamily::kSprit, kFile1 },
		{ Data::DaxFamily::kWalldef, kFiles1To3 },
		{ Data::DaxFamily::kEcl, kFiles1To3 },
		{ Data::DaxFamily::kSound, 0 },
		{ Data::DaxFamily::kTitle, 0 },
		{ Data::DaxFamily::kCBody, 0 },
		{ Data::DaxFamily::kCHead, 0 },
		{ Data::DaxFamily::kComSpr, 0 }
	};
	getDaxManager().setFamilies(kFamilies, ARRAYSIZE(kFamilies));

	_iconManager = new Gfx::IconManager();
	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();
	// The symbols: slot 4 from 8X8D block 202 (101 symbols from 256), slot 0
	// from 203.
	initFixedTileCacheSlots(202, 203, 356);
	return true;
}

void SecretEngine::createViews() {
	_views = new Views::Views();
}

void SecretEngine::initGameDefaults() {
	if (!_eclVm)
		return;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// InitializeGame: no party, no picture, the start position (7,13 facing
	// north), delay 4 and the middle difficulty.
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 7);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 13);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);
	mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 4);
	mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
	mem.write8(kDifficultyAddr, 2);
	resetToStartMenu();
}

bool SecretEngine::tick() {
	const bool handled = Gen2Engine::tick();
	if (_startOverPending) {
		_startOverPending = false;
		startOver();
		// ResetGameState faces east, a new game north.
		_eclVm->getMemory().write8(profile().gameConfig().getLayoutAccess()
			.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 1);
	}
	return handled;
}

Classic::LocationKind SecretEngine::classifyLocation(uint8 eclId,
		uint8 view3dFlag) const {
	// No script leaves the 3D view.
	(void)eclId;
	(void)view3dFlag;
	return Classic::LocationKind::Dungeon;
}

Classic::Views::Dialogs::CharacterProfile *SecretEngine::createCharacterProfile(
		const Common::String &name) const {
	return new Views::Dialogs::SecretCharacterProfile(name);
}

Classic::Views::Dialogs::ShopBaseDialog *SecretEngine::createServiceDialog(
		uint8 shopType) const {
	switch (shopType) {
	case Classic::Views::Dialogs::SHOP_STORE:
		return new Views::Dialogs::SecretStoreDialog("Store");
	case Classic::Views::Dialogs::SHOP_TEMPLE:
		return new Views::Dialogs::SecretTempleDialog("Temple");
	case Classic::Views::Dialogs::SHOP_VAULT:
		return new Views::Dialogs::SecretVaultDialog("Vault");
	default:
		return Gen2Engine::createServiceDialog(shopType);
	}
}

bool SecretEngine::isBigPicture(uint8 picId) const {
	return picId >= kFirstBigPicture && picId <= kLastBigPicture;
}

void SecretEngine::adjustStatusLine(int &x, int &y, uint8 &dir, bool &hideCoords) const {
	hideCoords = false;
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	if (mem->read8(kStatusXAddr) != kNoStatusX) {
		x = mem->read8(kStatusXAddr);
		y = mem->read8(kStatusYAddr);
	}
	dir = (dir + mem->read8(kFacingOffsetAddr) * 2) & 7;
}

bool SecretEngine::areaMapAvailable() const {
	const ECL::AddressSpace *mem = getEclMemory();
	return Gen2Engine::areaMapAvailable()
		&& (!mem || mem->read8(kStatusXAddr) == kNoStatusX);
}

uint8 SecretEngine::difficultyLevel() const {
	const ECL::AddressSpace *mem = getEclMemory();
	return mem ? mem->read8(kDifficultyAddr) : 2;
}

void SecretEngine::setDifficultyLevel(uint8 level) {
	if (ECL::AddressSpace *mem = getEclMemory())
		mem->write8(kDifficultyAddr, level);
}

void SecretEngine::adjustLoadedMonster(Data::ADnDCharacter &monster) const {
	// The difficulty scales a foe's hit points from a half to one and a half.
	const uint8 difficulty = difficultyLevel();
	if (difficulty > 4 || monster.combatSide != Data::CS_ENEMY)
		return;
	const uint8 current = static_cast<uint8>(
		monster.hitPoints.current * (difficulty + 2) / 4);
	const uint8 max = static_cast<uint8>(monster.hitPoints.max * (difficulty + 2) / 4);
	const bool none = current == 0 || max == 0;
	monster.hitPoints.current = none ? 1 : current;
	monster.hitPoints.max = none ? 1 : max;
}

void SecretEngine::preparePostCombat(Classic::PostCombatInput &input,
		const Common::Array<Data::PlayerCharacter *> &roster) const {
	Classic::PostCombatRules &rules = input.rules;
	rules.onlyFallenFoes = true;
	rules.ignoreCopper = true;
	rules.onlyMonsterMoney = true;
	rules.allItems = true;
	rules.clericWisdom = 14;
	rules.warriorBonus = true;
	rules.mirrorDuelRevives = true;
	rules.fledLosesTreasure = true;
	rules.treasureLine = true;
	rules.genderedShare = true;

	for (uint i = 0; i < roster.size(); ++i) {
		const Data::ADnDCharacter *adnd =
			dynamic_cast<const Data::ADnDCharacter *>(roster[i]);
		if (adnd)
			input.combatants[i].npcTreasureShare = adnd->modified;
	}

	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	input.noExperience = mem->read8(kNoExperienceAddr) != 0;
	input.noCombatItems = mem->read8(kNoCombatItemsAddr) == 1;
	input.mirrorDuel = mem->read8(kMirrorDuelAddr) != 0;
}

void SecretEngine::finishPostCombat(const Classic::PostCombatResult &result) {
	Common::Array<Data::Items::CharacterItem> &treasure = getTreasurePool().items();
	for (uint i = treasure.size(); i-- > 0;) {
		if (treasure[i].typeIndex >= kFirstNaturalWeapon &&
				treasure[i].typeIndex <= kLastNaturalWeapon)
			treasure.remove_at(i);
	}

	// The effects that end with a fight.
	static const uint8 kFightEffects[] = {
		3, 11, 21, 23, 27, 35, 40, 31, 51, 52, 53
	};
	Data::Effects::EffectSystem effects(effectsRuntime());
	for (Data::PlayerCharacter *member : getParty()) {
		if (!member || member->combatSide != Data::CS_PARTY)
			continue;
		if (Data::Effects::CharacterEffects *list = member->getEffects()) {
			for (uint i = 0; i < ARRAYSIZE(kFightEffects); ++i)
				effects.removeEffectById(*member, *list, kFightEffects[i]);
		}
		if (Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(member))
			adnd->recalcCombatStats();
	}

	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	uint8 outcome = result.result;
	if (outcome == 0 && result.foeRan)
		outcome = 1;
	mem->write8(ECL::getOpcodeLayout().vmGlobalField(
		kVmGlobalFieldCombatResult).vmAddr, outcome);
	mem->write8(kMonstersDefeatedAddr, (uint8)result.monstersDefeated);
	if (result.firstFoeDown)
		mem->write8(kFirstFoeDownAddr, 1);

	static const uint16 kRequests[] = {
		kMonsterThac0Addr, kPartyThac0Addr, kPartyMoveAddr,
		kNoCombatItemsAddr, kMirrorDuelAddr, kNoExperienceAddr
	};
	for (uint i = 0; i < ARRAYSIZE(kRequests); ++i)
		mem->write8(kRequests[i], 0);
}

bool SecretEngine::fallenPartyRecovers() const {
	const ECL::AddressSpace *mem = getEclMemory();
	return mem && mem->read8(kMirrorDuelAddr) != 0;
}

bool SecretEngine::leaveDefeatedGame() {
	_startOverPending = true;
	return true;
}

Data::Items::CharacterItem SecretEngine::rollTreasureItem(
		Data::Items::IItemRollSource &source) const {
	const uint8 type = rollItemType(source);
	return generateItem(type, source);
}

uint8 SecretEngine::startScriptId(uint8 savedId) {
	if (savedId != 0)
		return savedId;
	getDaxManager().setGameArea(kFirstDataFile);
	return kFirstScript;
}

void SecretEngine::drawViewBackdrop(Surface &s, uint8 dir) {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		ClassicEngine::drawViewBackdrop(s, dir);
		return;
	}
	_backdrop.draw(s, *mem, profile().gameConfig().getLayoutAccess(), dir);
}

bool SecretEngine::drawMainScreenFrame(Surface &s, bool showView) {
	drawMainFrame(s, showView);
	return true;
}

bool SecretEngine::drawGameFrame(Surface &s, int startX, int startY, int endX,
		int endY, uint32 bgColor, uint32 tpColorIndex) {
	drawFrame(s, startX, startY, endX, endY, bgColor, tpColorIndex);
	return true;
}

const Gen2::SaveFormat &SecretEngine::saveFormat() const {
	static const Gen2::SaveFormat kFormat = {
		kPartyExt, kRosterExt, 0, {
			7, 13, 0, 0, 0, 0, 0, 0, 0, 1, 0,
			0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
		}
	};
	return kFormat;
}

Common::String SecretEngine::characterFileBase(const Common::String &name) const {
	return Secret::characterFileBase(name);
}

Data::ADnDCharacter *SecretEngine::loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext, Common::String &errorMessage) const {
	return Secret::loadCharacterFiles(dir, base, ext, errorMessage);
}

bool SecretEngine::saveCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext,
		Data::ADnDCharacter &character) const {
	SecretCharacter *pc = dynamic_cast<SecretCharacter *>(&character);
	return pc && Secret::saveCharacterFiles(dir, base, ext, *pc);
}

void SecretEngine::removeSideFiles(const Common::Path &dir,
		const Common::String &base) const {
	Gen2::removeFile(dir, base + kItemsExt);
	Gen2::removeFile(dir, base + kEffectsExt);
}

int kForceLinkSecret = 0;

namespace {
GameFactory::Registrar<SecretEngine> sSecretRegistrar(GAMETYPE_SECRET);
} // End of anonymous namespace

} // namespace Secret
} // namespace Goldbox
