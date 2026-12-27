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

#ifndef WIZARDRY_VIEWS_MAZE_WERDNA_MAZE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_WERDNA_MAZE_VIEW_H

#include "wizardry/game/werdna.h"
#include "wizardry/views/maze/maze_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Werdna in the maze of Wizardry IV: the ghost of Trebor, the patrols
 * and adventurers, the jeweled fruit, and IV's special squares.
 */
class WerdnaMazeView : public MazeView {
protected:
	enum WerdnaState {
		kEventSummon = kFirstOwnState, ///< choosing the monsters of a pentagram
		kGates,       ///< the gates of hell, B)RIBES, U)SE or R)UN
		kGatesEnter,  ///< they are open: enter, yes or no
		kAltar,       ///< the altar on the ziggurat: G)OLD, I)TEM or L)EAVE
		kAltarGold,   ///< half his gold, yes or no
		kAltarSwords, ///< the three stones in place: which sword
		kVoidDoor,    ///< the doorway to the void: the two keys of the next text
		kWade,        ///< a pool: wade in, yes or no
		kItemChoice,  ///< an item of Werdna's to use or to offer
		kSceneLines,  ///< what the offering did, until RETURN
		kIndError,    ///< RUNNER 74 found no numbers for the square: until RETURN
		kCaught,      ///< the ghost of Trebor has Werdna
		kGuardians,   ///< SUMMONING THE GUARDIANS, as a level loads
		kPatrols,     ///< then LAYING OUT PATROL AREAS!
		kTraps,       ///< then SETTING UP THE TRAPS!
		kAsk,         ///< SPECIALS 8: _askMessage, yes or no
		kCodes,       ///< SPECIALS 63: the code numbers of an ending, until RETURN
		kFortune      ///< SPECIALS 72: cash, charge or leave
	};

	enum {
		/** RUNNER 52: the ghost moves after 90 timer ticks without a key */
		kGhostIdleFrames = kFrameRate * 90 * 10 / 182,
		/** SPECIALS 9: PRESS shows and hides every 20 timer ticks */
		kWerdnaPressFrames = kFrameRate * 20 * 10 / 182,
		// UTILITIE 4 as long as on the PC-98: 0.37 and 0.2 seconds
		kPatrolFrames = kFrameRate * 37 / 100,
		kGuardianFrames = kFrameRate * 20 / 100,   // not measured
		kTrapFrames = kFrameRate * 20 / 100
	};

	/** What follows the texts of the gates of hell or the altar */
	enum WerdnaNext {
		kNextNone,
		kNextGates,
		kNextAltar,
		kNextLeave,
		kNextDies,
		kNextWade,
		kNextFight,   ///< adventurer _storyFighter
		kNextBack,    ///< SPECIALS 24, without a text
		kNextFeePaid, ///< SPECIALS 90: to square _fee.destination's aux
		kNextAsk,     ///< the question _askMessage
		kNextScene,   ///< the next step of werdnaScene
		kNextCodes,   ///< SPECIALS 63: the code numbers of ending _ending
		kNextFortune, ///< SPECIALS 72: the choice
		kNextLevelZero  ///< SPECIALS 84: level 0, the save question of Q)UIT
	};
	enum {
		kQueueObtained = -1   ///< in _werdnaTexts: "YOU HAVE OBTAINED ^." for _werdnaItem
	};

	int _adventurers = -1;      ///< first character of a party about to fight
	int _adventurerKind = Werdna::kPartyFixed;   ///< its PartyKind
	bool _adventurersWander = false;             ///< global 20: met by a patrol
	Werdna::Patrols _patrols;   ///< where adventurers lie in wait on the level
	bool _killedBySaid = false;     ///< the fruit went off under Werdna
	bool _grenadeAfterSaid = false; ///< the message ends a command: a pass of RUNNER 60
	int _fallAfterSaid = 0;         ///< the level a pit drops Werdna to, after its message
	bool _squareAfterSaid = false;  ///< off the ziggurat: the square he lands on acts
	bool _grenadeOnFocus = false;   ///< back from camp or a fight: a pass of RUNNER 60
	Werdna::Pentagram _pentagram = { 1, false, false };
	uint _summonPage = 0;
	Common::Array<uint> _summonChosen;   ///< monsters, at most three
	int _pentagramGroup = 0;             ///< SPECIALS 27: aux 0, who may fight
	int _pentagramChance = 0;            ///< aux 1, the fight's chance in 100
	int _pentagramFighter = -1;          ///< who fights once the monsters come

	Werdna::Ghost _ghost;
	Common::String _ghostSaid;   ///< his call, shown until a key
	bool _ghostAfterKey = false; ///< he moves once the command is done
	uint _idleFrames = 0;
	bool _caughtWindow = false;  ///< his call shown, then how he kills
	bool _squareFirst = false;   ///< the special of the square acts on arrival

	Common::Array<int> _werdnaTexts;   ///< first messages of the texts still to show
	int _werdnaNext = kNextNone;
	int _werdnaItem = 0;
	int _gatesStep = 0;                ///< SPECIALS 45: the items used in the right order
	Common::Array<uint> _itemChoices;  ///< Werdna's places listed
	Common::Array<TileImage> _scenePictures;   ///< over the text, side by side
	Common::Array<Common::String> _sceneLines;
	bool _indErrorShown = false;   ///< the square now acts with its kind's numbers
	bool _indErrorStep = false;    ///< the rest of the step follows
	int _werdnaPool = 0;           ///< the kind of pool waded into, aux 0
	bool _pressAtBottom = false;   ///< SPECIALS 9 with local 7: PRESS at row 22
	int _storyFighter = -1;        ///< SPECIALS 22: who fights after the story
	bool _storyWanders = false;    ///< global 20 for that fight
	bool _question = false;        ///< the riddle is SPECIALS 35's
	uint _askMessage = 0;
	bool _sceneYes = false;        ///< the answer to the last question
	int _sceneStep = 0;
	int _ending = 0;               ///< 1 to 5
	int _fortuneX = -1;            ///< RUNNER locals 458 and 457: the fortune's square
	int _fortuneY = -1;
	bool _fortuneSeen = false;     ///< RUNNER local 455: drawn in the last view
	int64 _codes[3] = {};

	void moveGhost();
	/**
	 * Adventurers may come after a command
	 * @returns true if they do
	 */
	bool werdnaEncounter(bool stepped);
	/**
	 * RUNNER 77 after a command, once the test for adventurers brought
	 * nobody: the jeweled fruit's count
	 * @returns true if there is one to show
	 */
	bool werdnaGrenade();
	/** RUNNER 62: a pit (type 2) or a damage square (type 7) */
	void werdnaHarm(uint index, uint type);
	void startWerdnaEvent(uint index);
	/** The guards of an armed square, from the first adventurer on */
	void werdnaGuards(int first, bool forgotten);
	/** A pool to wade in, or the fountain that opens for an item */
	void werdnaFountain(int kind, int pool, int text);
	/** Arms the squares within a distance of Werdna, but not his own */
	void armPatrols(int reach);
	/** SPECIALS 22: pictures and a text (kind 12 or 13), then perhaps a fight */
	void werdnaStory(int kind, int aux0, int text);
	/** SPECIALS 24: back to the square before, then text @p text unless -1 */
	void werdnaGoBack(int text);
	void werdnaRiddle(int answers, int text);
	void werdnaAnswer();
	void werdnaFee(uint16 ascii);
	/** SPECIALS 35: answers in text @p text + 1 */
	void werdnaQuestion(int text);
	void startWerdnaEncounter(uint index);
	/** RUNNER 70, 72: insect fumes on level 6 keep adventurers away */
	bool fumesKeepAway();
	void startSummon();
	void chooseSummon(uint16 ascii);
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
	void chooseGates(uint16 ascii);
	void chooseWade(uint16 ascii);
	void chooseVoidDoor(uint16 ascii);
	void chooseGatesEnter(uint16 ascii);
	void chooseAltar(uint16 ascii);
	void chooseAltarGold(uint16 ascii);
	void chooseItemChoice(uint16 ascii);
	/**
	 * SPECIALS 60, 61, 62, 66 and 68: texts and questions of kind
	 * _event.kind, step _sceneStep
	 */
	void werdnaScene();
	/** One scene; true to show the texts queued and walk on */
	bool scenePortal(int step);
	bool sceneNest(int step);
	bool sceneBarons(int step);
	bool sceneWitch(int step);
	bool sceneShop(int step);
	bool sceneDukes(int step);
	bool sceneKadorto(int step);
	bool sceneBoltac(int step);
	bool sceneRose();
	bool scenePelican();
	bool sceneOrderTrade();
	bool sceneChivalry();
	bool sceneCaptains(int step);
	void sceneText(int text);
	/** SPECIALS 8: the queued texts, then the question */
	void sceneAsk(uint message);
	/** SPECIALS 20 with global 20 = 1, after the queued texts */
	void sceneFight(int who);
	/** SPECIALS 71 and 63: the texts queued, then ending @p ending */
	void sceneEnding(int ending);
	/** SPECIALS 70: the text queued, then Werdna's death */
	void sceneDeath(int text);

	/** RUNNER 1: the fortune's square, near Werdna */
	void placeFortune();
	/** RUNNER 80: the fortune's square moves away from @p from */
	void fleeFortune(const MazeState &from);
	/** RUNNER 60 with SPECIALS 72: Werdna on the fortune's square */
	bool meetFortune();
	/** SPECIALS 75, 76 and the leaving: A, B or C */
	void chooseFortune(int choice);
	/** SPECIALS 73: the next of the fortunes */
	void tellFortune();

	void levelCopied() override;
	void levelEntered() override;
	bool squareNumbers(uint index) override;
	bool squareWaits() override;
	void squareDone() override;
	/** Nothing: squareDone() does it with the step itself */
	void poisonStep() override {}
	void squareHarm(uint index, uint type) override;
	void squareSpecial(uint index) override;
	void squareEncounter(uint index) override;
	bool stepEncounter() override;
	bool commandEncounter() override;
	bool afterSaid() override;
	bool partyWithoutWindows() const override { return true; }
	void otherKey() override;
	void bumpedWall() override;
	void windowsToggled() override;
	void delaySet(int delay) override;
	void campOpening() override;
	void drawState(Screens &screens) override;
	void extraMark(int &x, int &y) const override;
	void extraMarkSeen(bool seen) override;
	void stepped(const MazeState &from) override;
	uint pressBlinkFrames() const override { return kWerdnaPressFrames; }
	void eventAfterText() override;
	/**
	 * RUNNER 61: 0 and -1 are levels 13 and 14, 15 is 1; level 5 comes
	 * fresh from its copy, record 15
	 */
	void changeLevel(int target) override;
	void backToTown() override;

	void choose(int result, uint16 ascii) override;
	void chooseWerdnaElevator(uint16 ascii);
	void chooseWerdnaEventSearch(uint16 ascii);
	void chooseWerdnaIndError(uint16 ascii);
	void timeout() override;

public:
	WerdnaMazeView() : MazeView("Werdna.Maze") {}

	bool msgFocus(const FocusMessage &msg) override;
	bool tick() override;

	/**
	 * Werdna back in the maze as saved, with the windows of O)FF and
	 * S)TATUS. The special of his square acts at once (RUNNER 85). On
	 * level 0 (SPECIALS 84) the save question comes again instead.
	 */
	static void enterWerdna(const MazeState &place, bool windows, bool party);

	/** The same, with the level as it was left: Werdna just waits for a command */
	static void enterWerdna(const MazeState &place, bool windows, bool party,
		const Werdna::Visit &visit);

	/** The level as it is, for a ScummVM save */
	static Werdna::Visit visit();

	/**
	 * SHOPS 7: saving on level 5, that level's record as play left it
	 * (CXP 1,4: 1024 bytes); elsewhere empty
	 */
	static Common::Array<byte> levelState();
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
