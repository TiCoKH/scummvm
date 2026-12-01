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

#ifndef GOLDBOX_EVENTS_H
#define GOLDBOX_EVENTS_H

#include "common/array.h"
#include "common/stack.h"
#include "graphics/screen.h"
#include "goldbox/core/array.h"
#include "goldbox/messages.h"
#include "goldbox/gfx/surface.h"

namespace Goldbox {

#define FRAME_RATE 20
#define FRAME_DELAY (1000 / FRAME_RATE)

class Events;
using Shared::Gfx::Surface;
using Shared::Gfx::Window;
using Shared::Gfx::Position;

/**
 * Implements a thunk layer around an element's bounds,
 * allowing access to it as if it were a simple Common::Rect,
 * but any changes to it will also be applied to a linked inner bounds
 */
struct Bounds {
private:
	Common::Rect _bounds;
	Common::Rect &_innerBounds;
	int _borderSize = 0;
public:
	const int16 &left;
	const int16 &top;
	const int16 &right;
	const int16 &bottom;
public:
	Bounds(Common::Rect &innerBounds);
	operator const Common::Rect &() const { return _bounds; }
	Bounds &operator=(const Common::Rect &r);
	void setBorderSize(size_t borderSize);
	void setBorderSize(int leftPad, int topPad, int rightPad, int bottomPad);
	size_t borderSize() const { return _borderSize; }
	int16 width() const { return _bounds.width(); }
	int16 height() const { return _bounds.height(); }
	bool contains(const Common::Point &pt) const { return _innerBounds.contains(pt); }
};

/**
 * User interface element
 */
class UIElement {
	friend class Events;
private:
	int _timeoutCtr = 0;
protected:
	UIElement *_parent;
	Array<UIElement *> _children;
	Common::Rect _innerBounds;
	Bounds _bounds;
	bool _needsRedraw = true;
	Common::String _name;
protected:
	/**
	 * Set a delay countdown in seconds, after which timeout() is called
	 */
	void delaySeconds(uint seconds);

	/**
	 * Set a delay countdown in frames, after which timeout() is called
	 */
	void delayFrames(uint frames);

	/**
	 * Returns true if a delay is active
	 */
	bool isDelayActive() const {
		return _timeoutCtr != 0;
	}

	/**
	 * Cancels any active delay
	 */
	void cancelDelay() {
		_timeoutCtr = 0;
	}

	/**
	 * Called when an active timeout countdown expired
	 */
	virtual void timeout();

private:
	/**
	 * Outer method for doing drawing
	 *
	 */
	void drawElements();

	/** Whether an element below this one asks for a redraw. */
	bool childNeedsRedraw() const;

	/**
	 * Finds a view globally
	 */
	static UIElement *findViewGlobally(const Common::String &name);
public:
	UIElement(const Common::String &name, UIElement *uiParent);
	UIElement(const Common::String &name);
	virtual ~UIElement();

	/**
	 * Changes the parent of an element
	 */
	void setParent(UIElement *newParent);

	/**
	 * Returns true if the elements needs to be redrawn
	 */
	bool needsRedraw() const { return _needsRedraw; }

	/**
	 * Sets that the element needs to be redrawn
	 */
	void redraw();

	/**
	 * Focuses the element as the current view
	 */
	void focus();

	/**
	 * Closes the current view. The view must have been added
	 * via addView, so there's a remaining view afterwards
	 */
	virtual void close();

	/*
	 * Returns true if the view is focused
	 */
	bool isFocused() const;

	/**
	 * Sets the focus to a new view
	 */
	void replaceView(UIElement *ui, bool replaceAllViews = false);
	void replaceView(const Common::String &name, bool replaceAllViews = false);

	/**
	 * Adds a focused view to the view stack without replacing current one
	 */
	void addView(UIElement *ui);
	void addView(const Common::String &name);
	void addView();
	void open() { addView(); }

	/**
    * Adds a subview to the current view
     */
    void subView(UIElement *child);

	/**
	 * Returns a random number
	 */
	int getRandomNumber(int minNumber, int maxNumber);
	int getRandomNumber(int maxNumber);

	/**
	 * Sets the element's bounds
	 */
	virtual void setBounds(const Common::Rect &r) {
		_bounds = r;
	}

	/**
	 * Sets the element's window (using text-based co-ordinates)
	 */
	void setBounds(const Window &win);

	/**
	 * Gets the element's bounds
	 */
	Common::Rect getBounds() const {
		return _bounds;
	}

	/**
	 * Return the view's name
	 */
	Common::String getName() const { return _name; }

	/**
	 * Return the parent element, if any
	 */
	UIElement *getParent() const { return _parent; }

	/**
	 * Return the child elements
	 */
	Array<UIElement *> getChildren() { return _children; }

	/**
	 * Returns a surface for drawing the element
	 */
	Surface getSurface() const;

	/**
	 * Returns a surface for drawing the element
	 */
	Surface getSurface(const Common::Rect &r) const;

	/**
	 * Returns a surface for drawing the element, using a passed window
	 * to restrict the returned drawing area.
	 * @remarks		The window bounds are in text co-ordinates
	 */
	Surface getSurface(const Window &win) const;

	/**
	 * Returns a surface for drawing the element, using a passed window
	 * to restrict the returned drawing area.
	 * @remarks		The window bounds are in text co-ordinates and parameter in Pascal order
	 */
	Surface getSurface(uint8 bottom, uint8 right, uint8 top, uint8 left) const;

	/**
	 * Clear the surface
	 */
	virtual void clearSurface();

	/**
	 * Draws the element
	 */
	virtual void draw();

	/**
	 * Called for game frame ticks
	 */
	virtual bool tick();

	/**
	 * Find a view by name
	 */
	virtual UIElement *findView(const Common::String &name);

    virtual void handleMenuResult(bool success, Common::KeyCode key, short value) {
        // Default implementation (optional)
    }

	virtual void handleMenuResult(const MenuResultMessage &result) {
		short value = result._hasIntValue ? (short)result._intValue : 0;
		handleMenuResult(result._success, result._keyCode, value);
	}

	/**
	 * Called when an ECL opcode handler posts a VM memory-write notification.
	 * Override in views/dialogs that need to react to specific address writes.
	 */
	virtual void handleEclVmMessage(const EclVmMessage &msg) {}

	/**
	 * Handles events
	 */
	#define MESSAGE(NAME) \
	protected: \
		virtual bool msg##NAME(const NAME##Message &e) { \
			for (Common::Array<UIElement *>::iterator it = _children.begin(); \
					it != _children.end(); ++it) { \
				if ((*it)->msg##NAME(e)) return true; \
			} \
			return false; \
		} \
	public: \
		bool send(const Common::String &viewName, const NAME##Message &msg) { \
			UIElement *view = UIElement::findViewGlobally(viewName); \
			assert(view); \
			return view->msg##NAME(msg); \
		} \
		bool send(const NAME##Message &msg) { \
			return msg##NAME(msg); \
		} \

	#define VIEW_MESSAGE(NAME) \
	protected: \
		virtual bool msg##NAME(const NAME##Message &e) { \
			return false; \
		} \
	public: \
		bool send(const Common::String &viewName, const NAME##Message &msg) { \
			UIElement *view = UIElement::findViewGlobally(viewName); \
			assert(view); \
			return view->msg##NAME(msg); \
		} \
		bool send(const NAME##Message &msg) { \
			return msg##NAME(msg); \
		}

	VIEW_MESSAGE(MouseMove);
	MESSAGE(Focus);
	MESSAGE(Unfocus);
	MESSAGE(MouseEnter);
	MESSAGE(MouseLeave);
	MESSAGE(Keypress);
	MESSAGE(MouseDown);
	MESSAGE(MouseUp);
	MESSAGE(Action);
	MESSAGE(Game);
	MESSAGE(Value);
	#undef MESSAGE
};

struct Cursor {
	Graphics::ManagedSurface _image;
	Graphics::ManagedSurface _mask;
	int _hotspotX = 0;
	int _hotspotY = 0;
	/** Transparent color of _image, used when there is no _mask. */
	uint32 _keyColor = 0;
};
typedef Common::Array<Cursor> CursorArray;

/**
 * Main events and view manager. This is kept separate from the engine
 * class because the engine may add a lot of globals and bring in other
 * classes. So to save on compilation time, classes that only need to
 * access basic view management methods like addView or replaceView
 * only need to include events.h rather than the whole engine.
 */
class Events : public UIElement {
private:
	Graphics::Screen *_screen = nullptr;
	Common::Stack<UIElement *> _views;
	bool _cursorVisible = false;
	bool _mouseEnabled = false;
	/** Key presses queued by queueKey() and not yet processed. */
	int _queuedKeys = 0;
	/** The pointer shape must be chosen again (see updatePointer). */
	bool _pointerDirty = true;
	UIElement *_pointerView = nullptr;
	int _cursorNum = -1;
	Common::Array<MenuResultMessage> _pendingMenuResults;
	Common::Array<EclVmMessage> _pendingEclVmMessages;
	/** An active input-loop dialog and the view focused when it started. */
	struct MouseOwner {
		UIElement *_owner;
		UIElement *_view;
	};
	/** Newest last (see addMouseOwner). */
	Common::Array<MouseOwner> _mouseOwners;

	/**
	 * The newest mouse owner of the focused view: started in it or inside
	 * its element tree. Menus a dialog drives without parenting them only
	 * have the first.
	 */
	UIElement *mouseTarget() const;
	/** Index of the newest owner of the view below index end, -1 for none. */
	int ownerIndexBelow(int end, const UIElement *view) const;

	/** Send a mouse message to the target, bubbling up its parents. */
	template<class T>
	bool routeMouse(const T &msg, const char *kind);

	/**
	 * Choose the pointer shape for the current position: a move nobody
	 * claims shows the default pointer. Done on each move and, as the
	 * original does when a menu opens, when the mouse owner or view changes.
	 */
	void updatePointer(const Common::Point &pos);
	void refreshPointer();

protected:
	CursorArray _cursors;
	void dispatchPendingMenuResults();
	void dispatchPendingEclVmMessages();

protected:
	/**
	 * Process an event
	 */
	void processEvent(Common::Event &ev);

	/**
	 * Performs game specific setup
	 */
	virtual void setup() = 0;

	/**
	 * Returns true if the game should quit
	 */
	virtual bool shouldQuit() const = 0;

	/**
	 * Overrides events we want to only go to the focused view
	 */
	#define MESSAGE(NAME) \
		bool msg##NAME(const NAME##Message &e) override { \
			return !_views.empty() ? focusedView()->msg##NAME(e) : false; \
		}
	MESSAGE(Action);
	MESSAGE(Focus);
	MESSAGE(Unfocus);
	MESSAGE(MouseEnter);
	MESSAGE(MouseLeave);
	MESSAGE(Keypress);
	MESSAGE(MouseDown);
	MESSAGE(MouseUp)
	MESSAGE(MouseMove);
	#undef MESSAGE
public:
	Events();
	virtual ~Events();

	/**
	 * Main game loop
	 */
	void runGame();

	/**
	 * Sets the focus to a new view
	 */
	void replaceView(UIElement *ui, bool replaceAllViews = false);
	void replaceView(const Common::String &name, bool replaceAllViews = false);

	/**
	 * Adds a focused view to the view stack without replacing current one
	 */
	void addView(UIElement *ui);
	void addView(const Common::String &name);

	/**
	 * Clears the view list
	 */
	void clearViews();

	/**
	 * Pops a view from the view stack
	 */
	void popView();

	/**
	 * Redraws the views in order. This is used in rare cases
	 * where a view draws outside it's defined area, and needs
	 * to restore whether the background was before
	 */
	void redrawViews();

	/**
	 * Returns the currently focused view, if any
	 */
	UIElement *focusedView() const {
		return _views.empty() ? nullptr : _views.top();
	}

	/**
	 * Returns the view prior to the current view, if any
	 */
	UIElement *priorView() const {
		return _views.size() < 2 ? nullptr :
			_views[_views.size() - 2];
	}

	/**
	 * Returns true if a view of a given name is present
	 * at all in the visible view stack
	 */
	bool isPresent(const Common::String &name) const;

	/**
	 * Returns true if combat is active
	 */
	bool isInCombat() const {
		return isPresent("Combat");
	}

	/**
	 * Returns the underlying screen
	 */
	Graphics::Screen *getScreen() const {
		return _screen;
	}

	/**
	 * Draws the focused view
	 */
	void drawElements() {
		if (_views.empty())
			return;
		// A view repaints as a whole, in its own order: a dialog redrawn
		// alone would cover the dialogs above it.
		UIElement *view = focusedView();
		if (view->childNeedsRedraw())
			view->redraw();
		view->drawElements();
	}

	/**
	 * Add a keypress to the event queue
	 */
	void addKeypress(const Common::KeyCode kc);

	void postMenuResult(const MenuResultMessage &result) {
		_pendingMenuResults.push_back(result);
	}

	void postMenuResult(const Common::String &targetViewName,
			bool success,
			Common::KeyCode keyCode,
			int intValue = 0,
			const Common::String &stringValue = Common::String(),
			bool hasIntValue = false,
			bool hasStringValue = false);

	/**
	 * Post an ECL VM memory-write notification.  The message is queued and
	 * dispatched to the focused view at the start of the next frame (or
	 * modal input pump), mirroring the MenuResultMessage dispatch pattern.
	 */
	void postEclVmMessage(const EclVmMessage &msg) {
		_pendingEclVmMessages.push_back(msg);
	}

	void postEclVmMessage(uint16 address, uint8 value);
	void postEclVmMessage(uint16 address, int8 value);
	void postEclVmMessage(uint16 address, uint16 value);
	void postEclVmMessage(uint16 address, int16 value);
	void postEclOpcodeMessage(uint16 pc, uint8 opcode,
			EclVmMessage::OpcodePhase phase,
			int16 result = 0);
	void postEclSyscallMessage(uint16 pc, uint8 opcode,
			uint16 syscallTag,
			int16 result = 0);
	void postEclSyscallMessage(uint16 pc, uint8 opcode,
			EclVmMessage::SyscallTag syscallTag,
			int16 result = 0);
	void postEclStateMessage(uint16 stateTag, uint16 rawValue,
			EclVmMessage::ValueType valueType = EclVmMessage::VT_UINT16);
	void postEclStateMessage(EclVmMessage::StateTag stateTag,
			uint16 rawValue,
			EclVmMessage::ValueType valueType = EclVmMessage::VT_UINT16);

	/**
	 * Pumps one modal UI frame (events + pending menu results + draw/update)
	 * without executing game tick logic. This is used by synchronous syscall
	 * bridges waiting on dialog input.
	 */
	bool pumpModalInputFrame();

	/**
	 * Events manager doesn't have any intrinsic drawing
	 */
	void draw() override {}

	/**
	 * Called once every game frame
	 */
	bool tick() override {
		return !_views.empty() ? focusedView()->tick() : false;
	}

	/**
	 * Calling the close method for g_events closes the active view
	 */
	void close() override {
		focusedView()->close();
	}

	/**
	 * Set the cursor
	 */
	void setCursor(int cursorNum);

	/**
	 * Whether mouse events reach the views; the cursor stays hidden while
	 * they don't (the versions without a mouse).
	 */
	void setMouseEnabled(bool enabled) { _mouseEnabled = enabled; }
	bool isMouseEnabled() const { return _mouseEnabled; }

	/**
	 * Register an active input-loop dialog. As in the original, where only
	 * the running menu loop reads the mouse, clicks go to the newest one of
	 * the focused view, then up its parents, then to the view.
	 */
	void addMouseOwner(UIElement *owner);
	void removeMouseOwner(UIElement *owner);
	/** The owner that gets the next click, nullptr when it's the view. */
	UIElement *mouseOwner() const {
		UIElement *target = mouseTarget();
		return target == focusedView() ? nullptr : target;
	}

	/**
	 * Queue a key press, handled on the next poll like a typed key. Used
	 * for clicks, so a click and its key share one code path.
	 */
	void queueKey(const Common::KeyState &key);
};

extern Events *g_events;

} // namespace Goldbox

#endif
