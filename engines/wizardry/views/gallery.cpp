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

#include "wizardry/views/gallery.h"
#include "common/file.h"
#include "wizardry/game/character.h"
#include "wizardry/game/party.h"
#include "wizardry/game/spells.h"
#include "wizardry/ui/data_pages.h"
#include "wizardry/views/maze/map_view.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

void Gallery::drawTiles(TextWindow &window) {
	const Common::String footer = _page == kPageMaze ? "ARROWS MOVE  PGUP/PGDN LEVEL  TAB  ESC" :
		_page == kPageRecords ? "ARROWS MOVE  PGUP/PGDN TYPE  TAB  ESC" : "ARROWS:CHANGE  TAB:PAGE  ESC:QUIT";
	_G(tiles).clear();
	window.clear();

	switch (_page) {
	case kPageCharset:
		drawCharset(window);
		break;
	case kPageMessages:
		drawMessages(window);
		break;
	case kPageItems:
		DataPages::drawItem(window, _G(messages), _G(items), _item);
		break;
	case kPageMonsters:
		DataPages::drawMonster(window, _G(messages), _G(monsters), _monster);
		break;
	case kPageRewards:
		DataPages::drawReward(window, _G(messages), _G(rewards), _reward);
		break;
	case kPageCharacters:
		if (g_engine->getGameType() == kWizardry5) {
			const uint count = characterCount();
			DataPages::drawCharacterWizardry5(window, _G(messages), _G(items),
				_character < count ? players().data() + _character * Character::kRecordSizeWizardry5 : nullptr,
				_character, count);
			break;
		}
		// The picture ends where ESC:QUIT does
		DataPages::drawCharacter(window, _G(messages), _G(items), _G(scenario), _G(pictures), _character,
			(window.width() - (int)footer.size()) / 2 + (int)footer.size());
		break;
	case kPagePeople:
		_personLines = DataPages::drawPerson(window, _G(messages), _G(scenario), _person, _personFirst);
		break;
	case kPageSpells:
		DataPages::drawSpells(window, _G(messages), _firstSpell);
		break;
	case kPageMaze:
		drawMaze(window);
		break;
	case kPageRecords:
		_recordPage = DataPages::recordBytesPerPage(window);
		DataPages::drawRecord(window, _G(messages), _G(scenario), (RecordType)_recordType, _record, _recordFirst);
		break;
	default:
		drawPictures(window);
		break;
	}

	window.printCentered(window.height() - 1, footer);
}

const Common::Array<MazeLevel> &Gallery::levels() {
	// The levels of a game being played, else as the scenario has them
	if (!_G(mazeLevels).empty())
		return _G(mazeLevels);

	if (_levels.empty() && g_engine->hasScenarioData()) {
		for (int n = 1; n <= 64; ++n) {
			MazeLevel one;
			if (!one.load(_G(scenario), n))
				break;
			_levels.push_back(one);
		}
	}
	return _levels;
}

const Common::Array<BlockMaze> &Gallery::blockLevels() {
	if (_blockLevels.empty() && g_engine->getGameType() == kWizardry5) {
		for (int n = 1; n <= 64; ++n) {
			BlockMaze one;
			if (!one.load(_G(scenario), n))
				break;
			_blockLevels.push_back(one);
		}
	}
	return _blockLevels;
}

uint Gallery::levelCount() {
	return g_engine->getGameType() == kWizardry5 ? blockLevels().size() : levels().size();
}

const Common::Array<byte> &Gallery::players() {
	if (!_playersRead && g_engine->getGameType() == kWizardry5) {
		_playersRead = true;
		Common::File f;
		if (f.open(Common::Path(kPlayerFileWizardry5)) && f.size() > 0) {
			_players.resize(f.size());
			if (f.read(_players.data(), f.size()) != (uint32)f.size())
				_players.clear();
		}
	}
	return _players;
}

uint Gallery::characterCount() {
	if (g_engine->getGameType() != kWizardry5)
		return DataPages::characterCount(_G(scenario));
	// The table of contents counts the records; the file holds them one after another
	return MIN<uint>(_G(scenario).type(kRecordCharacter).count,
		players().size() / Character::kRecordSizeWizardry5);
}

void Gallery::drawMaze(TextWindow &window) {
	const Common::Array<BlockMaze> &blocks = blockLevels();
	if (!blocks.empty()) {
		_mazeLevel = CLIP<int>(_mazeLevel, 1, blocks.size());
		const BlockMaze &level = blocks[_mazeLevel - 1];
		// A new level puts the cursor inside its first block
		if (_blockLevelPlaced != _mazeLevel) {
			_blockLevelPlaced = _mazeLevel;
			_mazeX = level.blockX(0) + BlockMaze::kBlockSize / 2;
			_mazeY = level.blockY(0) + BlockMaze::kBlockSize / 2;
		}
		MazeState party;
		party.level = _mazeLevel;
		party.x = _mazeX;
		party.y = _mazeY;
		party.facing = _mazeFacing;
		InMaze::MapView::drawBlockMap(window, level, _mazeLevel, party, 0);
		return;
	}

	const Common::Array<MazeLevel> &all = levels();
	if (all.empty()) {
		window.printCentered(1, "NO MAZE IN THIS SCENARIO");
		return;
	}
	_mazeLevel = CLIP<int>(_mazeLevel, 1, all.size());

	MazeState party;
	party.level = _mazeLevel;
	party.x = _mazeX;
	party.y = _mazeY;
	party.facing = _mazeFacing;
	InMaze::MapView::drawMap(window, all[_mazeLevel - 1], _mazeLevel, nullptr, party, 0);
}

bool Gallery::pageShown(int page) {
	switch (page) {
	case kPageCharacters:
		// Only Wizardry IV and V have characters to show
		return characterCount() > 0;
	case kPagePeople:
		return _G(scenario).type(kRecordPerson).count > 0;
	case kPageRecords:
		// Only Wizardry V's file has the ninth type
		return _G(scenario).type(kRecordMazeExtra).count > 0;
	default:
		return true;
	}
}

uint Gallery::step(uint value, int by, uint count) {
	if (!count)
		return 0;
	return (uint)(((int)value + by % (int)count + (int)count) % (int)count);
}

void Gallery::drawPictures(TextWindow &window) {
	const PictureFile &pictures = _G(pictures);
	if (!pictures.size()) {
		window.printCentered(1, "THIS GRAPHICS SET HAS NO PICTURES");
		return;
	}

	window.printCentered(0, Common::String::format("PICTURE %u OF %u", _picture, pictures.size()));

	TileImage image;
	if (pictures.load(_picture, image))
		window.showImage(image, (window.width() - image.cols) / 2, 2);
}

void Gallery::drawCharset(TextWindow &window) {
	const uint count = _G(renderer).charset().size();
	window.printCentered(0, Common::String::format("CHARACTER SET: %u GLYPHS", count));

	// 32 to a row. Glyphs 0 and 32 always show blank.
	for (uint glyph = 0; glyph < count; ++glyph) {
		window.MVCURSOR(3 + glyph % 32, 2 + glyph / 32);
		window.PRINTCHR(glyph);
	}
}

void Gallery::drawMessages(TextWindow &window) {
	const MessageFile &messages = _G(messages);
	window.printCentered(0, Common::String::format("MESSAGES: %u", messages.size()));

	for (int line = 0; line < window.height() - 4; ++line) {
		const uint index = _firstMessage + line;
		if (index >= messages.size())
			break;

		const MessageFile::Entry &e = messages.entry(index);
		window.PRINTSTR(0, 2 + line, Common::String::format("%5u ", e.id));
		window.PRINTSTR(e.text);
	}
}

bool Gallery::msgKeypress(const KeypressMessage &msg) {
	const uint pictures = _G(pictures).size();
	const uint messages = _G(messages).size();
	const uint lines = getTileBounds().height() - 6;

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		close();
		return true;

	case Common::KEYCODE_TAB:
		do {
			_page = (_page + 1) % kPageCount;
		} while (!pageShown(_page));
		break;

	case Common::KEYCODE_PAGEUP:
	case Common::KEYCODE_PAGEDOWN:
		if (_page == kPageRecords) {
			_recordType = step(_recordType, msg.keycode == Common::KEYCODE_PAGEUP ? -1 : 1, kRecordTypeCount);
			_record = 0;
			_recordFirst = 0;
			break;
		}
		if (_page != kPageMaze || !levelCount())
			return true;
		_mazeLevel = 1 + step(_mazeLevel - 1, msg.keycode == Common::KEYCODE_PAGEUP ? -1 : 1, levelCount());
		break;

	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_UP:
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_DOWN:
		if (_page >= kPageItems) {
			const bool back = msg.keycode == Common::KEYCODE_LEFT || msg.keycode == Common::KEYCODE_UP;
			const bool vertical = msg.keycode == Common::KEYCODE_UP || msg.keycode == Common::KEYCODE_DOWN;
			const int by = (back ? -1 : 1) * (vertical ? 10 : 1);

			switch (_page) {
			case kPageItems:
				_item = step(_item, by, _G(items).size());
				break;
			case kPageMonsters:
				_monster = step(_monster, by, _G(monsters).size());
				break;
			case kPageRewards:
				_reward = step(_reward, by, _G(rewards).size());
				break;
			case kPageCharacters:
				_character = step(_character, by, characterCount());
				break;
			case kPagePeople:
				// Left and right change the person, up and down scroll
				if (!vertical) {
					_person = step(_person, by, _G(scenario).type(kRecordPerson).count);
					_personFirst = 0;
				} else if (back) {
					_personFirst = (_personFirst > 10) ? _personFirst - 10 : 0;
				} else if (_personFirst + 10 < _personLines) {
					_personFirst += 10;
				}
				break;
			case kPageSpells: {
				const int perPage = (getTileBounds().height() - 2 - 3) * 2;
				_firstSpell = back ? MAX(1, _firstSpell - perPage) :
					(_firstSpell + perPage <= kSpellCount ? _firstSpell + perPage : _firstSpell);
				break;
			}
			case kPageRecords: {
				// Left and right change the record, up and down scroll it
				const ScenarioFile::Type &type = _G(scenario).type((RecordType)_recordType);
				if (!vertical) {
					_record = step(_record, by, type.count);
					_recordFirst = 0;
				} else if (back) {
					_recordFirst = (_recordFirst > _recordPage) ? _recordFirst - _recordPage : 0;
				} else if (_recordFirst + _recordPage < type.recordSize) {
					_recordFirst += _recordPage;
				}
				break;
			}
			case kPageMaze:
				// North is up on the map; the party faces the way it moved
				_mazeFacing = vertical ? (back ? kNorth : kSouth) : (back ? kWest : kEast);
				// Wizardry V's coordinates are a byte each
				if (vertical)
					_mazeY = step(_mazeY, back ? 1 : -1, blockLevels().empty() ? MazeLevel::kSize : 256);
				else
					_mazeX = step(_mazeX, back ? -1 : 1, blockLevels().empty() ? MazeLevel::kSize : 256);
				break;
			default:
				break;
			}
			break;
		}

		if (msg.keycode == Common::KEYCODE_RIGHT || msg.keycode == Common::KEYCODE_DOWN) {
			if (_page == kPagePictures && pictures)
				_picture = (_picture < pictures) ? _picture + 1 : 1;
			else if (_page == kPageMessages && _firstMessage + lines < messages)
				_firstMessage += lines;
			break;
		}
		if (_page == kPagePictures && pictures)
			_picture = (_picture > 1) ? _picture - 1 : pictures;
		else if (_page == kPageMessages)
			_firstMessage = (_firstMessage >= lines) ? _firstMessage - lines : 0;
		break;

	default:
		return true;
	}

	redraw();
	return true;
}

} // End of namespace Wizardry
