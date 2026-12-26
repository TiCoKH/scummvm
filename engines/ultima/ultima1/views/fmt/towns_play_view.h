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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_PLAY_VIEW_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_PLAY_VIEW_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_roster.h"
#include "ultima/shared/fmt/towns_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Base class for the views where the player gives commands, with the box for
 * the messages and the inventory
 */
class TownsPlayView : public Shared::TownsView {
protected:
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_noticeBox = nullptr;

	/** Line of the inventory */
	struct InventoryLine {
		Common::String _nameKey;
		int _value;
		bool _ready;
	};
	Common::Array<InventoryLine> _inventory;	// Still to be shown

	/** One kind of the things that the player can ready or drop */
	struct ReadyList {
		const char *_titleKey;
		const char *_nameKey;	// Format with the number of the item
		int *_amounts;
		int _count;
		int *_ready;
		int _first;				// Item
	};

	ReadyList _readyList = {};
	Common::String _word;		// To yell

	static Data::TownsCharacter &player();
	/** Number that the player owns, with the one in use */
	virtual int countVehicles(int vehicle) const = 0;

	void message(const char *key, uint16 color = 15);
	/** Show a message that only one of the languages has */
	void optionalMessage(const char *key);
	/** Leave an empty line in the messages, without the cursor */
	void skipMessageLine();

	void collectInventory();
	/** Print the name, level and so on from this row of the notice box */
	void printCharacter(int row);
	/** Print as much of the inventory as there is room for */
	void printInventory(int row, int lastRow);
	/** Print the hits, food, experience and coins next to their labels */
	void printResources(Shared::TextBox &box);

	/** Returns false if the key isn't for one of the kinds */
	bool chooseReadyKind(const Graphics::Views::KeypressMessage &msg);
	/** Show the items of the kind in the notice box */
	void listReadyItems(int y = 81, int height = 284);
	void readyItem(const Graphics::Views::KeypressMessage &msg);

	/** Erase the last character that the player typed from the messages */
	void eraseTypedCharacter();
	void askWord();
	/** Returns true when the word is finished. It's empty if there is none. */
	bool typeWord(const Graphics::Views::KeypressMessage &msg);
	/** Returns false if the word needs another reply */
	bool replyToWord(const Common::String &word);
	/** Turn the music and the sound effects on or off */
	void cycleSoundMode();

	void freeResources() override;

public:
	TownsPlayView(const Common::String &name);
	~TownsPlayView() override;

private:
	void addInventoryLine(const Common::String &nameKey, int value, bool isReady = false);
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
