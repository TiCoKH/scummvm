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
#include "common/ptr.h"
#include "common/system.h"
#include "graphics/paletteman.h"
#include "wizardry/wizardry.h"
#include "wizardry/data/format/scenario_format.h"

namespace Wizardry {

Globals *g_globals;

Globals::Globals() {
	g_globals = this;
}

Globals::~Globals() {
	g_globals = nullptr;
}

void Globals::setup() {
	ReleaseReader &reader = *g_engine->getReader();
	const Profile &profile = reader.profile();
	const GfxSet &gfx = g_engine->getGfxSet();

	if (!_renderer.open(gfx, reader))
		error("Could not load the character set %s", gfx.charset);
	applyPalette();

	// Not every graphics set has pictures
	_pictures.open(profile, gfx);

	loadMessages();

	// The releases that can be played cannot do without their scenario
	const bool wizardry5 = _rules.isBlockMaze();
	const bool hasScenario = reader.openScenario(_scenarioFile);
	if (g_engine->hasTown() && !hasScenario)
		error("Could not read %s: it is missing, or not a scenario file of the kind expected", profile.scenario);

	Common::ScopedPtr<ScenarioFormat> format(reader.createScenarioFormat());
	_scenario.clear();
	if (hasScenario)
		format->load(_scenarioFile, _scenario);

	if (hasScenario && g_engine->hasTown() && wizardry5) {
		// The characters are in a file of their own, one record after
		// another; the table of contents counts them
		const uint count = _scenarioFile.type(kRecordCharacter).count;
		Common::Array<byte> data;
		if (!reader.openPlayersWizardry5(_scenarioFile, data))
			data.clear();
		if (!format->loadPlayers(data.data(), data.size(), count, _scenario) || !_party.loadRoster(_scenario))
			error("Could not read the characters of %s", kPlayerFileWizardry5);
		if (!_items.load(_scenario) || !_monsters.load(_scenario) || !_rewards.load(_scenario))
			error("%s does not have the expected item and monster records", profile.scenario);
		reader.completeRoster(_party, _items);
		_blockLevels.reset(_scenario);
	} else if (hasScenario && g_engine->hasTown()) {
		if (!_party.loadRoster(_scenario) || !_items.load(_scenario) || !_monsters.load(_scenario) ||
				!_rewards.load(_scenario))
			error("%s does not have the expected character, item and monster records", profile.scenario);
		reader.completeRoster(_party, _items);
	} else if (hasScenario && (_rules.galleryRecords || wizardry5)) {
		// Only for the gallery. A list whose records are of no layout
		// known stays empty.
		_items.load(_scenario);
		_monsters.load(_scenario);
		_rewards.load(_scenario);
	}

	if (hasScenario && g_engine->hasTown())
		_party.museum().reset(_monsters.size(), _items.size(), _scenarioFile.monsterHistory(),
			_scenarioFile.itemHistory());
}

void Globals::loadMessages() {
	TextSetup text;
	g_engine->getReader()->openText(_messages, text);

	_renderer.setWideFont(text.wideFont);
	_kanaText = text.kana;
	for (int i = 0; i < TextSetup::kTitleLines; ++i)
		_titleLines[i] = text.titleLines[i];
	_tiles.setTextCoding(text.coding);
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
