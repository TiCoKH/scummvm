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

#ifndef WIZARDRY_VIEWS_H
#define WIZARDRY_VIEWS_H

#include "wizardry/views/gallery.h"
#include "wizardry/views/maze/battle_view.h"
#include "wizardry/views/maze/block_battle_view.h"
#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/views/maze/block_meeting_view.h"
#include "wizardry/views/maze/camp_view.h"
#include "wizardry/views/maze/map_view.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/maze/rewards_view.h"
#include "wizardry/views/maze/werdna_battle_view.h"
#include "wizardry/views/maze/werdna_maze_view.h"
#include "wizardry/views/saga_museum.h"
#include "wizardry/views/saga_title.h"
#include "wizardry/views/title.h"
#include "wizardry/views/werdna_start.h"
#include "wizardry/views/town/castle.h"
#include "wizardry/views/town/edge.h"
#include "wizardry/views/town/equip.h"
#include "wizardry/views/town/inn.h"
#include "wizardry/views/town/sheet.h"
#include "wizardry/views/town/shop.h"
#include "wizardry/views/town/spell_books.h"
#include "wizardry/views/town/temple.h"
#include "wizardry/views/town/training.h"
#include "wizardry/views/town/utilities.h"
#include "wizardry/views/town/tavern.h"

namespace Wizardry {

struct Views {
	Title _title;
	SagaTitle _sagaTitle;
	SagaMuseum _sagaMuseum;
	WerdnaStart _werdnaStart;
	Gallery _gallery;
	Town::Castle _townCastle;
	Town::Tavern _townTavern;
	Town::InnView _townInn;
	Town::TempleView _townTemple;
	Town::ShopView _townShop;
	Town::Edge _townEdge;
	Town::TrainingView _townTraining;
	Town::Utilities _townUtilities;
	Town::SheetView _townSheet;
	Town::SpellBooks _townSpellBooks;
	Town::EquipView _townEquip;
	InMaze::MazeView _maze;
	InMaze::WerdnaMazeView _werdnaMaze;
	InMaze::BlockMazeView _blockMaze;
	InMaze::BattleView _battle;
	InMaze::WerdnaBattleView _werdnaBattle;
	InMaze::BlockBattleView _blockBattle;
	InMaze::BlockMeetingView _blockMeeting;
	InMaze::BlockEndingView _blockEnding;
	InMaze::RewardsView _rewards;
	InMaze::CampView _camp;
	InMaze::MapView _map;
};

} // namespace Wizardry

#endif
