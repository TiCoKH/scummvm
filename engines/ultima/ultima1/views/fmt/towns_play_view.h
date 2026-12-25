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
#include "ultima/ultima1/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Base class for the views where the player gives commands, with the box for
 * the messages and the inventory
 */
class TownsPlayView : public TownsGameView {
protected:
	Gfx::TextBox *_messageBox = nullptr;
	Gfx::TextBox *_noticeBox = nullptr;

	/** Line of the inventory */
	struct InventoryLine {
		Common::String _nameKey;
		int _value;
		bool _ready;
	};
	Common::Array<InventoryLine> _inventory;	// Still to be shown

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
