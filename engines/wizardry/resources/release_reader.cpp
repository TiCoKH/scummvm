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
#include "common/textconsole.h"
#include "wizardry/resources/release_reader.h"
#include "wizardry/data/format/scenario_format.h"
#include "wizardry/resources/charset.h"
#include "wizardry/resources/files.h"
#include "wizardry/data/format/message_format.h"
#include "wizardry/resources/scenario_file.h"
#include "wizardry/resources/tile_image.h"
#include "wizardry/game/party.h"

namespace Wizardry {

bool ReleaseReader::openCharSet(const GfxSet &gfx, CharSet &charset) const {
	Common::Array<byte> data;
	charset.create(gfx.tileW, gfx.tileH, 0);
	if (!gfx.charset || !readFile(gfx.charset, data))
		return false;

	// Glyphs have one plane on every machine
	const uint glyphBytes = tileDataSize(gfx.tileH, 1);
	const uint count = data.size() / glyphBytes;
	charset.create(gfx.tileW, gfx.tileH, count);
	for (uint i = 0; i < count; ++i)
		decodeTile(&data[i * glyphBytes], glyphBytes, charset.glyphPixels(i), gfx.tileW, gfx.tileW, gfx.tileH, 1);

	return count != 0;
}

void ReleaseReader::openText(MessageData &messages, TextSetup &setup) {
	if (!MessageFormat::openOriginal(_profile.asciiText, _profile.huffman, messages))
		error("Could not load the messages from %s", _profile.asciiText);

	for (int i = 0; i < TextSetup::kTitleLines; ++i)
		setup.titleLines[i] = messages.get(TextSetup::kTitleFirst + i);
}

bool ReleaseReader::openScenario(ScenarioFile &scenario) const {
	// Wizardry IV and V compress their records with the table of their text
	const bool wizardry5 = _profile.game == kWizardry5;
	const char *packed = (_profile.game == kWizardry4 || wizardry5) ? _profile.huffman : nullptr;
	return scenario.open(_profile.scenario, packed, wizardry5);
}

ScenarioFormat *ReleaseReader::createScenarioFormat() const {
	return ScenarioFormat::create((GameType)_profile.game);
}

bool ReleaseReader::openPlayersWizardry5(const ScenarioFile &scenario, Common::Array<byte> &data) const {
	// The file may hold more than the table of contents counts
	return readFile(kPlayerFileWizardry5, data);
}

ReleaseReader *createReleaseReader(const Profile &profile) {
	switch (profile.platform) {
	case Common::kPlatformPC98:
		return new Pc98Reader(profile);
	case Common::kPlatformPSX:
		return new SagaReader(profile);
	case Common::kPlatformWindows:
		return new NewAgeReader(profile);
	default:
		return new IbmReader(profile);
	}
}

} // End of namespace Wizardry
