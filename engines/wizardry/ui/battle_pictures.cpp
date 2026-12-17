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

#include "wizardry/ui/battle_pictures.h"
#include "wizardry/ui/title_screens.h"

namespace Wizardry {

void BattlePictures::show(const Common::Array<int> &ids, const PictureFile &file) {
	_pictures.clear();
	for (uint i = 0; i < MIN<uint>(ids.size(), kMaxPictures); ++i) {
		Picture picture;
		picture.id = ids[i];
		if (picture.id > 0)
			file.load(picture.id, picture.image);
		_pictures.push_back(picture);
	}
}

bool BattlePictures::sink(const Common::Array<int> &left) {
	uint next = 0;
	for (uint i = 0; i < _pictures.size(); ++i) {
		Picture &picture = _pictures[i];
		if (next < left.size() && left[next] == picture.id) {
			++next;
		} else if (picture.sunk < kRows) {
			++picture.sunk;
			return true;
		}
	}
	return false;
}

void BattlePictures::draw(TileScreen &screen) const {
	// CINIT 21: the same places as the title's creatures
	for (uint i = 0; i < _pictures.size(); ++i) {
		const Picture &picture = _pictures[i];
		if (!picture.image.empty() && picture.sunk < kRows)
			screen.addImage(picture.image, 2 + TitleScreens::titlePictureColumn(_pictures.size(), i),
				2 + TitleScreens::kTitlePictureRow + picture.sunk);
	}
}

} // End of namespace Wizardry
