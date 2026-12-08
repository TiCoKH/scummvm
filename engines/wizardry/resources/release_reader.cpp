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
#include "wizardry/resources/messages.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

void ReleaseReader::openText(MessageFile &messages, TextSetup &setup) {
	if (!messages.open(_profile.asciiText, _profile.huffman))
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

ReleaseReader *createReleaseReader(const Profile *profile) {
	if (!profile)
		return nullptr;

	switch (profile->platform) {
	case Common::kPlatformPC98:
		return new Pc98Reader(*profile);
	default:
		return new IbmReader(*profile);
	}
}

} // End of namespace Wizardry
