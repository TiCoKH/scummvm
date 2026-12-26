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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_MONDAIN_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_MONDAIN_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_arena.h"
#include "ultima/ultima1/views/fmt/towns_play_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Time travel of the FM Towns game, with the battle against Mondain and the
 * ending
 */
class TownsMondain : public TownsPlayView {
private:
	enum State {
		kStateNone,
		kStateStory,		// Waits for a key after each page
		kStateFight,
		kStateDirection,	// For an attack or a spell
		kStateReadyKind,	// Weapon, armour or spell
		kStateReadyItem,
		kStateYell,
		kStateNotice,		// Waits for a key, with a box over the arena
		kStateInventory,	// Same, with more pages
		kStateDefeated,		// Before going back to Sosaria
		kStateVictorious,
		kStateEnding,		// Shows a line at a time
		kStateFinished		// Waits for a key
	};

	Data::TownsArena _arena;
	Common::Array<byte> _tiles;		// The map tiles and both sprite sets
	Shared::TextBox *_statusBox = nullptr;
	State _state = kStateNone;
	uint32 _nextTime = 0;
	uint _idleFrames = 0;
	int _page = 0;				// Of the story
	int _endingLine = 0;
	bool _isCasting = false;	// What the direction is for
	bool _hasWon = false;

	int countVehicles(int vehicle) const override;

	void showStoryPage();
	void openStatusBoxes();
	void drawStatus();
	void startBattle();
	void drawArena();
	void drawSquare(const Common::Point &pos);
	void drawImage(int image, const Common::Point &pos);
	void animate();
	void closeNotice();

	/** Show a message for a command that does nothing here */
	void refuse(const char *key);
	void endTurn();
	void mondainAttacks();
	void mondainCasts();
	void drainAttributes();
	void hurtPlayer(int damage);

	void move(int deltaX, int deltaY, const char *directionKey);
	void attack();
	void askDirection(bool isCasting);
	void handleDirection(const Graphics::Views::KeypressMessage &msg);
	void strike(int deltaX, int deltaY, int range, int damage, int chance);
	void cast();
	void castAhead(int deltaX, int deltaY);
	void showSpellResult(bool hasWorked);
	bool isSpellSuccessful();
	int getMagicPower();
	void get();
	void inform();
	void showInventory();
	void openInventoryBox();
	void closeInventoryPage();
	void handleYellKey(const Graphics::Views::KeypressMessage &msg);
	void handleCommand(const Graphics::Views::KeypressMessage &msg);

	void lose();
	void win();
	void startEnding();
	void showEndingLine();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsMondain();
	~TownsMondain() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
