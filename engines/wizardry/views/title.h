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

#ifndef WIZARDRY_VIEWS_TITLE_H
#define WIZARDRY_VIEWS_TITLE_H

#include "wizardry/resources/tile_image.h"
#include "wizardry/ui/title_screens.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {

/** The title screen: KANJIREA 13 to 15 for I to III, 14 for IV, 11 (PC-98 36) for V */
class Title : public TileView {
private:
	enum State {
		kStatic,     ///< only the logo
		kShowing,    ///< creatures on show
		kSliding,    ///< creatures sliding away, a row each frame
		kBlock       ///< Wizardry V's
	};

	State _state = kStatic;
	TileImage _logo;
	Common::Array<TileImage> _pictures;
	int _slide = 0;
	uint16 _key = 0;      ///< key pressed while the creatures were on show
	TitleScreens::BlockTitlePage _page = TitleScreens::kBlockTitleCredits;
	uint _ticks = 0;      ///< Wizardry V: waits since the page changed
	bool _flash = false;  ///< Wizardry V: picture 83 for a moment

	bool isOriginal() const;
	bool isWerdnaTitle() const;
	/** The key of a choice of the title: the first letter of its line */
	uint16 titleKey(uint id) const;
	void newPictures();
	void startSlide();
	void keyAfterSlide(uint16 key);
	void startBlockTitle();
	void blockTick();
	/** S)TART GAME or M)AKE SCENARIO DISK, from message 120 */
	void blockKey(uint16 key);

protected:
	void drawTiles(TextWindow &window) override;
	void timeout() override;

public:
	Title() : TileView(false) {}

	void leave();

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Wizardry

#endif
