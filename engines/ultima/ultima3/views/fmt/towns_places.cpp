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

#include "ultima/ultima3/views/fmt/towns_overworld.h"

#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const int SKILL_DICE = 128;

enum Trap {
	kTrapAcid = 0,
	kTrapPoison = 1,
	kTrapGas = 2,
	kTrapBomb = 3
};

static int getDeltaX(int direction) {
	return (direction == 1) - (direction == 3);
}

static int getDeltaY(int direction) {
	return (direction == 2) - (direction == 0);
}

void TownsOverworld::enter() {
	const int place = isInWorld() ? Data::TownsWorld::findPlace(_x, _y) :
		(int)Data::TPLACE_NONE;

	message("enter.command");
	if (_map.place() == Data::TPLACE_AMBROSIA &&
			_map.getTerrain(_x, _y) == Data::TTILE_SHRINE) {
		message("shrine.question");
		askPlayer(&TownsOverworld::visitShrine, false);
		return;
	}
	if (place == Data::TPLACE_NONE ||
			(place == Data::TPLACE_DAWN && !world()._moons.isDawnVisible())) {
		sound().playEffect(Shared::kEffectWhat);
		message("common.what");
		return;
	}

	const Data::TownsPlace &info = Data::TownsWorld::getPlace(place);
	if (info._kind == Data::TMAP_DUNGEON) {
		if (!enterDungeon(place))
			sound().playEffect(Shared::kEffectFuzz);
		return;
	}
	if (!changePlace(place, info._startX, info._startY)) {
		sound().playEffect(Shared::kEffectFuzz);
		return;
	}
	if (info._kind == Data::TMAP_TOWN && place != Data::TPLACE_CASTLE_OF_BRITISH)
		message("enter.towne");
	message(info._textKey);
}

void TownsOverworld::leavePlace() {
	if (changePlace(Data::TPLACE_NONE, party()._x, party()._y))
		updateSprite();
}

void TownsOverworld::transactBy(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	_actor = index;
	askDirection(&TownsOverworld::transact);
}

void TownsOverworld::transact(int direction) {
	int x = Data::TownsMap::wrap(_x + getDeltaX(direction));
	int y = Data::TownsMap::wrap(_y + getDeltaY(direction));
	const Data::TownsMonster *person = world().findMonster(x, y);

	if (!person) {
		const int tile = getObject(x, y);
		if (tile < Data::TTILE_FIRST_COUNTER || tile > Data::TTILE_LAST_COUNTER) {
			sound().playEffect(Shared::kEffectFuzz);
			message("transact.not_here");
			return;
		}

		x = Data::TownsMap::wrap(x + getDeltaX(direction));
		y = Data::TownsMap::wrap(y + getDeltaY(direction));
		if (getObject(x, y) == Data::TMONSTER_MERCHANT)
			enterShop(Data::TownsWorld::getShop(_y, direction == kWest));
		else
			message("transact.not_there");
		return;
	}

	switch (person->_type) {
	case Data::TMONSTER_SNAKE_1:
	case Data::TMONSTER_SNAKE_2:
	case Data::TMONSTER_CHEST:
	case Data::TMONSTER_SHIP:
		sound().playEffect(Shared::kEffectFuzz);
		message("transact.not_here");
		break;
	case Data::TMONSTER_BRITISH:
		talkToKing();
		break;
	default:
		if (person->_mode == Data::TMODE_COMES)
			message("transact.no_king");
		else
			message(Data::TownsMonsters::getDialogKey(person->_dialog).c_str());
		break;
	}
}

void TownsOverworld::talkToKing() {
	message("transact.king_welcome");
	switch (party().member(_actor).askKing()) {
	case Data::TKING_MORE_EXPERIENCE:
		message("transact.king_more_experience");
		break;
	case Data::TKING_NO_MORE:
		message("transact.king_no_more");
		break;
	case Data::TKING_SEEK_MARK:
		message("transact.king_seek_mark");
		break;
	default:
		message("transact.king_greater");
		sound().playEffect(Shared::kEffectSwell);
		startFlash(kFlashHit);
		break;
	}
}

bool TownsOverworld::takeChest() {
	if (_dungeon.isActive()) {
		if (_dungeon.getCell() != Data::TCELL_CHEST)
			return false;
		_dungeon.setCell(Data::TCELL_FLOOR);
		return true;
	}

	Data::TownsMonster *chest = world().findMonster(_x, _y);
	if (!chest || chest->_type != Data::TMONSTER_CHEST)
		return false;
	chest->_type = Data::TMONSTER_NONE;
	return true;
}

void TownsOverworld::getChest(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	if (!takeChest()) {
		sound().playEffect(Shared::kEffectFuzz);
		message("chest.not_here");
		return;
	}

	if (getRandomNumber(9) >= 5)
		springTrap(index);
	openChest(index);
	updateSprite();
}

void TownsOverworld::springTrap(int index) {
	static const char *const KEYS[] = {
		"chest.trap_acid", "chest.trap_poison", "chest.trap_gas", "chest.trap_bomb"
	};
	const int trap = getRandomNumber(255) & getRandomNumber(255) & 3;
	Data::TownsCharacter &c = party().member(index);

	message(KEYS[trap]);
	if (trap == kTrapAcid || trap == kTrapPoison)
		sound().playEffect(Shared::kEffectHit);
	if (evadeTrap(index))
		return;

	switch (trap) {
	case kTrapAcid:
		c.damage(getRandomNumber(255) & 0x37);
		drawPlayer(index);
		flashPlayer(index);
		break;
	case kTrapPoison:
		c._status = Data::TSTATUS_POISONED;
		drawPlayer(index);
		flashPlayer(index);
		break;
	case kTrapGas:
		for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
			if (!party().member(i).isAlive())
				continue;
			sound().playEffect(Shared::kEffectHit);
			party().member(i)._status = Data::TSTATUS_POISONED;
			drawPlayer(i);
			flashPlayer(i);
		}
		break;
	default:
		bombParty();
		break;
	}
}

bool TownsOverworld::checkSkill(int index) {
	return party().member(index).getSkill() >= getRandomNumber(SKILL_DICE);
}

bool TownsOverworld::evadeTrap(int index) {
	if (!checkSkill(index))
		return false;
	message("chest.trap_evaded");
	return true;
}

void TownsOverworld::stealChest(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsMonster *chest = world().findMonster(_x, _y);
	if (!chest || chest->_type != Data::TMONSTER_CHEST) {
		sound().playEffect(Shared::kEffectWhat);
		message("common.what");
	} else if (checkSkill(index)) {
		chest->_type = Data::TMONSTER_NONE;
		openChest(index);
	} else if (getRandomNumber(15) < 3) {
		world().callGuards(false);
		sound().playEffect(Shared::kEffectBump);
		sound().playEffect(Shared::kEffectFuzz);
		sound().playEffect(Shared::kEffectFuzz);
		message("steal.alarm");
	} else {
		message("steal.failed");
	}
}

void TownsOverworld::unlockBy(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
	} else if (party().member(index)._keys <= 0) {
		sound().playEffect(Shared::kEffectBump);
		message("unlock.no_keys");
	} else {
		_actor = index;
		askDirection(&TownsOverworld::unlockDoor);
	}
}

void TownsOverworld::unlockDoor(int direction) {
	const int x = Data::TownsMap::wrap(_x + getDeltaX(direction));
	const int y = Data::TownsMap::wrap(_y + getDeltaY(direction));

	if (getObject(x, y) != Data::TTILE_DOOR) {
		sound().playEffect(Shared::kEffectWhat);
		message("unlock.no_door");
		return;
	}
	--party().member(_actor)._keys;
	sound().playEffect(Shared::kEffectDoor);
	_map.openDoor(x, y);
}

void TownsOverworld::look(int direction) {
	printText("look.arrow");
	message(Data::TownsWorld::getTileKey(getObject(
		Data::TownsMap::wrap(_x + getDeltaX(direction)),
		Data::TownsMap::wrap(_y + getDeltaY(direction)))));
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
