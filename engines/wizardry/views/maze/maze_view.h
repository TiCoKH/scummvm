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
#include "wizardry/game/werdna.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Walking in the maze.
 *
 * So far: the view of the walls, moving and turning, stairs, chutes,
 * transfers, spinners, pits, rock, and leaving the expedition. Still to
 * come: fights, special squares, elevators, the camp and the marks on
 * floor and ceiling.
 */
class MazeView : public Town::TownView {
private:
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
		kEventSummon, ///< Wizardry IV: choosing the monsters of a pentagram
		kGates,       ///< Wizardry IV: the gates of hell, B)RIBES, U)SE or R)UN
		kGatesEnter,  ///< they are open: enter, yes or no
		kAltar,       ///< the altar on the ziggurat: G)OLD, I)TEM or L)EAVE
		kAltarGold,   ///< half his gold, yes or no
		kAltarSwords, ///< the three stones in place: which sword
		kVoidDoor,    ///< the doorway to the void: the two keys of the next text
		kWade,        ///< a pool: wade in, yes or no
		kItemChoice,  ///< an item of Werdna's to use or to offer
		kSceneLines,  ///< what the offering did, until RETURN
		kIndError,    ///< RUNNER 74 found no numbers for the square: until RETURN
		kMainText,    ///< the party wiped out, or the game won: until RETURN
		kKnights,     ///< Wizardry II won: make this one a knight, yes or no;
		              ///< Wizardry III: award a star
		kOrbAsk,      ///< Wizardry III: give up the orb, yes or no
		kInspect,     ///< those lying in the room: get one, or leave
		kInspectWho,  ///< which of them
		kDelay,       ///< typing the delay of the lines of a fight
		kArrow,       ///< the arrow of a move over the view before it, for a moment
		kCaught,      ///< Wizardry IV: the ghost of Trebor has Werdna
		kGuardians,   ///< Wizardry IV: SUMMONING THE GUARDIANS, as a level loads
		kPatrols,     ///< then LAYING OUT PATROL AREAS!
		kTraps        ///< then SETTING UP THE TRAPS!
	};

	enum {
		kArrowFrames = 3,   ///< how long the arrow shows, unless a key comes first
		/** RUNNER 52: the ghost moves after 90 timer ticks without a key */
		kGhostIdleFrames = FRAME_RATE * 90 * 10 / 182,
		/** SPECIALS 9: PRESS shows and hides every 20 timer ticks */
		kPressBlinkFrames = FRAME_RATE * 20 * 10 / 182,
		// UTILITIE 4 as long as on the PC-98: 0.37 and 0.2 seconds
		kPatrolFrames = FRAME_RATE * 37 / 100,
		kGuardianFrames = FRAME_RATE * 20 / 100,   // not measured
		kTrapFrames = FRAME_RATE * 20 / 100
	};

	State _state = kWalking;
	Common::String _said, _said2;
	bool _windows = true;       ///< the line of commands and the party show
	bool _partyShown = true;
	bool _leaveAfterSaid = false;
	int _encounter = -1;        ///< monster of a fight about to start
	int _encounterKind = 0;     ///< its EncounterKind
	int _adventurers = -1;      ///< Wizardry IV: first character of a party about to fight
	int _adventurerKind = Werdna::kPartyFixed;   ///< its PartyKind
	bool _adventurersWander = false;             ///< global 20: met by a patrol
	Werdna::Patrols _patrols;   ///< Wizardry IV: where adventurers lie in wait on the level
	bool _killedBySaid = false;     ///< Wizardry IV: the fruit went off under Werdna
	bool _grenadeAfterSaid = false; ///< Wizardry IV: the message ends a command: a pass of RUNNER 60
	int _fallAfterSaid = 0;         ///< Wizardry IV: the level a pit drops Werdna to, after its message
	bool _squareAfterSaid = false;  ///< Wizardry IV: off the ziggurat: the square he lands on acts
	bool _grenadeOnFocus = false;   ///< Wizardry IV: back from camp or a fight: a pass of RUNNER 60
	int _loadedLevel = -1;      ///< level whose rooms are being kept track of
	bool _campFirst = false;    ///< camp opens as soon as the party is in
	Specials::Event _event;
	Common::Array<Common::String> _eventLines;
	uint _eventPage = 0, _eventNext = 0;
	bool _eventRefusal = false;      ///< the text shown is that of being turned back
	TileImage _eventPicture;         ///< shown with the text, if not empty
	bool _canRun = true;
	Common::Array<Common::String> _mainText;
	bool _knightsNext = false;  ///< after the text, the choice of knights
	int _winner = -1;           ///< roster place of who brought the staff
	uint _knight = 0;           ///< roster place asked about
	int _knightsLeft = 0;
	bool _stars = false;        ///< the choice is of stars, not knights
	Common::Array<uint> _starParty;   ///< roster places of the party that brought the orb
	Common::String _orbKeys;          ///< yes and no to giving it up
	Common::Array<uint> _found;   ///< those lying in the room; TownScreens::kNobody once picked up
	Common::String _typed;
	Specials::Fee _fee;
	MazeState _arrowFrom;       ///< where the party was, shown under the arrow
	uint16 _arrow = 0;          ///< glyph of the arrow
	bool _arrowStep = false;    ///< a step, whose square acts once the arrow is gone
	Werdna::Pentagram _pentagram = { 1, false, false };
	uint _summonPage = 0;
	Common::Array<uint> _summonChosen;   ///< monsters, at most three

	Werdna::Ghost _ghost;
	Common::String _ghostSaid;   ///< his call, shown until a key
	bool _ghostAfterKey = false; ///< he moves once the command is done
	uint _idleFrames = 0;
	uint _pressFrames = 0;
	bool _pressHidden = false;
	bool _caughtWindow = false;  ///< his call shown, then how he kills
	bool _squareFirst = false;   ///< Wizardry IV: the special of the square acts on arrival

	/** Wizardry IV: what follows the texts of the gates of hell or the altar */
	enum WerdnaNext {
		kNextNone,
		kNextGates,
		kNextAltar,
		kNextLeave,
		kNextDies,
		kNextWade,
		kNextFight,   ///< adventurer _storyFighter
		kNextBack,    ///< SPECIALS 24, without a text
		kNextFeePaid  ///< SPECIALS 90: to square _fee.destination's aux
	};
	enum {
		kQueueObtained = -1   ///< in _werdnaTexts: "YOU HAVE OBTAINED ^." for _werdnaItem
	};
	Common::Array<int> _werdnaTexts;   ///< first messages of the texts still to show
	int _werdnaNext = kNextNone;
	int _werdnaItem = 0;
	int _gatesStep = 0;                ///< SPECIALS 45: the items used in the right order
	Common::Array<uint> _itemChoices;  ///< Werdna's places listed
	Common::Array<TileImage> _scenePictures;   ///< over the text, side by side
	Common::Array<Common::String> _sceneLines;
	bool _indErrorShown = false;   ///< the square now acts with its kind's numbers
	bool _indErrorStep = false;    ///< the rest of the step follows

	void startEvent(uint index);
	void startWerdnaEvent(uint index);
	int _werdnaPool = 0;   ///< the kind of pool waded into, aux 0
	bool _pressAtBottom = false;  ///< SPECIALS 9 with local 7: PRESS at row 22
	int _storyFighter = -1;       ///< SPECIALS 22: who fights after the story
	/** SPECIALS 22: pictures and a text (kind 12 or 13), then perhaps a fight */
	void werdnaStory(int kind, int aux0, int text);
	/** SPECIALS 24: back to the square before, then text @p text unless -1 */
	void werdnaGoBack(int text);
	void werdnaRiddle(int answers, int text);
	void werdnaAnswer();
	void werdnaFee(uint16 ascii);
	void startWerdnaEncounter(uint index);
	/** RUNNER 70, 72: insect fumes on level 6 keep adventurers away */
	bool fumesKeepAway();
	void startSummon();
	void chooseSummon(uint16 ascii);
	void showEventText(int text);
	void eventAfterText();
	void eventGive(int item);
	/** SPECIALS 45: the gates of hell */
	void werdnaGates();
	/** SPECIALS 38: the altar on top of the ziggurat */
	void werdnaAltar();
	/**
	 * SPECIALS 15: the item, with what is said about it queued
	 * @param text  Special text shown first if he gets it, or -1
	 */
	void werdnaGive(int id, int failText, int text = -1);
	void showWerdnaText(uint firstMessage);
	/** The next queued text, or what follows them */
	void werdnaContinue();
	void chooseWerdnaEvent(uint16 ascii);
	bool typeAnswer(uint16 ascii, uint maxLength);
	void chooseEvent(uint16 ascii);
	void storeLevel();
	void partyWipedOut();

	void say(const Common::String &text);
	/** @returns false if the party is turned away, back to the castle */
	bool loadLevel();
	void enterSquare();
	void transfer(uint index);
	void backToTown();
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
	/**
	 * Wizardry IV: adventurers may come after a command
	 * @returns true if they do
	 */
	bool werdnaEncounter(bool stepped);

	/**
	 * RUNNER 77 after a command, once the test for adventurers brought
	 * nobody: the jeweled fruit's count
	 * @returns true if there is one to show
	 */
	bool werdnaGrenade();

	/** RUNNER 62: a pit (type 2) or a damage square (type 7) in Wizardry IV */
	void werdnaHarm(uint index, uint type);

	/**
	 * A command other than a move is done: in Wizardry IV the fruit counts
	 * and adventurers may come, else the maze shows
	 */
	void commandDone();
	void moveGhost();

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	MazeView() : TownView("Maze") {}

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;

	/**
	 * Sends the party into the maze
	 * @param start  Where it comes back in, for a party restarted where it
	 *               was left; nullptr to go down the stairs from the castle,
	 *               with all spells
	 * @param inCamp  Start in camp, as from the castle or for a restarted
	 *               party; not after MALOR
	 */
	static void enter(const MazeState *start = nullptr, bool inCamp = false);

	/**
	 * Wizardry IV: Werdna back in the maze as saved, with the windows of
	 * O)FF and S)TATUS. The special of his square acts at once (RUNNER 85).
	 */
	static void enterWerdna(const MazeState &place, bool windows, bool party);

	bool windowsShown() const { return _windows; }
	bool partyShown() const { return _partyShown; }
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
