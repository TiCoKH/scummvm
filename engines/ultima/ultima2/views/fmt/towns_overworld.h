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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "ultima/ultima2/data/towns_map.h"
#include "ultima/ultima2/data/towns_roster.h"
#include "ultima/ultima2/gfx/fmt/towns_tiles.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/** The worlds of the FM Towns version */
class TownsOverworld : public TownsGameView {
private:
	enum ValuePage {
		kPageAttributes = 0,
		kPageCommands = 1,
		kPageMagic = 2,
		kPageCount = 3
	};

	static const int kViewTiles = 11;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	Data::TownsMap _map;
	Gfx::TownsTiles _tiles;
	Common::Array<byte> _viewPixels;
	bool _isActive = false;
	bool _askExit = false;		// Asks if the game should end
	int _valuePage = kPageAttributes;
	uint32 _nextFrameTime = 0;
	uint _frame = 0;

	Shared::TextBox *_statusBox = nullptr;
	Shared::TextBox *_valueBox = nullptr;
	Shared::TextBox *_messageBox = nullptr;

	Data::TownsCharacter &player() const;

	void drawLabels();
	void drawStatus();
	void drawPlayerImage();
	/** Show the attributes or a list of the commands or spells */
	void openValuePage(int page);
	void drawValues();
	void drawPosition();
	void drawMap();
	void animate();

	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();
	void move(int deltaX, int deltaY, const char *directionKey);
	void saveAndQuit();
	void handleExitKey(const Graphics::Views::KeypressMessage &msg);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	/** Put the player somewhere else. Returns false if there is no such place. */
	bool goTo(const Data::TownsPosition &position);
	Data::TownsPosition position() const;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima2
} // namespace Ultima

#endif
