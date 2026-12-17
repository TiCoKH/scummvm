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
#ifndef WIZARDRY_UI_BATTLE_PICTURES_H
#define WIZARDRY_UI_BATTLE_PICTURES_H

#include "wizardry/gfx/tile_screen.h"
#include "wizardry/resources/picture_file.h"

namespace Wizardry {

/**
 * The pictures of a fight, up to four side by side. One whose owner is
 * gone sinks out of sight a row at a time before the others close up
 * (CUTIL 32 to 37; CINIT 19 to 24 in Wizardry IV).
 */
class BattlePictures {
private:
	enum {
		kMaxPictures = 4,
		kRows = 5       ///< height of a picture
	};

	struct Picture {
		int id = 0;
		int sunk = 0;   ///< rows it has sunk
		TileImage image;
	};

	Common::Array<Picture> _pictures;

public:
	void clear() { _pictures.clear(); }

	/** Shows these pictures of the file, from the left; 0 leaves a gap */
	void show(const Common::Array<int> &ids, const PictureFile &file);

	/**
	 * Sinks the first picture that is not among those left by a row
	 * @returns false if all of them are out of sight
	 */
	bool sink(const Common::Array<int> &left);

	/** To be drawn before the windows, which hide what has sunk below them */
	void draw(TileScreen &screen) const;
};

} // End of namespace Wizardry

#endif
