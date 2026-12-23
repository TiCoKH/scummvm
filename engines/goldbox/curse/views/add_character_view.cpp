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


#include "goldbox/curse/views/add_character_view.h"
#include "goldbox/curse/curse_saves.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Curse {
namespace Views {

namespace {

/** The menu words, in the order of ImportSource. */
Common::StringArray sourceNames() {
	Common::StringArray names;
	names.push_back(VmInterface::getString("addchar.curse"));
	names.push_back(VmInterface::getString("addchar.pool"));
	names.push_back(VmInterface::getString("addchar.hillsfar"));
	return names;
}

} // namespace

AddCharacterView::AddCharacterView()
		: Gen2::Views::AddCharacterView(sourceNames()) {
}

void AddCharacterView::listSource(int source, const Common::Path &dir,
		const Common::StringArray &party,
		Common::Array<Gen2::ImportEntry> &entries) {
	listImportSource((ImportSource)source, dir, party, entries);
}

Data::ADnDCharacter *AddCharacterView::loadSourceFile(int source,
		const Common::Path &dir, const Common::String &file,
		Common::String &errorMessage) {
	return loadImportFile((ImportSource)source, dir, file, errorMessage);
}

} // namespace Views
} // namespace Curse
} // namespace Goldbox
