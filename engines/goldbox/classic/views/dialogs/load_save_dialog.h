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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_LOAD_SAVE_DIALOG_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_LOAD_SAVE_DIALOG_H

#include "common/array.h"
#include "common/str.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

class LoadSaveDialog : public Dialog {
public:
	enum Mode {
		kModeLoad,
		kModeSave
	};

private:
	Mode _mode;
	Common::String _statusText;
	Common::String _titleText;
	Goldbox::MenuItemList _slotItems;
	Common::Array<uint8> _slotSelectionToIndex;
	HorizontalMenu *_slotMenu;

	// The PC-98 screen ten numbered slots in two columns with the place each game
	// was saved at, chosen with f.1-f.10 and confirmed.
	enum Pc98State {
		kPc98Choose,    ///< Which number?
		kPc98Confirm,   ///< Yes (f.1) or no (f.10)
		kPc98Notice     ///< A message; Return goes back
	};
	bool _pc98 = false;
	Pc98State _pc98State = kPc98Choose;
	int _pc98Slot = -1;
	bool _pc98Used[10] = {};
	uint8 _eclList[10] = {};
	Common::String _pc98Line1;
	Common::String _pc98Line2;
	int _pc98Line2Col = 0;

	void pc98ReadSlots();
	bool pc98WriteEclList();
	void pc98Choose(int slotIndex);
	bool pc98Keypress(const KeypressMessage &msg);
	void pc98Close(bool success, Common::KeyCode key, int slotIndex);
	void drawPc98();
	void runSlot(int slotIndex, Common::KeyCode key);

	void rebuildSlotMenu();
	bool slotExists(char slotLetter) const;
	static char toUpperAscii(char c);
	static Common::String slotName(char slotLetter);

public:
	LoadSaveDialog(const Common::String &name = "LoadSaveDialog");
	~LoadSaveDialog() override;

	void setMode(Mode mode);
	Mode getMode() const { return _mode; }
	void setStatusText(const Common::String &text);
	bool msgKeypress(const KeypressMessage &msg) override;

	void activate() override;
	void deactivate() override;
	void draw() override;
	void handleMenuResult(const MenuResultMessage &result) override;
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_LOAD_SAVE_DIALOG_H
