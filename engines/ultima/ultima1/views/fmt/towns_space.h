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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_SPACE_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_SPACE_H

#include "common/array.h"
#include "common/random.h"
#include "common/rect.h"
#include "ultima/ultima1/data/towns_galaxy.h"
#include "ultima/ultima1/views/fmt/towns_play_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Space travel of the FM Towns game. The player sees either the sector from
 * above or the view from the front of the ship.
 */
class TownsSpace : public TownsPlayView {
private:
	enum State {
		kStateNone,
		kStateCountdown,
		kStateFly,
		kStateShot,			// Shows the beams for a moment
		kStateHyperjump,
		kStateScan,			// Waits for a key, with a map of the sectors
		kStateInventory,	// Waits for a key, with a box over the view
		kStateChooseShip,
		kStateLeaving		// Before going back to Sosaria
	};

	enum JumpPhase {
		kJumpAccelerate,
		kJumpLightspeed,	// The stars leave trails
		kJumpClear,			// The same stars erase them
		kJumpSlowDown
	};

	struct Beam {
		Common::Point _from;
		Common::Point _to;
	};

	static const int kStars = 40;
	static const int kStarPlaces = 129;

	Data::TownsGalaxy _galaxy;
	Common::Array<byte> _spaceTiles;
	Common::Array<byte> _playerTiles;
	Shared::TextBox *_viewBox = nullptr;
	Shared::TextBox *_statusBox = nullptr;
	Shared::TextBox *_sideBox = nullptr;
	State _state = kStateNone;
	uint32 _nextTime = 0;		// Of anything but flying
	uint32 _lastTime = 0;
	uint32 _frameTime = 0;		// That hasn't been used for a frame yet
	uint _idleFrames = 0;
	int _countdown = 0;
	bool _isMarkVisible = false;	// In the sector scan

	bool _isFrontView = false;
	int _drawnFacing = 0;
	bool _isBurning = false;	// Whether the drawn ship shows it
	int _exhaust = 0;			// Frames until the engine stops burning
	int _speed = 0;				// Only in the front view
	int _oldSpeed = 0;			// When the front view was opened

	JumpPhase _jumpPhase = kJumpAccelerate;
	int _jumpStep = 0;
	int _jumpSpeed = 0;			// The speed before and after the jump
	uint32 _jumpSeed = 0;

	Common::RandomSource _starRandom;
	Common::Point _stars[kStars];		// Relative to the crosshair
	Common::Point _drawnStars[kStars];	// On the screen
	Common::Point _starPlaces[kStarPlaces];	// Where new ones appear
	Common::Point _crosshair;
	Common::Point _steering;

	Common::Point _enemy;		// 0 if there is none in the view
	int _enemySize = 0;
	int _enemyTimer = 0;
	Common::Array<Beam> _beams;

	int countVehicles(int vehicle) const override;
	void drawTile(const Common::Array<byte> &tiles, int tile, int x, int y);
	void drawLine(int x1, int y1, int x2, int y2, int color);
	void drawStatus();
	void drawView();
	void drawSector();
	void drawCrosshair(int color);

	void countDown();
	void liftOff();
	void openSideBox();
	void fly(uint32 now);
	uint32 frameMillis() const;
	void flyInSector();
	void flyInFrontView();
	void crash(int effect);
	/** Returns false if nothing is left of the shield */
	bool damageShield(int amount);
	void dock();
	void askShip();
	void chooseShip(Data::TownsDockSide side);
	void land();
	void die();
	/** Go back to Sosaria after showing the last messages */
	void leave();

	static bool isInView(const Common::Point &pos);
	Common::Point getStarPlace();
	void setupStarPlaces();
	void setupStars();
	void centerCrosshair();
	void moveStars(bool erase, bool steer);

	void findEnemy();
	void moveEnemy();
	void enemyFires();
	void addBeam(int x1, int y1, int x2, int y2, int color);
	void showBeams();
	void removeBeams();

	void pass();
	void move(Data::TownsDockSide direction);
	void steer(Data::TownsDockSide direction);
	void setSpeed(int speed);
	void fire();
	void toggleView();
	void hyperjump();
	void updateJump();
	void nextJumpPhase(JumpPhase phase);
	void finishJump();
	void inform();
	void drawSectorMark(int x, int y);
	void blinkSectorMark();
	void closeScan();
	void showInventory();
	void openInventoryBox();
	void closeInventoryPage();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsSpace();
	~TownsSpace() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
