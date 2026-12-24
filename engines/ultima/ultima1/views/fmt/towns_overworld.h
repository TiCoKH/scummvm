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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_world.h"
#include "ultima/ultima1/gfx/fmt/towns_tiles.h"
#include "ultima/ultima1/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Overworld of the FM Towns game. So far the player can only walk around.
 */
class TownsOverworld : public TownsGameView {
private:
	static const int kViewTiles = 11;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	Data::TownsWorld _world;
	Gfx::TownsTiles _tiles;
	Common::Array<byte> _viewPixels;
	bool _running = false;
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	uint _idleFrames = 0;
	int _foodCounter = 1;

	Gfx::TextBox *_statusBox = nullptr;
	Gfx::TextBox *_attributeBox = nullptr;
	Gfx::TextBox *_messageBox = nullptr;
	Gfx::TextBox *_locationBox = nullptr;

	static Data::TownsCharacter &player();
	int playerSprite() const;

	void drawStatusLabels();
	void drawResources();
	void drawAttributes();
	void drawMap();
	void drawSpriteAt(int mapX, int mapY, int sprite);
	void message(const char *key);

	void animate();
	void pass();
	void move(int deltaX, int deltaY, const char *directionKey);
	void endTurn();
	void die();
	void findStartingPlace();
	void quitToTitle();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
