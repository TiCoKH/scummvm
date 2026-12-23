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


#ifndef GOLDBOX_SECRET_VIEWS_ADD_CHARACTER_VIEW_H
#define GOLDBOX_SECRET_VIEWS_ADD_CHARACTER_VIEW_H

#include "goldbox/gen2/views/add_character_view.h"

namespace Goldbox {
namespace Secret {
namespace Views {

/** AddCharacterMenu: from Silver Blades or Curse. */
class AddCharacterView : public Gen2::Views::AddCharacterView {
public:
	AddCharacterView();

protected:
	void listSource(int source, const Common::Path &dir,
		const Common::StringArray &party,
		Common::Array<Gen2::ImportEntry> &entries) override;
	Data::ADnDCharacter *loadSourceFile(int source, const Common::Path &dir,
		const Common::String &file, Common::String &errorMessage) override;
};

} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_ADD_CHARACTER_VIEW_H
