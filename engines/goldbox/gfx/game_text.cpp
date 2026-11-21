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
 */

#include "goldbox/gfx/game_text.h"

#include "goldbox/data/player_character.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/surface.h"

namespace Goldbox {

namespace {

static const int kTextColor = 10;
static const int kDisabledNameColor = 0x0C; // Amiga: 0x18
static const int kEnemyNameColor    = 0x0E; // Amiga: 0x12
static const int kPartyNameColor    = 0x0B; // Amiga: 0x1C

} // namespace

GameText::GameText(Engine *engine) : _engine(engine), _characterName(),
		_characterNameColor(kPartyNameColor),
		_pageStart(0), _renderPos(0), _startX(1), _startY(17),
		_endX(38), _endY(22), _nameX(1), _nameY(17), _cursorX(1), _cursorY(17),
		_textColor(kTextColor), _backgroundColor(0),
		_combat(false), _waitingForKey(false), _active(false) {
}

bool GameText::isWordBreak(char c) {
	return c == ' ' || c == '-' || c == '.' || c == ',' || c == '?'
		|| c == '!' || c == ':' || c == ';';
}

uint GameText::wordEnd(const Common::String &text, uint start, uint limit) {
	uint end = start;
	while (end < limit && text[end] != '\n' && !isWordBreak(text[end]))
		++end;
	if (end < limit && text[end] != '\n')
		++end;
	return end;
}

uint GameText::nextWordEnd(uint start, uint limit) const {
	if (!_wide)
		return wordEnd(_text, start, limit);

	// Japanese: each full-width character on its own.
	if (Surface::isSjisLead((uint8)_text[start]))
		return MIN(start + 2, limit);
	return start + 1;
}

bool GameText::hangs(uint start) const {
	// FUN_1394_05eb: 、。，．」』） stay at the end of the line.
	if (!_wide || start + 1 >= _text.size())
		return false;
	const uint16 code = (uint16)(((uint8)_text[start] << 8) | (uint8)_text[start + 1]);
	return code == 0x8141 || code == 0x8142 || code == 0x8143 || code == 0x8144
		|| code == 0x8176 || code == 0x8178 || code == 0x816A;
}

Common::String GameText::displayText(const Common::String &text) const {
	return _wide && _engine ? _engine->getGfx().toFullWidth(text) : text;
}

void GameText::drawCharacterName(Surface &surface) const {
	if (_characterName.empty())
		return;

	surface.writeStringC(_nameX, _nameY, _characterNameColor,
			_characterName);
}

void GameText::drawRange(Surface &surface) const {
	uint cursorX = lineStart();
	uint cursorY = _startY;
	uint pos = _pageStart;
	while (pos < _renderPos && cursorY <= _endY) {
		if (_text[pos] == '\n') {
			++pos;
			++cursorY;
			cursorX = lineStart();
			continue;
		}
		const uint wordStart = pos;
		pos = nextWordEnd(wordStart, _renderPos);
		const uint wordLength = wordCells(wordStart, pos);
		if (cursorX != lineStart() && cursorX + wordLength > lineEnd()
				&& !hangs(wordStart)) {
			++cursorY;
			cursorX = lineStart();
		}
		if (cursorY > _endY)
			break;
		if (_wide) {
			// One full-width character a cell.
			const uint8 c = (uint8)_text[wordStart];
			if (Surface::isSjisLead(c) && wordStart + 1 < pos)
				surface.writeSjisChar(cursorX, cursorY, _textColor,
					(uint16)((c << 8) | (uint8)_text[wordStart + 1]));
			++cursorX;
			continue;
		}
		for (uint i = wordStart; i < pos; ++i) {
			if (_text[i] == ' ' && cursorX > _endX)
				continue;
			surface.writeCharC(cursorX++, cursorY, _textColor, _text[i]);
		}
	}
}

bool GameText::advanceWord() {
	if (!_active || _waitingForKey || _renderPos >= _text.size())
		return false;

	// A line break starts the next word on a new line.
	if (_text[_renderPos] == '\n') {
		++_renderPos;
		++_cursorY;
		_cursorX = lineStart();
		return true;
	}

	const uint wordStart = _renderPos;
	const uint wordEndPos = nextWordEnd(wordStart, _text.size());
	const uint wordLength = wordCells(wordStart, wordEndPos);
	if (_cursorX != lineStart() && _cursorX + wordLength > lineEnd()
			&& !hangs(wordStart)) {
		++_cursorY;
		_cursorX = lineStart();
	}
	if (_cursorY > _endY) {
		_waitingForKey = true;
		return false;
	}

	_renderPos = wordEndPos;
	_cursorX += wordLength;
	return true;
}

void GameText::showMessage(Data::PlayerCharacter *character,
		const Common::String &message, uint8 line, bool withDelay) {
	showMessage(character, message, line,
			_engine && _engine->getGameState() == GS_COMBAT
				? COMBAT_MESSAGE : INGAME_MESSAGE, withDelay);
}

void GameText::showMessage(Data::PlayerCharacter *character,
		const Common::String &message, uint8 line, MessageArea area,
		bool withDelay) {
	_characterName.clear();
	_characterNameColor = kPartyNameColor;
	if (character) {
		_characterName = character->name;
		if (!character->enabled)
			_characterNameColor = kDisabledNameColor;
		else if (character->combatSide == Data::CS_ENEMY)
			_characterNameColor = kEnemyNameColor;
	}
	_wide = Surface::isSjisText(message);
	_text = displayText(message);
	_pageStart = 0;
	_renderPos = 0;
	_combat = area == COMBAT_MESSAGE;
	_startX = _combat ? 23 : 1;
	// PrintNameString: the text starts on the row below the name.
	_startY = line + 1;
	_nameX = _combat ? 23 : 1;
	_nameY = line;
	_endX = 38;
	_endY = _combat ? 21 : 22;
	_cursorX = lineStart();
	_cursorY = _startY;
	_textColor = _combat ? 28 : kTextColor;
	_backgroundColor = _combat ? 8 : 0;
	_waitingForKey = false;
	_active = true;
	(void)withDelay;
}

void GameText::printText(const Common::String &text, bool clearBox) {
	setText(text, clearBox);
}

void GameText::setText(const Common::String &text, bool clearBox) {
	if (clearBox || !_active) {
		_characterName.clear();
		_characterNameColor = kPartyNameColor;
		_wide = Surface::isSjisText(text);
		_text = displayText(text);
		_pageStart = 0;
		_renderPos = 0;
		_startX = 1;
		_startY = 17;
		_endX = 38;
		_endY = 22;
		_nameX = 1;
		_nameY = 17;
		_cursorX = lineStart();
		_cursorY = _startY;
		_textColor = kTextColor;
		_backgroundColor = 0;
		_combat = false;
		_waitingForKey = false;
		_active = true;
		return;
	}

	if (_waitingForKey) {
		_pageStart = _renderPos;
		_cursorX = lineStart();
		_cursorY = _startY;
		_waitingForKey = false;
	}
	if (!_wide && Surface::isSjisText(text)) {
		// What is shown so far becomes full width too.
		_wide = true;
		_text = displayText(_text);
	}
	_text += displayText(text);
}

bool GameText::advance() {
	return advanceWord();
}

bool GameText::nextPage() {
	if (!_waitingForKey)
		return false;
	_pageStart = _renderPos;
	_cursorX = lineStart();
	_cursorY = _startY;
	_waitingForKey = false;
	return true;
}

void GameText::draw(Surface &surface) const {
	if (!_active)
		return;
	if (_combat)
		surface.clearBox(_nameX, _nameY, _endX, _endY, _backgroundColor);
	else
		surface.clearBox(_startX, MIN(_nameY, _startY), _endX, _endY,
			_backgroundColor);
	drawCharacterName(surface);
	drawRange(surface);
}

void GameText::clearMessageArea() {
	_active = false;
	_waitingForKey = false;
	_characterName.clear();
	_text.clear();
	_pageStart = 0;
	_renderPos = 0;
}

} // namespace Goldbox
