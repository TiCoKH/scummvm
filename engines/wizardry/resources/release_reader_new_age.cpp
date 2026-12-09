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

#include "wizardry/resources/release_reader.h"
#include "wizardry/data/format/new_age_format.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/party.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

bool NewAgeReader::openScenario(ScenarioFile &scenario) const {
	return scenario.openNewAge(_profile.scenario, _profile.game == kWizardry5);
}

ScenarioFormat *NewAgeReader::createScenarioFormat() const {
	return new NewAgeFormat(_profile.game == kWizardry5);
}

bool NewAgeReader::openPlayersWizardry5(const ScenarioFile &scenario, Common::Array<byte> &data) const {
	// The scenario holds the characters New Age starts with
	const uint count = scenario.type(kRecordCharacter).count;
	if (scenario.type(kRecordCharacter).recordSize != ScenarioFile::kNewAgeCharacter5Size)
		return false;
	data.resize(count * Character::kRecordSizeWizardry5);
	for (uint i = 0; i < count; ++i) {
		const byte *record = scenario.record(kRecordCharacter, i);
		if (!record)
			return false;
		NewAgeFormat::makePlayerRecord(record, &data[i * Character::kRecordSizeWizardry5]);
	}
	return count > 0;
}

void NewAgeReader::completeRoster(Party &party, const ItemList &items) const {
	// New Age does not keep armour class, hits and saves of Wizardry V
	if (_profile.game != kWizardry5)
		return;
	for (uint i = 0; i < party.rosterSize(); ++i)
		Equip::recalcWizardry5(party.rosterEntry(i), items);
}

} // End of namespace Wizardry
