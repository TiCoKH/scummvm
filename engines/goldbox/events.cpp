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

#include "common/config-manager.h"
#include "common/debug.h"
#include "graphics/cursorman.h"
#include "graphics/screen.h"
#include "goldbox/events.h"
#include "goldbox/detection.h"
#include "goldbox/gfx/mouse_pointer.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/engine.h"

namespace Goldbox {

Events *g_events;

Events::Events() : UIElement("Root", nullptr) {
	g_events = this;
}

Events::~Events() {
	g_events = nullptr;
}

void Events::runGame() {
	uint currTime, nextFrameTime = 0;
	_screen = new Graphics::Screen();

	// Performs game specific setup, including the view list
	setup();

	// Run the game
	// A save picked in the launcher.
	if (ConfMan.hasKey("save_slot")) {
		const int saveSlot = ConfMan.getInt("save_slot");
		if (saveSlot >= 0)
			g_engine->loadGameState(saveSlot);
	}

	Common::Event e;
	while (!_views.empty() && !shouldQuit()) {
		while (g_system->getEventManager()->pollEvent(e)) {
			if (e.type == Common::EVENT_QUIT ||
					e.type == Common::EVENT_RETURN_TO_LAUNCHER) {
				_views.clear();
				break;
			} else {
				processEvent(e);
			}
		}

		dispatchPendingMenuResults();
		dispatchPendingEclVmMessages();
		refreshPointer();

		if (_views.empty())
			break;

		g_system->delayMillis(10);
		if ((currTime = g_system->getMillis()) >= nextFrameTime) {
			nextFrameTime = currTime + FRAME_DELAY;
			tick();
			drawElements();
			_screen->update();
		}
	}

	delete _screen;
}

void Events::dispatchPendingMenuResults() {
	if (_pendingMenuResults.empty())
		return;

	Common::Array<MenuResultMessage> pending = _pendingMenuResults;
	_pendingMenuResults.clear();

	for (uint i = 0; i < pending.size(); ++i) {
		const MenuResultMessage &msg = pending[i];
		UIElement *target = nullptr;

		if (!msg._targetViewName.empty()) {
			target = findView(msg._targetViewName);
		} else {
			target = focusedView();
		}

		if (target) {
			target->handleMenuResult(msg);
		}
	}
}

void Events::dispatchPendingEclVmMessages() {
	if (_pendingEclVmMessages.empty())
		return;

	Common::Array<EclVmMessage> pending = _pendingEclVmMessages;
	_pendingEclVmMessages.clear();

	UIElement *target = focusedView();
	if (!target)
		return;

	for (uint i = 0; i < pending.size(); ++i) {
		target->handleEclVmMessage(pending[i]);
	}
}

void Events::postEclVmMessage(uint16 address, uint8 value) {
	postEclVmMessage(EclVmMessage(address, value));
}

void Events::postEclVmMessage(uint16 address, int8 value) {
	postEclVmMessage(EclVmMessage(address, value));
}

void Events::postEclVmMessage(uint16 address, uint16 value) {
	postEclVmMessage(EclVmMessage(address, value));
}

void Events::postEclVmMessage(uint16 address, int16 value) {
	postEclVmMessage(EclVmMessage(address, value));
}

void Events::postEclOpcodeMessage(uint16 pc, uint8 opcode,
		EclVmMessage::OpcodePhase phase, int16 result) {
	postEclVmMessage(EclVmMessage::makeOpcode(pc, opcode, phase, result));
}

void Events::postEclSyscallMessage(uint16 pc, uint8 opcode,
		uint16 syscallTag, int16 result) {
	postEclVmMessage(EclVmMessage::makeSyscall(pc, opcode,
		syscallTag, result));
}

void Events::postEclSyscallMessage(uint16 pc, uint8 opcode,
		EclVmMessage::SyscallTag syscallTag, int16 result) {
	postEclVmMessage(EclVmMessage::makeSyscall(pc, opcode,
		syscallTag, result));
}

void Events::postEclStateMessage(uint16 stateTag, uint16 rawValue,
		EclVmMessage::ValueType valueType) {
	postEclVmMessage(EclVmMessage::makeState(stateTag, rawValue, valueType));
}

void Events::postEclStateMessage(EclVmMessage::StateTag stateTag,
		uint16 rawValue, EclVmMessage::ValueType valueType) {
	postEclVmMessage(EclVmMessage::makeState(stateTag, rawValue,
		valueType));
}

#define SHOW_CURSOR           \
	if (!_cursorVisible) {    \
		CursorMan.showMouse(true); \
		_cursorVisible = true; \
	}

void Events::processEvent(Common::Event &ev) {
	switch (ev.type) {
	case Common::EVENT_KEYDOWN:
		// A key queued for a click keeps the pointer shown.
		if (_queuedKeys > 0) {
			--_queuedKeys;
		} else if (_cursorVisible) {
			CursorMan.showMouse(false);
			_cursorVisible = false;
		}

		// Ctrl-S toggles sound from anywhere, like the original ReadGameKey
		if (ev.kbd.keycode == Common::KEYCODE_s &&
				(ev.kbd.flags & Common::KBD_CTRL) && g_engine) {
			g_engine->toggleSound();
			break;
		}

		if (ev.kbd.keycode < Common::KEYCODE_NUMLOCK)
			msgKeypress(KeypressMessage(ev.kbd));
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		msgAction(ActionMessage(ev.customType));
		break;
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
		if (!_mouseEnabled)
			break;
		SHOW_CURSOR
		routeMouse(MouseDownMessage(ev.type, ev.mouse), "down");
		break;
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONUP:
		if (!_mouseEnabled)
			break;
		SHOW_CURSOR
		routeMouse(MouseUpMessage(ev.type, ev.mouse), "up");
		break;
	case Common::EVENT_MOUSEMOVE:
		if (!_mouseEnabled)
			break;
		SHOW_CURSOR
		updatePointer(ev.mouse);
		break;
	default:
		break;
	}
}

void Events::replaceView(UIElement *ui, bool replaceAllViews) {
	assert(ui);
	UIElement *priorView = focusedView();

	if (replaceAllViews) {
		clearViews();

	} else if (!_views.empty()) {
		priorView->msgUnfocus(UnfocusMessage());
		_views.pop();
	}

	_views.push(ui);
	ui->redraw();
	ui->msgFocus(FocusMessage(priorView));
}

void Events::replaceView(const Common::String &name, bool replaceAllViews) {
	replaceView(findView(name), replaceAllViews);
}

void Events::addView(UIElement *ui) {
	assert(ui);
	UIElement *priorView = focusedView();

	if (!_views.empty())
		priorView->msgUnfocus(UnfocusMessage());

	_views.push(ui);
	ui->redraw();
	ui->msgFocus(FocusMessage(priorView));
}

void Events::addView(const Common::String &name) {
	addView(findView(name));
}

void Events::popView() {
	UIElement *priorView = focusedView();
	priorView->msgUnfocus(UnfocusMessage());
	_views.pop();

	for (int i = 0; i < (int)_views.size() - 1; ++i) {
		_views[i]->redraw();
		_views[i]->draw();
	}

	if (!_views.empty()) {
		UIElement *view = focusedView();
		view->msgFocus(FocusMessage(priorView));
		view->redraw();
		view->draw();
	}
}

void Events::redrawViews() {
	for (uint i = 0; i < _views.size(); ++i) {
		_views[i]->redraw();
		_views[i]->draw();
	}
}

bool Events::isPresent(const Common::String &name) const {
	for (uint i = 0; i < _views.size(); ++i) {
		if (_views[i]->_name == name)
			return true;
	}

	return false;
}

void Events::clearViews() {
	if (!_views.empty())
		focusedView()->msgUnfocus(UnfocusMessage());

	_views.clear();
}

void Events::addKeypress(const Common::KeyCode kc) {
	Common::KeyState ks;
	ks.keycode = kc;
	if (kc >= Common::KEYCODE_SPACE && kc <= Common::KEYCODE_TILDE)
		ks.ascii = kc;

	focusedView()->msgKeypress(KeypressMessage(ks));
}

void Events::postMenuResult(const Common::String &targetViewName,
		bool success,
		Common::KeyCode keyCode,
		int intValue,
		const Common::String &stringValue,
		bool hasIntValue,
		bool hasStringValue) {
	MenuResultMessage msg;
	msg._targetViewName = targetViewName;
	msg._success = success;
	msg._keyCode = keyCode;
	msg._intValue = intValue;
	msg._stringValue = stringValue;
	msg._hasIntValue = hasIntValue;
	msg._hasStringValue = hasStringValue;
	postMenuResult(msg);
}

bool Events::pumpModalInputFrame() {
	Common::Event e;
	while (g_system->getEventManager()->pollEvent(e)) {
		if (e.type == Common::EVENT_QUIT ||
				e.type == Common::EVENT_RETURN_TO_LAUNCHER) {
			_views.clear();
			return false;
		}

		processEvent(e);
	}

	dispatchPendingMenuResults();
	dispatchPendingEclVmMessages();
	refreshPointer();

	if (_views.empty() || shouldQuit())
		return false;

	drawElements();
	if (_screen)
		_screen->update();

	g_system->delayMillis(10);
	return true;
}

void Events::addMouseOwner(UIElement *owner) {
	debugC(2, kDebugInput, "Mouse owner added: %s", owner->getName().c_str());
	removeMouseOwner(owner);
	_pointerDirty = true;
	MouseOwner entry;
	entry._owner = owner;
	entry._view = focusedView();
	_mouseOwners.push_back(entry);
}

void Events::removeMouseOwner(UIElement *owner) {
	for (uint i = 0; i < _mouseOwners.size(); ++i) {
		if (_mouseOwners[i]._owner == owner) {
			debugC(2, kDebugInput, "Mouse owner removed: %s", owner->getName().c_str());
			_mouseOwners.remove_at(i);
			_pointerDirty = true;
			return;
		}
	}
}

void Events::queueKey(const Common::KeyState &key) {
	Common::Event ev;
	ev.type = Common::EVENT_KEYDOWN;
	ev.kbd = key;
	g_system->getEventManager()->pushEvent(ev);
	ev.type = Common::EVENT_KEYUP;
	g_system->getEventManager()->pushEvent(ev);
	++_queuedKeys;
	debugC(1, kDebugInput, "Mouse queued key %d '%c'", (int)key.keycode,
		key.ascii >= 32 && key.ascii < 127 ? (char)key.ascii : '?');
}

UIElement *Events::mouseTarget() const {
	const int index = ownerIndexBelow((int)_mouseOwners.size(), focusedView());
	return index >= 0 ? _mouseOwners[index]._owner : focusedView();
}

int Events::ownerIndexBelow(int end, const UIElement *view) const {
	for (int i = end - 1; i >= 0; --i) {
		if (_mouseOwners[i]._view == view)
			return i;
		for (const UIElement *e = _mouseOwners[i]._owner; e; e = e->getParent()) {
			if (e == view)
				return i;
		}
	}
	return -1;
}

template<class T>
bool Events::routeMouse(const T &msg, const char *kind) {
	UIElement *view = focusedView();
	if (!view)
		return false;

	// The newest owner, up its parents. A chain that ends before the view
	// (a menu its dialog drives unparented) goes on with the next older
	// owner, normally that dialog; at last the view.
	Common::Array<UIElement *> tried;
	int index = ownerIndexBelow((int)_mouseOwners.size(), view);
	UIElement *e = index >= 0 ? _mouseOwners[index]._owner : view;
	while (e) {
		bool seen = false;
		for (uint i = 0; i < tried.size(); ++i)
			seen = seen || tried[i] == e;
		if (!seen) {
			tried.push_back(e);
			const bool handled = e->send(msg);
			if (kind)
				debugC(1, kDebugInput, "Mouse %s (%d,%d): %s by %s", kind,
					msg._pos.x, msg._pos.y, handled ? "handled" : "not handled",
					e->getName().c_str());
			if (handled)
				return true;
		}
		if (e == view)
			return false;

		e = e->getParent();
		if (!e || e == this) {
			index = index >= 0 ? ownerIndexBelow(index, view) : -1;
			e = index >= 0 ? _mouseOwners[index]._owner : view;
		}
	}
	return false;
}

void Events::updatePointer(const Common::Point &pos) {
	_pointerDirty = false;
	_pointerView = focusedView();
	if (!routeMouse(MouseMoveMessage(Common::EVENT_MOUSEMOVE, pos), nullptr))
		setCursor(Gfx::kPointerDefault);
}

void Events::refreshPointer() {
	if (_mouseEnabled && (_pointerDirty || _pointerView != focusedView()))
		updatePointer(g_system->getEventManager()->getMousePos());
}

void Events::setCursor(int cursorNum) {
	if (cursorNum < 0 || cursorNum >= (int)_cursors.size() || cursorNum == _cursorNum)
		return;
	_cursorNum = cursorNum;
	const Cursor &curs = _cursors[cursorNum];

	const bool masked = curs._mask.w != 0;
	CursorMan.replaceCursor(curs._image.getPixels(),
		curs._image.w, curs._image.h, curs._hotspotX, curs._hotspotY,
		masked ? (uint32)-1 : curs._keyColor, nullptr,
		masked ? (const byte *)curs._mask.getPixels() : nullptr
	);
}

/*------------------------------------------------------------------------*/

Bounds::Bounds(Common::Rect &innerBounds) :
		_bounds(0, 0, TEXT_W * FONT_W, TEXT_H * FONT_H),
		_innerBounds(innerBounds),
		left(_bounds.left), top(_bounds.top),
		right(_bounds.right), bottom(_bounds.bottom) {
}

Bounds &Bounds::operator=(const Common::Rect &r) {
	_bounds = r;
	_innerBounds = r;
	_innerBounds.grow(-_borderSize);
	return *this;
}

void Bounds::setBorderSize(size_t borderSize) {
	_borderSize = borderSize;
	_innerBounds = *this;
	_innerBounds.grow(-_borderSize);
}

void Bounds::setBorderSize(int leftPad, int topPad, int rightPad, int bottomPad) {
	_borderSize = 0;	// No standard border size
	_innerBounds = Common::Rect(left + leftPad, top + topPad, right - rightPad, bottom - bottomPad);
}

/*------------------------------------------------------------------------*/

UIElement::UIElement(const Common::String &name) :
		_name(name), _parent(g_engine), _bounds(_innerBounds) {
	g_engine->_children.push_back(this);
}

UIElement::UIElement(const Common::String &name, UIElement *uiParent) :
		_name(name), _parent(uiParent),
		_bounds(_innerBounds) {
	if (_parent)
		_parent->_children.push_back(this);
}

UIElement::~UIElement() {
	// Remove this element from parent's children list before destruction
	setParent(nullptr);

	// Clean up children (they will remove themselves via their destructors)
	while (!_children.empty()) {
		delete _children.back();
	}
}

void UIElement::setParent(UIElement *newParent) {
	if (_parent)
		_parent->_children.remove(this);
	_parent = newParent;
	if (_parent)
		_parent->_children.push_back(this);
}

void UIElement::redraw() {
	_needsRedraw = true;

	for (size_t i = 0; i < _children.size(); ++i)
		_children[i]->redraw();
}

void UIElement::drawElements() {
	if (_needsRedraw) {
		draw();
		_needsRedraw = false;
	}

	for (size_t i = 0; i < _children.size(); ++i)
		_children[i]->drawElements();
}

bool UIElement::childNeedsRedraw() const {
	for (size_t i = 0; i < _children.size(); ++i) {
		if (_children[i]->_needsRedraw || _children[i]->childNeedsRedraw())
			return true;
	}
	return false;
}

UIElement *UIElement::findViewGlobally(const Common::String &name) {
	return g_events->findView(name);
}

void UIElement::focus() {
	g_events->replaceView(this);
}

void UIElement::close() {
	assert(g_events->focusedView() == this);
	g_events->popView();
}

bool UIElement::isFocused() const {
	return g_events->focusedView() == this;
}

void UIElement::clearSurface() {
	Graphics::ManagedSurface s = getSurface();
	s.fillRect(Common::Rect(s.w, s.h), 0);
}

void UIElement::draw() {
		for (size_t i = 0; i < _children.size(); ++i) {
		_children[i]->draw();
	}
}

bool UIElement::tick() {
	if (_timeoutCtr && --_timeoutCtr == 0) {
		timeout();
	}

	for (size_t i = 0; i < _children.size(); ++i) {
		if (_children[i]->tick())
			return true;
	}

	return false;
}

UIElement *UIElement::findView(const Common::String &name) {
	if (_name.equalsIgnoreCase(name))
		return this;

	UIElement *result;
	for (size_t i = 0; i < _children.size(); ++i) {
		if ((result = _children[i]->findView(name)) != nullptr)
			return result;
	}

	return nullptr;
}

void UIElement::replaceView(UIElement *ui, bool replaceAllViews) {
	g_events->replaceView(ui, replaceAllViews);
}

void UIElement::replaceView(const Common::String &name, bool replaceAllViews) {
	g_events->replaceView(name, replaceAllViews);
}

void UIElement::addView(UIElement *ui) {
	g_events->addView(ui);
}

void UIElement::addView(const Common::String &name) {
	g_events->addView(name);
}

void UIElement::addView() {
	g_events->addView(this);
}

void UIElement::subView(UIElement *child) {
	if (!child) {
		debug(7, "subView: Attempted to add a null subview!");
		return;
	}

	// Use setParent to properly manage the parent-child relationship
	// This will remove child from old parent's list and add to this parent's list
	child->setParent(this);

	// Debug log to confirm the operation
	debug(7, "subView: Added child '%s' to parent '%s'",
		  child->getName().c_str(), this->getName().c_str());
}

void UIElement::setBounds(const Window &win) {
	Common::Rect r(win.left * FONT_W, win.top * FONT_H, (win.right + 1) * FONT_W, (win.bottom + 1) * FONT_H);
	r.translate(win._xOffset * Shared::Gfx::cellScale(), win._yOffset * Shared::Gfx::cellScale());
	setBounds(r);
}

Surface UIElement::getSurface() const {
	return Surface(*g_events->getScreen(), _bounds);
}

Surface UIElement::getSurface(const Common::Rect &r) const {
	return Surface(*g_events->getScreen(), r);
}

Surface UIElement::getSurface(const Window &win) const {
	Common::Rect r(_innerBounds.left + win.left * FONT_W, _innerBounds.top + win.top * FONT_H,
					_innerBounds.left + (win.right + 1) * FONT_W, _innerBounds.top + (win.bottom + 1) * FONT_H);
	r.translate(win._xOffset * Shared::Gfx::cellScale(), win._yOffset * Shared::Gfx::cellScale());
	r.clip(_innerBounds);

	return Surface(*g_events->getScreen(), r);
}

Surface UIElement::getSurface(uint8 bottom, uint8 right, uint8 top, uint8 left) const {
	Common::Rect r(_innerBounds.left + left * FONT_W, _innerBounds.top + top * FONT_H,
					_innerBounds.left + (right + 1) * FONT_W, _innerBounds.top + (bottom + 1) * FONT_H);
	r.translate(0, 0);
	r.clip(_innerBounds);

	return Surface(*g_events->getScreen(), r);
}

int UIElement::getRandomNumber(int minNumber, int maxNumber) {
	return g_engine->getRandomNumber(maxNumber - minNumber + 1) + minNumber;
}

int UIElement::getRandomNumber(int maxNumber) {
	return g_engine->getRandomNumber(maxNumber);
}

void UIElement::delaySeconds(uint seconds) {
	_timeoutCtr = seconds * FRAME_RATE;
}

void UIElement::delayFrames(uint frames) {
	_timeoutCtr = frames;
}

void UIElement::timeout() {
	redraw();
}

} // namespace Goldbox
