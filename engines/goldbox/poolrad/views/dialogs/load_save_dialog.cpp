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

#include "common/file.h"
#include "common/fs.h"
#include "common/path.h"
#include "goldbox/events.h"
#include "goldbox/poolrad/poolrad.h"
#include "goldbox/poolrad/views/dialogs/load_save_dialog.h"
#include "goldbox/poolrad/data/legacy_save_utils.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Poolrad {
namespace Views {
namespace Dialogs {

namespace {

static Common::Path getSavePath() {
	if (Poolrad::g_engine)
		return Poolrad::g_engine->resolveSavePath();

	warning("Poolrad engine unavailable while resolving legacy save path");
	return Common::Path();
}

static int keyToSlotIndex(const KeypressMessage &msg) {
	const Common::KeyCode key = msg.keycode;
	if (key >= Common::KEYCODE_a && key <= Common::KEYCODE_j)
		return (int)(key - Common::KEYCODE_a);

	char ascii = msg.ascii;
	if (ascii >= 'a' && ascii <= 'z')
		ascii = static_cast<char>(ascii - ('a' - 'A'));
	if (ascii >= 'A' && ascii <= 'J')
		return (int)(ascii - 'A');

	return -1;
}

// PC-98: the slot of the last game saved or loaded, marked with a star
static int g_pc98LastSlot = 0;

// The file with the ECL block each slot was saved on (B:\eclList.txt).
static const char *const kPc98EclList = "ECLLIST.TXT";

/**
 * The place of a saved game from the ECL block it was saved on
 * an index into loadsave.pc98.places, -1 when the block has no name.
 */
static int pc98PlaceIndex(uint8 eclId) {
	switch (eclId) {
	case 0x12: return 0;            // Podol Plaza
	case 0x18: return 1;            // Temple of Bane
	case 0x09: return 2;            // Stojanow Gate
	case 0x0F: return 3;            // Mendor's Library
	case 0x14: return 4;            // Slums
	case 0x00: case 0x08: case 0x0B:
		return 5;                   // Phlan
	case 0x0E: return 6;            // Kovel Mansion
	case 0x02: return 7;            // Kadorna Textile House
	case 0x0A: return 8;            // Valhingen Graveyard
	case 0x15: return 9;            // Sokal Keep
	case 0x03: case 0x04: case 0x05: case 0x06: case 0x07:
		return 10;                  // Valjevo Castle
	case 0x01: return 11;           // Pirate base
	case 0x13: return 12;           // Silver dragon's cave
	case 0x19: case 0x1A: case 0x1B:
		return 13;                  // Wilderness
	case 0x1C: return 14;           // Zhentil Keep
	case 0x11: return 15;           // Nomad camp
	case 0x16: case 0x17:
		return 16;                  // Pyramid
	case 0x0D: return 17;           // Kobold caves
	case 0x10: return 18;           // Lizardman keep
	case 0x1D: return 19;           // Kuto's Well
	default:
		return -1;
	}
}

static Common::String pc98String(const char *key) {
	return VmInterface::getString(Common::String("loadsave.pc98.") + key);
}

/** " 1" .. "10": the slot numbers as shown. */
static Common::String pc98Number(int slotIndex) {
	return pc98String(Common::String::format("numbers.%d", slotIndex + 1).c_str());
}

/**
 * Draw text at a PC-98 text position (80 columns, 25 rows): Japanese full
 * width from the kanji font, other text with the game font.
 */
static int pc98DrawText(Surface &s, int col, int row, int color, const Common::String &str) {
	Gfx::GfxBackend &gfx = g_engine->getGfx();
	if (gfx.halfWidthText())
		return col + s.writeHalfString(col, row, color, str);
	if (!Surface::isSjisText(str)) {
		s.writeStringC(col / 2, row, color, str);
		return col + (int)str.size() * 2;
	}
	const Common::String wide = gfx.toFullWidth(str);
	int px = col * FONT_W / 2;
	for (uint i = 0; i + 1 < wide.size(); i += 2) {
		gfx.drawSjisChar(s, (uint16)(((uint8)wide[i] << 8) | (uint8)wide[i + 1]),
			px, row * FONT_H, color);
		px += FONT_W;
	}
	return px * 2 / FONT_W;
}

/** Half-width text from the kanji font's ANK characters (the "F1" labels). */
static int pc98DrawHalf(Surface &s, int px, int row, int color, const char *str) {
	Gfx::GfxBackend &gfx = g_engine->getGfx();
	for (const char *c = str; *c; ++c) {
		const int w = gfx.drawSjisChar(s, (uint8)*c, px, row * FONT_H, color);
		px += w > 0 ? w : FONT_W / 2;
	}
	return px;
}

} // namespace

char LoadSaveDialog::toUpperAscii(char c) {
	if (c >= 'a' && c <= 'z')
		return static_cast<char>(c - ('a' - 'A'));
	return c;
}

Common::String LoadSaveDialog::slotName(char slotLetter) {
	return Data::legacyGameFileName(slotLetter);
}

LoadSaveDialog::LoadSaveDialog(const Common::String &name)
	: Dialog(name), _mode(kModeLoad), _statusText(), _titleText(VmInterface::getString("loadsave.loadtitle")),
	  _slotMenu(nullptr) {
	_pc98 = Poolrad::g_engine && Poolrad::g_engine->getPlatform() == Common::kPlatformPC98
		&& Poolrad::g_engine->getGfx().hasSjisText();
	setBounds(_pc98 ? Window(0, 0, 39, 24) : Window(0, 24, 39, 24));
	setStatusText(VmInterface::getString("loadsave.loadwhich"));
	rebuildSlotMenu();
}

LoadSaveDialog::~LoadSaveDialog() {
	if (_slotMenu) {
		_slotMenu->setParent(nullptr);
		delete _slotMenu;
		_slotMenu = nullptr;
	}
}

void LoadSaveDialog::setMode(Mode mode) {
	_mode = mode;
	_titleText = VmInterface::getString((_mode == kModeSave) ? "loadsave.savetitle" : "loadsave.loadtitle");
	setStatusText(VmInterface::getString((_mode == kModeSave) ? "loadsave.savewhich" : "loadsave.loadwhich"));
	rebuildSlotMenu();
}

void LoadSaveDialog::setStatusText(const Common::String &text) {
	_statusText = text;
	redraw();
}

void LoadSaveDialog::rebuildSlotMenu() {
	// The PC-98 screen draws its own slots and key line: no DOS slot menu.
	if (_pc98) {
		if (_slotMenu) {
			_slotMenu->setParent(nullptr);
			delete _slotMenu;
			_slotMenu = nullptr;
		}
		return;
	}
	_slotItems.items.clear();
	_slotItems.currentSelection = 0;
	_slotSelectionToIndex.clear();
	Common::String foundLoadSlots;

	for (int i = 0; i < 10; ++i) {
		const char slotLetter = static_cast<char>('A' + i);
		const bool used = slotExists(slotLetter);
		if (_mode == kModeLoad && used) {
			if (!foundLoadSlots.empty())
				foundLoadSlots += ",";
			foundLoadSlots += slotLetter;
		}
		if (_mode == kModeLoad && !used)
			continue;

		MenuItem item;
		item.shortcut = slotLetter;
		item.text = Common::String();
		item.active = true;
		item.shortcutFirst = true;
		_slotItems.items.push_back(item);
		_slotSelectionToIndex.push_back(static_cast<uint8>(i));
	}

	if (_mode == kModeLoad) {
		debug(6, "LoadSaveDialog: loadable legacy slots [%s]",
			foundLoadSlots.empty() ? "none" : foundLoadSlots.c_str());
	}

	if (_slotMenu) {
		_slotMenu->setParent(nullptr);
		delete _slotMenu;
		_slotMenu = nullptr;
	}

	if (_slotItems.items.empty()) {
		if (_mode == kModeLoad)
			setStatusText(VmInterface::getString("loadsave.loadnone"));
		return;
	}

	HorizontalMenuConfig cfg;
	cfg.promptTxt = _statusText + " ";
	cfg.menuItemList = &_slotItems;
	cfg.textColor = 10;
	cfg.selectColor = 15;
	cfg.promptColor = 13;
	cfg.allowNumPad = false;
	cfg.suppressUnhandledKeys = true;
	cfg.backgroundColor = 0;
	cfg.singleItemMode = false;

	_slotMenu = new HorizontalMenu(getName() + "_Slots", cfg);
	subView(_slotMenu);

	if (isActive())
		_slotMenu->activate();
}

bool LoadSaveDialog::msgKeypress(const KeypressMessage &msg) {
	if (!_isActive)
		return false;
	if (_pc98)
		return pc98Keypress(msg);

	debug(6, "LoadSaveDialog::msgKeypress key=%d ascii=%d active=%d slotMenuActive=%d",
		(int)msg.keycode, (int)msg.ascii, _isActive ? 1 : 0,
		(_slotMenu && _slotMenu->isActive()) ? 1 : 0);

	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		deactivate();
		const Common::String targetViewName = _parent ? _parent->getName() : Common::String();
		g_events->postMenuResult(targetViewName, false,
			msg.keycode, 0, Common::String(), true, false);
		return true;
	}

	// Handle direct slot hotkeys here (A..J) to avoid backend-specific
	// ascii/keycode translation issues in submenus.
	const int slotIndex = keyToSlotIndex(msg);
	if (slotIndex >= 0) {
		int selectionIndex = -1;
		for (int i = 0; i < (int)_slotSelectionToIndex.size(); ++i) {
			if (_slotSelectionToIndex[i] == slotIndex) {
				selectionIndex = i;
				break;
			}
		}

		debug(6, "LoadSaveDialog::msgKeypress slot hotkey %c -> slotIndex=%d selectionIndex=%d",
			(char)('A' + slotIndex), slotIndex, selectionIndex);

		if (selectionIndex >= 0) {
			// Reuse the same path as submenu selection events: selection index in
			// dialog-space is remapped to slot index in handleMenuResult().
			handleMenuResult(MenuResultMessage(getName(), true,
				msg.keycode, selectionIndex));
		}
		return true;
	}

	if (!_slotMenu || !_slotMenu->isActive())
		return true;

	return _slotMenu->msgKeypress(msg);
}

bool LoadSaveDialog::slotExists(char slotLetter) const {
	return Data::isLegacySlotUsed(getSavePath(), slotLetter);
}

void LoadSaveDialog::activate() {
	Dialog::activate();
	if (_pc98) {
		pc98ReadSlots();
		_pc98State = kPc98Choose;
		_pc98Slot = -1;
		redraw();
		return;
	}
	if (_slotMenu)
		_slotMenu->activate();
	redraw();
}

void LoadSaveDialog::deactivate() {
	if (_slotMenu && _slotMenu->isActive())
		_slotMenu->deactivate();
	Dialog::deactivate();
}

void LoadSaveDialog::draw() {
	if (!isVisible())
		return;
	if (_pc98) {
		drawPc98();
		return;
	}

	if (_slotMenu && _slotMenu->isActive()) {
		_slotMenu->draw();
		return;
	}

	Surface s = getSurface();
	s.clearBox(0, 0, 39, 0, 0);
	s.writeStringC(0, 0, 13, _statusText);
}

void LoadSaveDialog::handleMenuResult(const MenuResultMessage &result) {
	const Common::String targetViewName = _parent ? _parent->getName() : Common::String();

	debug(6, "LoadSaveDialog::handleMenuResult success=%d key=%d hasInt=%d int=%d",
		result._success ? 1 : 0, (int)result._keyCode,
		result._hasIntValue ? 1 : 0, result._hasIntValue ? result._intValue : -1);

	if (!result._success) {
		g_events->postMenuResult(targetViewName, false,
			result._keyCode, 0, Common::String(), true, false);
		return;
	}

	const int selectionIndex = result._hasIntValue ? result._intValue : -1;
	if (selectionIndex < 0 || selectionIndex >= (int)_slotSelectionToIndex.size()) {
		g_events->postMenuResult(targetViewName, false,
			result._keyCode, 0, Common::String(), true, false);
		return;
	}

	const int slotIndex = _slotSelectionToIndex[selectionIndex];
	debug(6, "LoadSaveDialog::handleMenuResult selectionIndex=%d -> slotIndex=%d (%c)",
		selectionIndex, slotIndex, (char)('A' + slotIndex));
	runSlot(slotIndex, result._keyCode);
}

void LoadSaveDialog::runSlot(int slotIndex, Common::KeyCode keyCode) {
	const Common::String targetViewName = _parent ? _parent->getName() : Common::String();
	MenuResultMessage result(getName(), true, keyCode, slotIndex);

	Poolrad::PoolradEngine *engine = Poolrad::g_engine;
	if (!engine) {
		setStatusText(VmInterface::getString((_mode == kModeSave) ?
			"loadsave.savenoengine" : "loadsave.loadnoengine"));
		g_events->postMenuResult(targetViewName, false, result._keyCode,
			slotIndex, Common::String(), true, false);
		return;
	}

	if (Poolrad::g_engine)
		Poolrad::g_engine->setLegacyMenuStatus(static_cast<uint8>(slotIndex));

	const char slotLetter = static_cast<char>('A' + slotIndex);
	Common::String errorMessage;
	bool ok = false;

	if (_mode == kModeSave) {
		debug(6, "LoadSaveDialog::handleMenuResult calling saveGameSlotX86(%c)",
			slotLetter);
		ok = engine->saveGameSlotX86(slotLetter, errorMessage);
	} else {
		debug(6, "LoadSaveDialog::handleMenuResult calling loadGameSlotX86(%c)",
			slotLetter);
		ok = engine->loadGameSlotX86(slotLetter, errorMessage);
	}

	if (!ok) {
		warning("%s failed for slot %c: %s",
			(_mode == kModeSave) ? "Save" : "Load",
			slotLetter, errorMessage.c_str());
		if (_pc98) {
			_pc98State = kPc98Notice;
			_pc98Line1 = Common::String::format(VmInterface::getString(
				(_mode == kModeSave) ? "loadsave.savefailed" : "loadsave.loadfailed").c_str(),
				errorMessage.c_str());
			_pc98Line2 = pc98String("pressreturn");
			_pc98Line2Col = 21;
			redraw();
			return;
		}
		setStatusText(Common::String::format(VmInterface::getString(
			(_mode == kModeSave) ? "loadsave.savefailed" : "loadsave.loadfailed").c_str(),
			errorMessage.c_str()));
		if (_slotMenu && !_slotMenu->isActive())
			_slotMenu->activate();
		redraw();
		g_events->postMenuResult(targetViewName, false, result._keyCode,
			slotIndex, Common::String(), true, false);
		return;
	}

	if (_pc98) {
		g_pc98LastSlot = slotIndex + 1;
		pc98Close(true, result._keyCode, slotIndex);
		return;
	}

	if (_slotMenu && _slotMenu->isActive())
		_slotMenu->deactivate();
	deactivate();

	g_events->postMenuResult(targetViewName, true, result._keyCode,
		slotIndex, Common::String(), true, false);
}

// ---------------------------------------------------------------------------
// PC-98 slot screen
// ---------------------------------------------------------------------------

void LoadSaveDialog::pc98ReadSlots() {
	const Common::Path savePath = getSavePath();
	memset(_eclList, 0, sizeof(_eclList));
	Common::FSNode listNode(savePath / kPc98EclList);
	Common::SeekableReadStream *in = listNode.exists() ? listNode.createReadStream() : nullptr;
	if (in) {
		in->read(_eclList, sizeof(_eclList));
		delete in;
	}
	for (int i = 0; i < 10; ++i)
		_pc98Used[i] = slotExists(static_cast<char>('A' + i));
}

bool LoadSaveDialog::pc98WriteEclList() {
	// FILE_SaveGame: eclList[slot] := the current ECL block, then the file.
	Common::DumpFile out;
	if (!out.open(getSavePath() / kPc98EclList, true))
		return false;
	out.write(_eclList, sizeof(_eclList));
	out.close();
	return true;
}

void LoadSaveDialog::pc98Choose(int slotIndex) {
	// FUN_444b_1f97 (a used slot) and FUN_444b_2385 (an empty one).
	_pc98Slot = slotIndex;
	const Common::String number = pc98Number(slotIndex);
	if (_pc98Used[slotIndex]) {
		if (_mode == kModeLoad) {
			const int place = pc98PlaceIndex(_eclList[slotIndex]);
			const Common::String placeName = place < 0 ? Common::String()
				: pc98String(Common::String::format("places.%d", place).c_str());
			_pc98Line1 = Common::String::format(pc98String("partyat").c_str(),
				number.c_str(), placeName.c_str());
		} else {
			_pc98Line1 = Common::String::format(pc98String("used").c_str(), number.c_str());
		}
		_pc98Line2 = pc98String("sure");
		_pc98Line2Col = 23;
		_pc98State = kPc98Confirm;
	} else if (_mode == kModeSave) {
		_pc98Line1 = Common::String::format(pc98String("saveto").c_str(), number.c_str());
		_pc98Line2 = pc98String("sure");
		_pc98Line2Col = 23;
		_pc98State = kPc98Confirm;
	} else {
		_pc98Line1 = Common::String::format(pc98String("empty").c_str(), number.c_str());
		_pc98Line2 = pc98String("pressreturn");
		_pc98Line2Col = 21;
		_pc98State = kPc98Notice;
	}
	redraw();
}

bool LoadSaveDialog::pc98Keypress(const KeypressMessage &msg) {
	const Common::KeyCode key = msg.keycode;
	switch (_pc98State) {
	case kPc98Choose: {
		if (key == Common::KEYCODE_ESCAPE) {
			pc98Close(false, key, 0);
			return true;
		}
		int slot = -1;
		if (key >= Common::KEYCODE_F1 && key <= Common::KEYCODE_F10)
			slot = key - Common::KEYCODE_F1;
		else if (key >= Common::KEYCODE_1 && key <= Common::KEYCODE_9)
			slot = key - Common::KEYCODE_1;
		else if (key == Common::KEYCODE_0)
			slot = 9;
		else
			slot = keyToSlotIndex(msg);
		if (slot >= 0)
			pc98Choose(slot);
		return true;
	}
	case kPc98Confirm:
		// FUN_444b_2187: A>yes (f.1), J>no (f.10).
		if (key == Common::KEYCODE_F1 || key == Common::KEYCODE_y) {
			if (_mode == kModeSave) {
				_eclList[_pc98Slot] = Poolrad::g_engine ? Poolrad::g_engine->currentEclId() : 0;
				if (!pc98WriteEclList())
					warning("Failed to write %s", kPc98EclList);
			}
			runSlot(_pc98Slot, key);
		} else if (key == Common::KEYCODE_F10 || key == Common::KEYCODE_n
				|| key == Common::KEYCODE_ESCAPE) {
			_pc98State = kPc98Choose;
			redraw();
		}
		return true;
	case kPc98Notice:
		if (key == Common::KEYCODE_RETURN || key == Common::KEYCODE_KP_ENTER
				|| key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_SPACE) {
			_pc98State = kPc98Choose;
			redraw();
		}
		return true;
	}
	return true;
}

void LoadSaveDialog::pc98Close(bool success, Common::KeyCode key, int slotIndex) {
	const Common::String targetViewName = _parent ? _parent->getName() : Common::String();
	deactivate();
	// The screen covered the whole view: have everything drawn again.
	g_events->redrawViews();
	g_events->postMenuResult(targetViewName, success, key, slotIndex,
		Common::String(), true, false);
}

void LoadSaveDialog::drawPc98() {
	Surface s = getSurface();
	s.clear(0);
	drawWindow(1, 1, 38, 15);
	drawWindow(1, 17, 38, 22);

	// DIALOG_SaveLoad: the title.
	pc98DrawText(s, 5, 3, 14, pc98String(_mode == kModeSave ? "save" : "load"));

	// DIALOG_SaveSlotList and FUN_444b_1dcd: number, colon and place.
	for (int i = 0; i < 10; ++i) {
		const int col = (i / 5) * 38;
		const int row = (i % 5) * 2 + 5;
		if (g_pc98LastSlot == i + 1)
			pc98DrawText(s, col + 3, row, 15, pc98String("star"));
		pc98DrawText(s, col + 5, row, 11, pc98Number(i));
		pc98DrawText(s, col + 9, row, 11, pc98String("colon"));
		if (_pc98Used[i]) {
			const int place = pc98PlaceIndex(_eclList[i]);
			if (place >= 0)
				pc98DrawText(s, col + 11, row, 15,
					pc98String(Common::String::format("places.%d", place).c_str()));
		}
	}

	if (_pc98State == kPc98Choose) {
		// DIALOG_SaveSlotSelector.
		pc98DrawText(s, 41, 15, 12, pc98String("esc"));
		pc98DrawText(s, 9, 19, 13, pc98String(_mode == kModeSave ? "savewhich" : "loadwhich"));
	} else {
		pc98DrawText(s, 9, 19, 15, _pc98Line1);
		pc98DrawText(s, _pc98Line2Col, 21, 15, _pc98Line2);
	}

	// The key line: f.1-f.10 with the slot numbers, or yes and no.
	int px = 0;
	auto keyItem = [&](int fkey, const Common::String &label) {
		px = pc98DrawHalf(s, px, 24, 15, Common::String::format("F%d", fkey).c_str());
		const int col = pc98DrawText(s, px * 2 / FONT_W, 24, 10, label);
		px = col * FONT_W / 2 + FONT_W / 2;
	};
	if (_pc98State == kPc98Choose) {
		for (int i = 0; i < 10; ++i)
			keyItem(i + 1, pc98String(Common::String::format("keys.%d", i + 1).c_str()));
	} else if (_pc98State == kPc98Confirm) {
		keyItem(1, pc98String("yes"));
		keyItem(10, pc98String("no"));
	}
	s.addDirtyRect(Common::Rect(0, 0, s.w, s.h));
}

} // namespace Dialogs
} // namespace Views
} // namespace Poolrad
} // namespace Goldbox
