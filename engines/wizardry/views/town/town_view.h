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

#ifndef WIZARDRY_VIEWS_TOWN_TOWN_VIEW_H
#define WIZARDRY_VIEWS_TOWN_TOWN_VIEW_H

#include "wizardry/ui/screens.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {
namespace Town {

/**
 * Base class for the places in town. It turns keys and mouse clicks into
 * menu choices and shows short notices; what is on screen is drawn by
 * Screens.
 */
class TownView : public TileView {
private:
	Common::String _notice;

protected:
	Menu _menu;

	/**
	 * Draws what lies behind the place: the castle heading and the party
	 */
	virtual void drawBackground(Screens &screens);

	/**
	 * Draws the place over the background
	 */
	virtual void drawTown(Screens &screens) = 0;

	/**
	 * The party as its window shows it
	 */
	virtual const Party &shownParty() const;

	/**
	 * Codes of keys that are not characters, as the original gets them
	 * from its keyboard driver
	 */
	enum {
		kKeyBackspace = 8,
		kKeyLeft = 9,
		kKeyRight = 12,
		kKeyDown = 10,
		kKeyUp = 11,
		kKeyReturn = 13,
		kKeyEscape = 27
	};

	/**
	 * Called with the result of the menu, or with -1 for a key that
	 * chooses nothing. The character is in upper case; RETURN is 13.
	 */
	virtual void choose(int result, uint16 ascii) = 0;

	/**
	 * Shows a line in the middle of the screen for a moment. Keys are
	 * ignored meanwhile.
	 */
	void notice(const Common::String &text);
	virtual void noticeDone() {}

	/**
	 * WIZARDRY 2: the beep for a key that is not taken
	 */
	static void rejectKey();

	/** What may be typed into a text */
	enum TypedKeys {
		kAnyCharacter,
		kLetters,
		kDigits
	};

	/**
	 * Types a key into a text: takes its last character away for
	 * Backspace, else adds the key. RETURN and Escape are the caller's.
	 * @returns false if the key is not taken
	 */
	static bool typeKey(Common::String &text, uint16 ascii, uint maxLength, TypedKeys keys = kAnyCharacter);

	enum {
		/** The pause of the original after it has said something: 40 timer ticks of the PC */
		kPauseFrames = kFrameRate * 40 / 18,
		/** The wait for each row a picture sinks: two timer ticks (CUTIL 35) */
		kSinkFrames = kFrameRate * 2 * 10 / 182
	};

	void drawTiles(TextWindow &window) override;
	void timeout() override;

public:
	TownView() : TileView(false) {}

	bool msgKeypress(const KeypressMessage &msg) override;

	/**
	 * Turns a key into the character the original would get: letters in
	 * upper case, and codes for RETURN, the cursor keys and so on.
	 * @returns 0 for a key that means nothing
	 */
	static uint16 keyToAscii(const KeypressMessage &msg);
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Town
} // End of namespace Wizardry

#endif
