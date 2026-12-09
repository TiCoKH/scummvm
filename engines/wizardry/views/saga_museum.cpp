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

#include "wizardry/views/saga_museum.h"
#include "common/hashmap.h"
#include "common/system.h"
#include "common/util.h"
#include "graphics/paletteman.h"
#include "graphics/screen.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

namespace {

enum {
	kMsgMonsterName = 29506,
	kMsgDefeated = 29509,
	kMsgKindsMet = 29511,      // "^ kinds met"
	kMsgKindsLeft = 29513,     // "^ kinds left"
	kMsgKnown = 29520,         // the name when recognised
	kMsgUnknown = 29521,
	kMsgMonsterClass = 29522,
	kMsgHitPoints = 29523,
	kMsgArmorClass = 29524,
	kMsgGroupSize = 29525,
	kMsgRegeneration = 29529,
	kMsgDrain = 29530,
	kMsgResistance = 29531,
	kMsgBreath = 29533,
	kMsgDamage = 29534,
	kMsgAttacks = 29535,
	kMsgAbilities = 29536,
	kMsgExperience = 29537,
	kMsgMageLevel = 29538,
	kMsgPriestLevel = 29539,
	kMsgItemName = 29550,
	kMsgItemKind = 29551,
	kMsgPrice = 29552,
	kMsgFound = 29553,
	kMsgKindsFound = 29555,    // "^ kinds found"
	kMsgItemKindLabel = 29557,
	kMsgAlignment = 29558,
	kMsgCurse = 29559,
	kMsgPriceLabel = 29560,
	kMsgClasses = 29561,
	kMsgHitMod = 29562,
	kMsgItemDamage = 29563,
	kMsgSwings = 29564,
	kMsgArmorMod = 29565,
	kMsgHealing = 29566,
	kMsgCritical = 29567,
	kMsgUse = 29568,
	kMsgSpecial = 29569,
	kMsgBreaks = 29570,
	kMsgSlays = 29571,
	kMsgProtects = 29572,
	kMsgBecomes = 29573,       // "→#(^%)"
	kMsgResists = 29574,
	kMsgNoClass = 29575,
	kMsgSpellName = 5000,
	kMsgVersus = 32000,        // the kinds of monster, also the monster classes
	kMsgElement = 32020,       // "none", then the elements
	kMsgAbility = 32030,
	kMsgItemKinds = 32040,
	kMsgAlignments = 32050,
	kMsgNo = 32055,
	kMsgYes = 32056,
	kMsgClassNames = 32120,
	kMsgMonsterText = 45000,   // five lines for each monster
	kMsgPowers = 46100,
	kMsgTilde = 50140,

	kMonsterTextLines = 5,
	kMonsterKinds = 14,
	kMaxShown = 9999,
	kSecondColumn = 14,   // two columns left of the picture
	kPictureTiles = 9      // 108 pixels
};

const Common::String &msg(uint id) {
	return _G(messages).get(id);
}

/** A message with its first ^ (or another mark) replaced */
Common::String fill(const Common::String &text, const Common::String &value, char mark = '^') {
	for (uint i = 0; i < text.size(); ++i) {
		if (_G(tiles).isLeadByte((byte)text[i])) {
			++i;
		} else if (text[i] == mark) {
			return Common::String(text.c_str(), i) + value + Common::String(text.c_str() + i + 1);
		}
	}
	return text;
}

Common::String number(int64 value) {
	return Common::String::format("%d", (int)MIN<int64>(value, 999999999));
}

int diceLow(const Dice3 &d) {
	return d.count > 0 ? d.bonus + d.count : d.bonus;
}

int diceHigh(const Dice3 &d) {
	return d.count > 0 ? d.bonus + d.count * d.sides : d.bonus;
}

Common::String range(int low, int high) {
	return number(low) + msg(kMsgTilde) + number(high);
}

/** Prints the names of the set bits after the cursor, wrapping to @p indent before @p limit */
void printBits(TextWindow &window, uint bits, uint first, uint last, uint message, int indent, int limit) {
	bool any = false;
	for (uint bit = first; bit <= last; ++bit) {
		if (!((bits >> bit) & 1))
			continue;
		const Common::String &name = msg(message + bit);
		const int width = _G(tiles).textWidth(name) + (any ? 1 : 0);
		if (window.cursorX() + width > limit + 1)
			window.MVCURSOR(indent, window.cursorY() + 1);
		else if (any)
			window.PRINTSTR(" ");
		window.PRINTSTR(name);
		any = true;
	}
	if (!any)
		window.PRINTSTR(msg(kMsgNo));
}

} // End of anonymous namespace

SagaMuseum::SagaMuseum() : TileView("Saga.Museum", true) {
}

void SagaMuseum::collect() {
	const Museum &museum = _museum;
	_ids.clear();
	if (_items) {
		// Item 0 is the empty hand
		for (uint id = 1; id < museum.itemKinds() && id < _G(items).size(); ++id) {
			if (museum.itemCount(id))
				_ids.push_back(id);
		}
	} else {
		for (uint id = 0; id < museum.monsterKinds() && id < _G(monsters).size(); ++id) {
			if (museum.monsterCount(id))
				_ids.push_back(id);
		}
	}
	_selected = _first = 0;
	_page = false;
}

bool SagaMuseum::msgGame(const GameMessage &msg) {
	if (msg._name != "MUSEUM")
		return false;

	_museum = _G(party).museum();
	if (msg._stringValue == "SAVED")
		g_engine->readSavedMuseum(_museum);
	_startWithItems = msg._value == 1;
	addView();
	return true;
}

bool SagaMuseum::msgFocus(const FocusMessage &msg) {
	_items = _startWithItems;
	_pictureOf = -1;
	collect();
	return TileView::msgFocus(msg);
}

bool SagaMuseum::msgUnfocus(const UnfocusMessage &msg) {
	// The picture lies over tiles that may not change
	_G(tiles).markAllDirty();
	return TileView::msgUnfocus(msg);
}

void SagaMuseum::drawTiles(TextWindow &window) {
	_G(tiles).clear();
	_G(tiles).markAllDirty();
	window.clear();
	if (_page)
		loadPicture();
	if (!_page)
		drawList(window);
	else if (_items)
		drawItem(window, _ids[_selected]);
	else
		drawMonster(window, _ids[_selected]);
}

void SagaMuseum::drawList(TextWindow &window) {
	const Museum &museum = _museum;
	if (_items) {
		window.PRINTSTR(1, 0, msg(kMsgItemName));
		window.PRINTSTR(18, 0, msg(kMsgItemKind));
		window.PRINTSTR(27, 0, msg(kMsgPrice));
		window.PRINTSTR(33, 0, msg(kMsgFound));
	} else {
		window.PRINTSTR(1, 0, msg(kMsgMonsterName));
		window.PRINTSTR(33, 0, msg(kMsgDefeated));
	}

	for (uint row = 0; row < kListRows && _first + row < _ids.size(); ++row) {
		const uint index = _first + row;
		const uint id = _ids[index];
		const int y = 2 + row;
		if (index == _selected)
			window.PRINTSTR(0, y, ">");
		if (_items) {
			const Item &item = _G(items)[id];
			window.PRINTSTR(1, y, msg(ItemList::nameMessage(id, true)));
			window.PRINTSTR(18, y, msg(kMsgItemKinds + item.kind));
			window.MVCURSOR(26, y);
			window.printInt((int)MIN<int64>(item.price, 9999999), 7);
			window.MVCURSOR(34, y);
			window.printInt(museum.itemCount(id), 4);
		} else {
			window.PRINTSTR(1, y, msg(MonsterList::nameMessage(id, true, false)));
			window.MVCURSOR(34, y);
			window.printInt(museum.monsterCount(id) % (kMaxShown + 1), 4);
		}
	}

	const uint kinds = _items ? _G(items).size() - 1 : _G(monsters).size();
	const int y = 2 + kListRows + 1;
	window.PRINTSTR(1, y, fill(msg(_items ? kMsgKindsFound : kMsgKindsMet), number(_ids.size())));
	window.PRINTSTR(20, y, fill(msg(kMsgKindsLeft), number(kinds - MIN<uint>(kinds, _ids.size()))));
}

void SagaMuseum::drawMonster(TextWindow &window, uint id) {
	const Monster &m = _G(monsters)[id];
	const int right = kSecondColumn;

	window.PRINTSTR(0, 0, msg(kMsgKnown) + msg(MonsterList::nameMessage(id, true, false)));
	window.PRINTSTR(0, 1, msg(kMsgUnknown) + msg(MonsterList::nameMessage(id, false, false)));

	window.PRINTSTR(0, 3, msg(kMsgMonsterClass) + msg(kMsgVersus + m.monsterClass));
	window.PRINTSTR(right, 3, fill(msg(kMsgHitPoints), range(diceLow(m.hitDice), diceHigh(m.hitDice))));
	window.PRINTSTR(0, 4, fill(msg(kMsgArmorClass), number(m.armorClass)));
	// The original shows at most 5 to 9
	window.PRINTSTR(right, 4, fill(msg(kMsgGroupSize),
		range(MIN(diceLow(m.groupSize), 5), MIN(diceHigh(m.groupSize), 9))));
	window.PRINTSTR(0, 5, fill(msg(kMsgRegeneration), number(m.regeneration)));
	window.PRINTSTR(right, 5, fill(msg(kMsgDrain), number(m.levelDrain)));
	window.PRINTSTR(0, 6, fill(msg(kMsgResistance), number(m.magicResistance)));
	window.PRINTSTR(right, 6, msg(kMsgBreath) + msg(kMsgElement + m.breathType));

	// The weakest blow and all of them at their hardest
	int low = 0, high = 0;
	const int attacks = MIN<int>(m.attackCount, Monster::kAttackSlots);
	for (int i = 0; i < attacks; ++i) {
		low = (i == 0) ? diceLow(m.attackDamage[i]) : MIN(low, diceLow(m.attackDamage[i]));
		high += diceHigh(m.attackDamage[i]);
	}
	window.PRINTSTR(0, 7, fill(msg(kMsgAttacks), number(m.attackCount)));
	window.PRINTSTR(right, 7, fill(msg(kMsgDamage), range(low, high)));
	window.PRINTSTR(0, 8, fill(msg(kMsgMageLevel), number(m.mageSpellLevel)) +
		fill(msg(kMsgPriestLevel), number(m.priestSpellLevel)));
	window.PRINTSTR(0, 9, msg(kMsgExperience) + number(m.experience()));

	window.PRINTSTR(0, 10, msg(kMsgAbilities));
	printBits(window, m.flags, 0, 6, kMsgAbility, 2, kPictureCol - 1);

	// Below the picture
	int y = MAX(window.cursorY() + 2, kPictureRow + kPictureTiles + 1);
	for (uint i = 0; i < kMonsterTextLines; ++i) {
		const Common::String &line = msg(kMsgMonsterText + id * kMonsterTextLines + i);
		if (line.empty())
			break;
		window.PRINTSTR(0, y++, line);
	}
}

void SagaMuseum::drawItem(TextWindow &window, uint id) {
	const Item &item = _G(items)[id];
	const int right = kSecondColumn;

	window.PRINTSTR(0, 0, msg(kMsgKnown) + msg(ItemList::nameMessage(id, true)));
	window.PRINTSTR(0, 1, msg(kMsgUnknown) + msg(ItemList::nameMessage(id, false)));

	window.PRINTSTR(0, 3, msg(kMsgItemKindLabel) + msg(kMsgItemKinds + item.kind));
	window.PRINTSTR(right, 3, msg(kMsgAlignment) + msg(kMsgAlignments + item.alignment));
	window.PRINTSTR(0, 4, msg(kMsgCurse) + msg(item.cursed ? kMsgYes : kMsgNo));
	window.PRINTSTR(right, 4, fill(msg(kMsgPriceLabel), number(item.price) + "GP"));
	window.PRINTSTR(0, 5, fill(msg(kMsgHitMod), number(item.hitMod)));
	window.PRINTSTR(right, 5, fill(msg(kMsgItemDamage), range(diceLow(item.damage), diceHigh(item.damage))));
	window.PRINTSTR(0, 6, fill(msg(kMsgSwings), number(item.swings)));
	window.PRINTSTR(right, 6, fill(msg(kMsgArmorMod), number(-item.armorMod)));
	window.PRINTSTR(0, 7, fill(msg(kMsgHealing), number(item.healPoints)));
	window.PRINTSTR(0, 8, fill(msg(kMsgCritical), msg(item.criticalHits ? kMsgYes : kMsgNo)));

	// Special items are not equipped
	window.PRINTSTR(0, 9, msg(kMsgClasses));
	if (item.kind == 5 || !(item.classUse & 0xff))
		window.PRINTSTR(msg(kMsgNoClass));
	else
		printBits(window, item.classUse, 0, 7, kMsgClassNames, 2, kPictureCol - 1);

	// What using or invoking it does, and what it may turn into then
	Common::String becomes;
	if (item.changeChance > 0) {
		const Common::String into = item.changeTo > 0 ? msg(ItemList::nameMessage(item.changeTo, true)) :
			msg(kMsgBreaks);
		becomes = fill(fill(msg(kMsgBecomes), into, '#'), number(item.changeChance));
	}
	Common::String spell = item.spellPower > 0 ? msg(kMsgSpellName + item.spellPower) : msg(kMsgNo);
	if (spell.hasPrefix("*"))
		spell.deleteChar(0);

	// Below the picture
	int y = MAX(window.cursorY() + 2, kPictureRow + kPictureTiles + 1);
	window.PRINTSTR(0, y, fill(msg(kMsgUse), spell) + (item.spellPower > 0 ? becomes : ""));
	window.PRINTSTR(0, ++y, fill(msg(kMsgSpecial), item.specialPower > 0 ? msg(kMsgPowers + item.specialPower) :
		msg(kMsgNo)) + (item.specialPower > 0 ? becomes : ""));

	const int last = window.width() - 1;
	window.PRINTSTR(0, y + 1, msg(kMsgSlays));
	printBits(window, item.doubleDamageVs, 0, kMonsterKinds - 1, kMsgVersus, 2, last);
	window.PRINTSTR(0, window.cursorY() + 1, msg(kMsgResists));
	printBits(window, item.resist, 1, 6, kMsgElement, 2, last);
	window.PRINTSTR(0, window.cursorY() + 1, msg(kMsgProtects));
	printBits(window, item.protectVs, 0, kMonsterKinds - 1, kMsgVersus, 2, last);
}

void SagaMuseum::loadPicture() {
	const uint id = _ids[_selected];
	const int key = (_items ? 1000 : 0) + id;
	if (key == _pictureOf)
		return;

	_pictureOf = key;
	const int picture = _items ? _G(scenarioFile).itemPicture(id) : _G(scenarioFile).monsterPicture(id);
	_hasPicture = picture >= 0 && g_engine->getReader()->openMuseumPicture(_items, picture, _picture);
}

void SagaMuseum::drawPicture() {
	// Colours 0 and 1 are the tile screen's; each colour of the picture
	// gets one of the others, or the nearest of them when they run out
	enum {
		kFirstColour = 2,
		kColours = 256
	};
	byte palette[kColours * 3];
	uint16 colours[kColours];
	uint used = kFirstColour;
	Common::HashMap<uint16, byte> index;

	Graphics::Screen &screen = *g_events->getScreen();
	const int left = (getTileBounds().left + 1 + kPictureCol) * _G(renderer).tileWidth();
	const int top = (getTileBounds().top + 1 + kPictureRow) * _G(renderer).tileHeight();
	const Common::Rect area(left, top, left + _picture.width(), top + _picture.height());
	if (!Common::Rect(screen.w, screen.h).contains(area))
		return;

	for (uint y = 0; y < _picture.height(); ++y) {
		byte *dst = (byte *)screen.getBasePtr(left, top + y);
		for (uint x = 0; x < _picture.width(); ++x) {
			const uint16 colour = _picture.pixel(x, y) & 0x7fff;
			if (!colour) {
				dst[x] = 0;
				continue;
			}
			if (!index.contains(colour)) {
				if (used < kColours) {
					colours[used] = colour;
					for (int c = 0; c < 3; ++c) {
						const uint v = (colour >> (5 * c)) & 31;
						palette[used * 3 + c] = (v << 3) | (v >> 2);
					}
					index[colour] = used++;
				} else {
					uint best = kFirstColour, bestDistance = 0xffffffff;
					for (uint i = kFirstColour; i < kColours; ++i) {
						uint distance = 0;
						for (int c = 0; c < 3; ++c) {
							const int d = (int)((colour >> (5 * c)) & 31) - (int)((colours[i] >> (5 * c)) & 31);
							distance += d * d;
						}
						if (distance < bestDistance) {
							best = i;
							bestDistance = distance;
						}
					}
					index[colour] = best;
				}
			}
			dst[x] = index[colour];
		}
	}

	if (used > kFirstColour)
		g_system->getPaletteManager()->setPalette(palette + kFirstColour * 3, kFirstColour, used - kFirstColour);
	screen.addDirtyRect(area);
}

void SagaMuseum::draw() {
	TileView::draw();
	if (_page && _hasPicture)
		drawPicture();
}

bool SagaMuseum::msgKeypress(const KeypressMessage &msg) {
	const uint count = _ids.size();

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		if (_page)
			_page = false;
		else
			close();
		break;

	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_SPACE:
		_page = !_page && count > 0;
		break;

	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		if (!_page && _selected > 0)
			--_selected;
		break;

	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		if (!_page && _selected + 1 < count)
			++_selected;
		break;

	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6: {
		const bool back = msg.keycode == Common::KEYCODE_LEFT || msg.keycode == Common::KEYCODE_KP4;
		if (!_page) {
			_items = !_items;
			collect();
		} else if (back && _selected > 0) {
			--_selected;
		} else if (!back && _selected + 1 < count) {
			++_selected;
		}
		break;
	}

	default:
		return true;
	}

	// Keep the one chosen in sight
	if (_selected < _first)
		_first = _selected;
	else if (_selected >= _first + kListRows)
		_first = _selected - kListRows + 1;
	redraw();
	return true;
}

bool SagaMuseum::msgMouseDown(const MouseDownMessage &msg) {
	// A line of the list shows its page; a click on a page goes back
	const int row = msg._pos.y / _G(renderer).tileHeight() - getTileBounds().top - 1 - 2;
	if (_page) {
		_page = false;
	} else if (row >= 0 && row < kListRows && _first + row < _ids.size()) {
		_selected = _first + row;
		_page = true;
	}
	redraw();
	return true;
}

} // End of namespace Wizardry
