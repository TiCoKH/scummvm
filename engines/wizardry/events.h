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

#ifndef WIZARDRY_EVENTS_H
#define WIZARDRY_EVENTS_H

#include "common/array.h"
#include "common/stack.h"
#include "graphics/screen.h"
#include "wizardry/messages.h"

namespace Wizardry {

enum {
	kFrameRate = 20,
	kFrameDelay = 1000 / kFrameRate   ///< milliseconds
};

class Events;
struct Views;

class UIElement {
	friend class Events;
private:
	int _timeoutCtr = 0;
protected:
	bool _needsRedraw = true;

	static Views &views();

	void delaySeconds(uint seconds);

	void delayFrames(uint frames);

	void cancelDelay() {
		_timeoutCtr = 0;
	}

	virtual void timeout();

private:
	void drawElements();

public:
	virtual ~UIElement() {}

	void redraw();

	/** Closes the current view */
	virtual void close();

	bool isFocused() const;

	/** Sets the focus to a new view */
	void replaceView(UIElement *ui, bool replaceAllViews = false);

	/** Adds a focused view to the view stack without replacing current one */
	void addView(UIElement *ui);
	void addView();

	virtual void draw() = 0;

	virtual bool tick();

	#define MESSAGE(NAME) \
	protected: \
		virtual bool msg##NAME(const NAME##Message &) { \
			return false; \
		} \
	public: \
		bool send(const NAME##Message &msg) { \
			return msg##NAME(msg); \
		} \

	MESSAGE(Focus);
	MESSAGE(Unfocus);
	MESSAGE(Keypress);
	MESSAGE(MouseDown);
	MESSAGE(MouseUp);
	#undef MESSAGE
};

/** Main events and view manager */
class Events : public UIElement {
private:
	Graphics::Screen *_screen = nullptr;
	Common::Stack<UIElement *> _views;
	Views *_allViews = nullptr;
protected:
	void processEvent(Common::Event &ev);

	virtual bool shouldQuit() const = 0;

	/** Overrides events we want to only go to the focused view */
	#define MESSAGE(NAME) \
		bool msg##NAME(const NAME##Message &e) override { \
			return !_views.empty() ? focusedView()->msg##NAME(e) : false; \
		}
	MESSAGE(Focus);
	MESSAGE(Unfocus);
	MESSAGE(Keypress);
	MESSAGE(MouseDown);
	MESSAGE(MouseUp);
	#undef MESSAGE
public:
	Events();
	virtual ~Events();

	void runGame();

	/** Sets the focus to a new view */
	void replaceView(UIElement *ui, bool replaceAllViews = false);

	/** Adds a focused view to the view stack without replacing current one */
	void addView(UIElement *ui);

	void clearViews();

	void popView();

	UIElement *focusedView() const {
		return _views.empty() ? nullptr : _views.top();
	}

	bool isPresent(const UIElement *ui) const;

	Views &views() const {
		return *_allViews;
	}

	Graphics::Screen *getScreen() const {
		return _screen;
	}

	void drawElements() {
		if (!_views.empty())
			focusedView()->drawElements();
	}

	void draw() override {}

	bool tick() override {
		return !_views.empty() ? focusedView()->tick() : false;
	}

	/** Closes the active view */
	void close() override {
		focusedView()->close();
	}
};

extern Events *g_events;

} // namespace Wizardry

#endif
