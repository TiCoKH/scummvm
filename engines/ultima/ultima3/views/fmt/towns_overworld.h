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

#ifndef ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "ultima/ultima3/data/towns_map.h"
#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/data/towns_world_state.h"
#include "ultima/ultima3/gfx/fmt/towns_tiles.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Sosaria and its towns and castles in the FM Towns version */
class TownsOverworld : public TownsGameView {
private:
	static const int kViewTiles = Data::TownsMap::kViewTiles;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	enum State {
		kStateNone,
		kStateCommand,
		kStateConfirmExit
	};

	Data::TownsMap _map;
	Gfx::TownsTiles _tiles;
	Common::Array<byte> _viewPixels;
	State _state = kStateNone;
	int _x = 0;
	int _y = 0;
	int _sprite = 0;			// Picture of the party
	int _wind = 0;				// 0 for none, or north, east, south, west
	int _windFrames = 0;		// Until it may change
	uint32 _nextFrameTime = 0;
	uint _frame = 0;

	Shared::TextBox *_playerBoxes[Data::TOWNS_PARTY_SIZE] = {};
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_windBox = nullptr;
	Shared::TextBox *_moonBox = nullptr;

	Data::TownsParty &party() const;
	Data::TownsWorldState &world() const;
	bool isActive() const { return _state != kStateNone; }

	void openPlayerBoxes();
	/** Show the values and the picture of a member (SCR_drawPlayer) */
	void drawPlayer(int index);
	void drawMap();
	void drawMoons();
	void drawMoon(int column, int phase);
	void updateWind();
	void animate();

	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();
	void move(int deltaX, int deltaY, const char *directionKey);
	/** Quit and save */
	void saveGame();
	void answerExit(const Graphics::Views::KeypressMessage &msg);
	void endTurn();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	/**
	 * Go to a town or castle, or to Sosaria with TPLACE_NONE.
	 * Returns false if there is no such place.
	 */
	bool goTo(int place, int x, int y);
	void setMoons(int phase1, int phase2);

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
