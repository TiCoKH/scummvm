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

#ifndef WIZARDRY_VIEWS_MAZE_MAZE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_MAZE_VIEW_H

#include "wizardry/game/specials.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Walking in the maze of Wizardry I-III: the view, moves, the squares,
 * special squares, fights and the endings. Wizardry IV's maze is
 * WerdnaMazeView, which builds on it.
 */
class MazeView : public Town::TownView {
protected:
	enum State {
		kWalking,
		kSaid,        ///< a box with a message for a moment, then on
		kStairs,      ///< stairs: take them, yes or no
		kQuit,        ///< leave the expedition, yes or no
		kElevator,    ///< which button
		kEventText,   ///< the text of a special square, page by page
		kEventSearch, ///< search, yes or no
		kEventFound,  ///< who got the item, until RETURN
		kEventPool,   ///< who wades in
		kEventRiddle, ///< typing the answer
		kEventFee,    ///< pay, yes or no
		kEventSphinx, ///< typing the answer to the sphinx
		kMainText,    ///< the party wiped out, or the game won: until RETURN
		kKnights,     ///< Wizardry II won: make this one a knight, yes or no;
		              ///< Wizardry III: award a star
		kOrbAsk,      ///< Wizardry III: give up the orb, yes or no
		kSearching,   ///< SEARCHING. with its dots
		kNoOne,       ///< no one found, for a moment
		kInspect,     ///< those lying in the room: get one, or leave
		kInspectWho,  ///< which of them
		kDelay,       ///< typing the delay of the lines of a fight
		kArrow,       ///< the arrow of a move over the view before it, for a moment
		kFirstOwnState  ///< a view built on this one numbers its states from here
	};

	enum {
		kArrowFrames = 3,   ///< how long the arrow shows, unless a key comes first
		/** A pass of SPECIALS 7 over the room: about an eighth of a second on a PC-98 */
		kSearchDotFrames = kFrameRate / 8,
		/**
		 * SPECIALS 15: PRESS hides and shows after each timed wait of unit
		 * 13 (operation 19) of 5, 10 timer ticks
		 */
		kPressBlinkFrames = kFrameRate * 10 * 10 / 182
	};

	int _state = kWalking;
	Common::String _said, _said2;
	bool _windows = true;       ///< the line of commands and the party show
	bool _partyShown = true;
	bool _leaveAfterSaid = false;
	int _encounter = -1;        ///< monster of a fight about to start
	int _encounterKind = 0;     ///< its EncounterKind
	int _loadedLevel = -1;      ///< level whose rooms are being kept track of
	bool _campFirst = false;    ///< camp opens as soon as the party is in
	bool _fromCamp = false;     ///< camp is open over the maze
	bool _fromMap = false;      ///< the automap is shown: nothing happens on its closing
	Specials::Event _event;
	Common::Array<Common::String> _eventLines;
	uint _eventPage = 0, _eventNext = 0;
	bool _eventRefusal = false;      ///< the text shown is that of being turned back
	TileImage _eventPicture;         ///< shown with the text, if not empty
	uint _pressFrames = 0;
	bool _pressHidden = false;       ///< PRESS blinks under the text
	bool _canRun = true;
	Common::Array<Common::String> _mainText;
	bool _knightsNext = false;  ///< after the text, the choice of knights
	int _winner = -1;           ///< roster place of who brought the staff
	uint _knight = 0;           ///< roster place asked about
	int _knightsLeft = 0;
	bool _stars = false;        ///< the choice is of stars, not knights
	Common::Array<uint> _starParty;   ///< roster places of the party that brought the orb
	Common::String _orbKeys;          ///< yes and no to giving it up
	Common::Array<uint> _found;   ///< those lying in the room; Screens::kNobody once picked up
	uint _searchPasses = 0, _searchDots = 0;
	Common::String _typed;
	Specials::Fee _fee;
	MazeState _arrowFrom;       ///< where the party was, shown under the arrow
	uint16 _arrow = 0;          ///< glyph of the arrow
	bool _poisonDue = false;    ///< poison works as soon as the party waits for a command
	Common::Array<uint> _died;  ///< who died of it, still to be told
	bool _arrowStep = false;    ///< a step, whose square acts once the arrow is gone

	void startEvent(uint index);
	void showEventText(int text);
	virtual void eventAfterText();
	void eventGive(int item);
	bool typeAnswer(uint16 ascii, uint maxLength);
	void chooseEvent(uint16 ascii);
	void storeLevel();
	void partyWipedOut();

	void say(const Common::String &text);
	/** Fills the levels from the scenario, if not done yet */
	static void loadLevels();
	/** @returns false if the party is turned away, back to the castle */
	bool loadLevel();
	void enterSquare();
	void transfer(uint index);
	/** Stairs or a transfer to another level; 0 and below is the castle */
	virtual void changeLevel(int target);
	virtual void backToTown();
	void nextKnight(uint from);
	/**
	 * Puts an ending text from @p first up to "!END!" in _mainText
	 * @param withLast  Adds the line after "!END!" below a gap
	 * @returns the line after "!END!"
	 */
	Common::String endingText(uint first, bool withLast);
	bool inStarParty(uint rosterIndex) const;
	void showArrow(const MazeState &from, uint16 glyph, bool step);
	void arrowDone();
	void afterStep();
	/** The square stepped on has acted: an encounter, then poison */
	virtual void squareDone();
	/** Poison and healing items, if due, and who died of it */
	virtual void poisonStep();

	/**
	 * A command other than a move is done: what may come of it, else the
	 * maze shows
	 */
	void commandDone();

	/** The level was copied from the kept levels into the one played */
	virtual void levelCopied() {}
	/** A level other than the last one played is entered */
	virtual void levelEntered() {}
	/** @returns false if the square waits before it acts */
	virtual bool squareNumbers(uint index) { return true; }
	/** @returns true if the step waits there, for the square to act later */
	virtual bool squareWaits() { return false; }
	/** A pit (type 2) or a damage square (type 7) */
	virtual void squareHarm(uint index, uint type);
	virtual void squareSpecial(uint index);
	virtual void squareEncounter(uint index);
	/** @returns true if a step brings a fight or a message */
	virtual bool stepEncounter();
	/** @returns true if a command other than a step brings something */
	virtual bool commandEncounter() { return false; }
	/** @returns true if what follows a message was taken care of */
	virtual bool afterSaid() { return false; }
	/** The party shows with the windows off */
	virtual bool partyWithoutWindows() const { return false; }
	/** A key that is no command */
	virtual void otherKey() {}
	virtual void bumpedWall() {}
	virtual void windowsToggled() {}
	/** The delay of the lines of a fight was typed */
	virtual void delaySet(int delay) {}
	virtual void campOpening() {}
	virtual void drawState(Screens &screens);
	/** Another square drawn with a special's mark: x and y, or left at -1 */
	virtual void extraMark(int &x, int &y) const {}
	/** Whether the mark of extraMark() was in sight as the view was drawn */
	virtual void extraMarkSeen(bool seen) {}
	/** A step forward was taken from @p from */
	virtual void stepped(const MazeState &from) {}
	/** How long PRESS shows, and is hidden, under the text of an event */
	virtual uint pressBlinkFrames() const { return kPressBlinkFrames; }
	/** Each wait for RETURN starts with PRESS shown */
	void restartPress();

	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	void choose(int result, uint16 ascii) override;
	void chooseStairs(uint16 ascii);
	void chooseInspect(int result);
	void chooseInspectWho(uint16 ascii);
	void chooseMainText(uint16 ascii);
	void chooseOrbAsk(uint16 ascii);
	void chooseKnights(uint16 ascii);
	void chooseElevator(uint16 ascii);
	void chooseEventSearch(uint16 ascii);
	void chooseDelay(uint16 ascii);
	void chooseCommand(uint16 ascii);
	void timeout() override;

public:
	MazeView(const Common::String &name = "Maze") : TownView(name) {}

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;

	/** The view of the maze of the game played: Wizardry IV's or the classic one */
	static MazeView &current();

	/** Whether the party is in the maze: its view, or Wizardry V's, is open */
	static bool partyInMaze();

	/**
	 * Sends the party into the maze
	 * @param start  Where it comes back in, for a party restarted where it
	 *               was left; nullptr to go down the stairs from the castle,
	 *               with all spells
	 * @param inCamp  Start in camp, as from the castle or for a restarted
	 *               party; not after MALOR
	 */
	static void enter(const MazeState *start = nullptr, bool inCamp = false);

	bool windowsShown() const { return _windows; }
	/** The party waits for a command, with nothing else on screen */
	bool waitsForCommand() const { return _state == kWalking; }
	bool partyShown() const { return _partyShown; }
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
