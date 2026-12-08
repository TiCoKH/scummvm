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

#include "wizardry/data/globals.h"
#include "wizardry/libs/file.h"
#include "wizardry/libs/memory.h"
#include "common/file.h"
#include "common/system.h"
#include "graphics/paletteman.h"
#include "wizardry/gfx/palette.h"
#include "wizardry/wizardry.h"
#include "wizardry/libs/wizardry_archive.h"

namespace Wizardry {

Globals *g_globals;

Globals::Globals() {
	g_globals = this;
}

Globals::~Globals() {
	g_globals = nullptr;
	delete _normalFont;
	delete _gfxFont;
}

void Globals::setup() {
	const bool isApple = g_engine->getFamily() == kFamilyApple;
	_rules = makeRules(g_engine->getProfile(), g_engine->getGameType());

	// Setup file access. The Apple II release needs an archive that gives
	// names to parts of its scenario file. All other releases are plain
	// files in the game folder, named in the engine's profile.
	if (isApple) {
		WizardryArchive *arc;
		if (g_engine->isDiskImage())
			arc = new Compressed::WizardryV1Archive();
		else
			arc = new Uncompressed::Wizardry1V1Archive();
		SearchMan.add("dsk", arc, 1);

		Gfx::setupPalette();

		File f1("font");
		_normalFont = new WizardryFontV1(f1);
		File f2("gfx_font");
		_gfxFont = new WizardryFontV1(f2);
	} else {
		ReleaseReader &reader = *g_engine->getReader();
		const Profile &profile = reader.profile();
		const GfxSet &gfx = g_engine->getGfxSet();

		if (!_renderer.open(gfx))
			error("Could not load the character set %s", gfx.charset);
		applyPalette();

		// Not every graphics set has pictures
		_pictures.open(profile, gfx);

		loadMessages();

		// The releases that can be played cannot do without their scenario
		const bool wizardry5 = g_engine->getGameType() == kWizardry5;
		const bool hasScenario = reader.openScenario(_scenario);
		if (g_engine->hasTown() && !hasScenario)
			error("Could not read %s: it is missing, or not a scenario file of the kind expected", profile.scenario);
		const bool keptExperience = g_engine->getGameType() == kWizardry2 || g_engine->getGameType() == kWizardry3;
		if (hasScenario && g_engine->hasTown() && wizardry5) {
			// The characters are in a file of their own, one record after
			// another; the table of contents counts them
			Common::File players;
			Common::Array<byte> data;
			if (players.open(Common::Path(kPlayerFileWizardry5)) && players.size() > 0) {
				data.resize(players.size());
				if (players.read(data.data(), data.size()) != data.size())
					data.clear();
			}
			if (!_party.loadRosterWizardry5(data.data(), data.size(), _scenario.type(kRecordCharacter).count))
				error("Could not read the characters of %s", kPlayerFileWizardry5);
			if (!_items.load(_scenario) || !_monsters.load(_scenario, false) || !_rewards.load(_scenario))
				error("%s does not have the expected item and monster records", profile.scenario);
			_blockLevels.reset(_scenario);
		} else if (hasScenario && g_engine->hasTown()) {
			// Wizardry III keeps the items carried as their number plus 1000
			const int16 itemBase = (g_engine->getGameType() == kWizardry3) ? 1000 : 0;
			if (!_party.loadRoster(_scenario, itemBase) || !_items.load(_scenario) || !_monsters.load(_scenario, keptExperience) ||
					!_rewards.load(_scenario))
				error("%s does not have the expected character, item and monster records", profile.scenario);
		} else if (hasScenario && (g_engine->hasScenarioData() || wizardry5)) {
			// Only for the gallery. A list whose records are not of the
			// expected size stays empty.
			_items.load(_scenario);
			_monsters.load(_scenario, keptExperience);
			_rewards.load(_scenario);
		}
	}

#if 0
	_SCNTOCBL = FINDFILE(DRIVE1, "scenario.data");
	assert(_SCNTOCBL >= 0);
	UNITREAD(DRIVE1, _IOCACHE, sizeof(_IOCACHE), _SCNTOCBL);
	_SCNTOC.load(_IOCACHE);
#endif
}

void Globals::loadMessages() {
	TextSetup text;
	g_engine->getReader()->openText(_messages, text);

	_renderer.setWideFont(text.wideFont);
	_kanaText = text.kana;
	for (int i = 0; i < TextSetup::kTitleLines; ++i)
		_titleLines[i] = text.titleLines[i];
	_tiles.setTwoByteText(text.twoByte);
}

void Globals::applyPalette() {
	g_engine->getReader()->setColours(_renderer);

	g_system->getPaletteManager()->setPalette(_renderer.palette(), 0, _renderer.paletteSize());
}

void Globals::present() {
	Graphics::Screen *screen = g_events->getScreen();
	Common::Rect area;

	if (screen && _renderer.render(_tiles, (byte *)screen->getPixels(), screen->pitch, area))
		screen->addDirtyRect(area);
}

} // namespace Wizardry
