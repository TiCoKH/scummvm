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

#include "wizardry/ui/data_pages.h"
#include "wizardry/game/spells.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

namespace {

const char *const ITEM_KINDS[] = {
	"WEAPON", "ARMOR", "SHIELD", "HELMET", "GAUNTLETS", "SPECIAL", "MISC"
};

const char *const ALIGNMENTS[] = { "ANY", "GOOD", "NEUTRAL", "EVIL" };

const char *const MONSTER_CLASSES[] = {
	"FIGHTER", "MAGE", "PRIEST", "THIEF", "MIDGET", "GIANT", "MYTHICAL",
	"DRAGON", "ANIMAL", "WERE", "UNDEAD", "DEMON", "INSECT", "ENCHANTED"
};

const char *const RACES[] = { "-", "HUMAN", "ELF", "DWARF", "GNOME", "HOBBIT" };

const char *const CLASSES[] = {
	"FIGHTER", "MAGE", "PRIEST", "THIEF", "BISHOP", "SAMURAI", "LORD", "NINJA"
};

const char *const STATUSES[] = {
	"OK", "AFRAID", "ASLEEP", "PARALYZED", "STONED", "DEAD", "ASHES", "LOST"
};

const char *const MONSTER_FLAGS[] = {
	"STONE", "POISON", "PARALYZE", "CRITICAL", "SLEEPS", "RUNS", "CALLS"
};

/** The classes by their first letters, in the order of the class bits */
const char CLASS_LETTERS[] = "FMPTBSLN";

Common::String dice(const Dice3 &d) {
	if (d.count == 0 && d.bonus == 0)
		return "-";
	Common::String s = Common::String::format("%dD%d", d.count, d.sides);
	if (d.bonus)
		s += Common::String::format("%+d", d.bonus);
	return s;
}

Common::String named(const char *const *names, uint count, int value) {
	if (value >= 0 && (uint)value < count)
		return names[value];
	return Common::String::format("%d", value);
}

/** The bits that are set, as their numbers */
Common::String bits(uint value) {
	Common::String s;
	for (int b = 0; b < 16; ++b) {
		if ((value >> b) & 1)
			s += Common::String::format(s.empty() ? "%d" : ",%d", b);
	}
	return s.empty() ? "-" : s;
}

/** Prints lines from the third row on, each cut to the window */
void printLines(TextWindow &window, const Common::Array<Common::String> &lines, uint first = 0) {
	for (uint i = first; i < lines.size() && (int)(i - first) + 2 < window.height() - 1; ++i)
		window.PRINTSTR(0, 2 + i - first, Common::String(lines[i].c_str(), MIN<uint>(lines[i].size(), window.width())));
}

/** Name, race, class, status, figures, spell slots, gold and experience */
void characterLines(Common::Array<Common::String> &lines, const Character &c) {
	lines.push_back(c.name);
	lines.push_back(named(RACES, ARRAYSIZE(RACES), c.race) + " " +
		named(ALIGNMENTS, ARRAYSIZE(ALIGNMENTS), c.alignment));
	lines.push_back(Common::String::format("%s  LEVEL %d", named(CLASSES, ARRAYSIZE(CLASSES), c.classType).c_str(),
		c.level));
	lines.push_back(Common::String::format("STATUS %s", named(STATUSES, ARRAYSIZE(STATUSES), c.status).c_str()));
	lines.push_back(Common::String::format("HP %d/%d  AC %d", c.hp, c.hpMax, c.armorClass));
	lines.push_back(Common::String::format("ST %d IQ %d PI %d VT %d AG %d LK %d", c.attributes[kStrength],
		c.attributes[kIQ], c.attributes[kPiety], c.attributes[kVitality], c.attributes[kAgility],
		c.attributes[kLuck]));
	Common::String mage, priest;
	for (int i = 0; i < 7; ++i) {
		mage += Common::String::format(i ? "/%d" : "%d", c.mageSlots[i]);
		priest += Common::String::format(i ? "/%d" : "%d", c.priestSlots[i]);
	}
	lines.push_back("MAGE   " + mage);
	lines.push_back("PRIEST " + priest);
	lines.push_back(Common::String::format("GOLD %lld  EXP %lld", (long long)c.gold, (long long)c.experience));
}

void itemLines(Common::Array<Common::String> &lines, const Character &c, const MessageFile &messages,
		const ItemList &items) {
	if (c.itemCount <= 0)
		lines.push_back("ITEMS  -");
	for (int i = 0; i < c.itemCount && i < Character::kMaxItems; ++i) {
		const ItemSlot &s = c.items[i];
		const bool known = s.id >= 0 && (uint)s.id < items.size();
		lines.push_back(Common::String::format("%c%c%3d ", s.equipped ? '*' : ' ', s.cursed ? '-' : ' ', s.id) +
			(known ? messages.get(ItemList::nameMessage(s.id, true)) : Common::String("?")));
	}
}

/** Adds words as numbers, a new line whenever one is full */
void wordLines(Common::Array<Common::String> &lines, const Common::String &head, const int16 *words, uint count,
		uint width) {
	// Trailing zeros are left out
	while (count && !words[count - 1])
		--count;
	if (!count)
		return;
	Common::String line = head;
	for (uint i = 0; i < count; ++i) {
		const Common::String word = Common::String::format(" %d", words[i]);
		if (line.size() + word.size() > width) {
			lines.push_back(line);
			line = Common::String(head.size(), ' ');
		}
		line += word;
	}
	lines.push_back(line);
}

} // End of anonymous namespace

void DataPages::drawItem(TextWindow &window, const MessageFile &messages, const ItemList &items, uint id) {
	if (!items.size()) {
		window.printCentered(1, "NO ITEMS IN THIS SCENARIO");
		return;
	}
	const Item &item = items[id];
	window.printCentered(0, Common::String::format("ITEM %u OF %u", id, items.size() - 1));

	Common::String classes;
	for (int c = 0; c < 8; ++c)
		classes += ((item.classUse >> c) & 1) ? CLASS_LETTERS[c] : '-';

	const bool wizardry5 = g_engine->getGameType() == kWizardry5;

	Common::Array<Common::String> lines;
	lines.push_back(messages.get(ItemList::nameMessage(id, true)));
	lines.push_back("UNKNOWN AS " + messages.get(ItemList::nameMessage(id, false)));
	lines.push_back("KIND      " + named(ITEM_KINDS, ARRAYSIZE(ITEM_KINDS), item.kind));
	lines.push_back("ALIGNMENT " + named(ALIGNMENTS, ARRAYSIZE(ALIGNMENTS), item.alignment) +
		(item.cursed ? "  CURSED" : "") + (item.knownWhenFound ? "  KNOWN" : ""));
	lines.push_back("CLASSES   " + classes);
	lines.push_back(Common::String::format("PRICE     %lld", (long long)item.price) +
		(item.onePerParty ? "  ONE PER PARTY" : ""));
	// Wizardry V: the range of a weapon, messages 585 on: (C), (S), (M), (L)
	lines.push_back(Common::String::format("STOCK     %d", item.stock) +
		(wizardry5 && item.kind == 0 ? "   RANGE " + messages.get(585 + item.range) : ""));
	lines.push_back(Common::String::format("AC        %d   HIT %+d", item.armorMod, item.hitMod));
	lines.push_back("DAMAGE    " + dice(item.damage) + Common::String::format("   SWINGS %d", item.swings) +
		(item.criticalHits ? "  CRIT" : ""));
	lines.push_back("SPELL     " + (item.spellPower > 0 ?
		Spells::name(messages, item.spellPower) : Common::String("-")));
	lines.push_back(Common::String::format("POWER     %d", item.specialPower));
	lines.push_back(Common::String::format("BREAKS    %d%% INTO %d", item.changeChance, item.changeTo));
	lines.push_back(Common::String::format("HEALS     %d", item.healPoints));
	lines.push_back("PROTECTS  " + bits(item.protectVs));
	lines.push_back("RESISTS   " + bits(item.resist) + (wizardry5 ?
		Common::String::format("   %d/%d%%", item.resistChance[0], item.resistChance[1]) : ""));
	lines.push_back("DOUBLE VS " + bits(item.doubleDamageVs));
	printLines(window, lines);
}

void DataPages::drawMonster(TextWindow &window, const MessageFile &messages, const MonsterList &monsters, uint id) {
	if (!monsters.size()) {
		window.printCentered(1, "NO MONSTERS IN THIS SCENARIO");
		return;
	}
	const Monster &m = monsters[id];
	window.printCentered(0, Common::String::format("MONSTER %u OF %u", id, monsters.size() - 1));

	Common::String attacks;
	for (int i = 0; i < m.attackCount && i < Monster::kAttackSlots; ++i)
		attacks += (i ? " " : "") + dice(m.attackDamage[i]);

	// Wizardry V's flags are not those of I to III
	const bool wizardry5 = g_engine->getGameType() == kWizardry5;
	Common::String flags = wizardry5 ? bits(m.flags) : "";
	for (int b = 0; !wizardry5 && b < (int)ARRAYSIZE(MONSTER_FLAGS); ++b) {
		if ((m.flags >> b) & 1)
			flags += Common::String(flags.empty() ? "" : " ") + MONSTER_FLAGS[b];
	}

	Common::Array<Common::String> lines;
	lines.push_back(messages.get(MonsterList::nameMessage(id, true, false)) + " / " +
		messages.get(MonsterList::nameMessage(id, true, true)));
	lines.push_back(messages.get(MonsterList::nameMessage(id, false, false)) + " / " +
		messages.get(MonsterList::nameMessage(id, false, true)));
	lines.push_back("CLASS     " + named(MONSTER_CLASSES, ARRAYSIZE(MONSTER_CLASSES), m.monsterClass) +
		(m.pictureId ? Common::String::format("   PICTURE %d", m.pictureId & 0xff) :
			Common::String("   PICTURE -")));
	lines.push_back("GROUP     " + dice(m.groupSize) + "   HIT DICE " + dice(m.hitDice));
	lines.push_back(Common::String::format("AC        %d   EXP %lld", m.armorClass, (long long)m.experience()));
	lines.push_back("ATTACKS   " + (attacks.empty() ? Common::String("-") : attacks));
	lines.push_back(Common::String::format("DRAIN     %d   REGEN %d", m.levelDrain, m.regeneration));
	lines.push_back(Common::String::format("SPELLS    MAGE %d  PRIEST %d", m.mageSpellLevel, m.priestSpellLevel));
	if (wizardry5)
		lines.push_back(Common::String::format("BREATH    %d   MAGIC RES %d/%d%%", m.breathType,
			m.resistChance[0], m.resistChance[1]));
	else
		lines.push_back(Common::String::format("BREATH    %d   MAGIC RES %d%%", m.breathType, m.magicResistance));
	lines.push_back("RESISTS   " + bits(m.elementResist));
	lines.push_back("FLAGS     " + (flags.empty() ? Common::String("-") : flags) +
		(m.person >= 0 ? "   " + messages.get(11000 + m.person) : ""));
	// Wizardry IV's records have no rewards and no partner
	if (g_engine->getGameType() == kWizardry4) {
		printLines(window, lines);
		return;
	}
	lines.push_back(Common::String::format("REWARDS   %d / %d IN A ROOM", m.rewardWandering, m.rewardLair));
	if (wizardry5) {
		Common::String partners;
		for (int p = 0; p < Monster::kPartners; ++p) {
			if (m.partners[p] > 0)
				partners += Common::String::format(" %d", m.partners[p]);
		}
		lines.push_back(partners.empty() ? Common::String("PARTNERS  -") :
			Common::String::format("PARTNERS  %d%%:", m.partnerChance) + partners);
	} else if (m.partnerId > 0)
		lines.push_back(Common::String::format("PARTNER   %d (%d%%) ", m.partnerId, m.partnerChance) +
			messages.get(MonsterList::nameMessage(m.partnerId, true, false)));
	else
		lines.push_back("PARTNER   -");
	printLines(window, lines);
}

void DataPages::drawReward(TextWindow &window, const MessageFile &messages, const RewardList &rewards, uint id) {
	if (!rewards.size()) {
		window.printCentered(1, "NO REWARDS IN THIS SCENARIO");
		return;
	}
	const Reward &r = rewards[id];
	window.printCentered(0, Common::String::format("REWARD %u OF %u", id, rewards.size() - 1));

	Common::Array<Common::String> lines;
	lines.push_back(r.hasChest ? "CHEST     TRAPS " + bits(r.traps) : Common::String("NO CHEST"));
	for (int e = 0; e < r.count; ++e) {
		const Reward::Entry &entry = r.entries[e];
		const int16 *v = entry.values;
		if (!entry.isItem) {
			// Treasure::collect: dice x factor x dice
			const Dice3 first = { v[0], v[1], v[2] }, second = { v[4], v[5], v[6] };
			lines.push_back(Common::String::format("%3d%% GOLD ", entry.chance) + dice(first) +
				Common::String::format(" X %d X ", v[3]) + dice(second));
			continue;
		}
		// The first item, then a step taken up to v[2] times, plus a range
		lines.push_back(Common::String::format("%3d%% ITEM %d", entry.chance, v[0]) +
			(v[3] > 1 ? Common::String::format("-%d", v[0] + v[3] - 1) : Common::String()) + " " +
			messages.get(ItemList::nameMessage(v[0], true)));
		if (v[2] > 0)
			lines.push_back(Common::String::format("     +%d UP TO %d TIMES, %d%% EACH", v[1], v[2], v[4]));
	}
	printLines(window, lines);
}

uint DataPages::characterCount(const ScenarioFile &scenario) {
	if (g_engine->getGameType() != kWizardry4)
		return 0;
	return scenario.type(kRecordCharacter).count;
}

void DataPages::drawCharacter(TextWindow &window, const MessageFile &messages, const ItemList &items,
		const ScenarioFile &scenario, const PictureFile &pictures, uint id, int pictureRight) {
	enum {
		kWordPicture = 28,
		kWordNext = 62
	};

	const uint count = characterCount(scenario);
	const byte *record = (id < count) ? scenario.record(kRecordCharacter, id) : nullptr;
	if (!record) {
		window.printCentered(1, "NO CHARACTERS IN THIS SCENARIO");
		return;
	}
	window.printCentered(0, Common::String::format("CHARACTER %u OF %u", id, count - 1));

	Character c;
	c.load(record);
	const int picture = READ_LE_INT16(record + kWordPicture * 2);
	const int next = READ_LE_INT16(record + kWordNext * 2);

	Common::Array<Common::String> lines;
	characterLines(lines, c);
	lines.push_back(Common::String::format("PICTURE %d  NEXT %d", picture, next));
	itemLines(lines, c, messages, items);
	printLines(window, lines);

	// The fights show the picture of word 28, counted from 1
	TileImage image;
	if (picture > 0 && pictures.load(picture, image))
		window.showImage(image, pictureRight - image.cols, window.height() - 1 - image.rows);
}

void DataPages::drawCharacterWizardry5(TextWindow &window, const MessageFile &messages, const ItemList &items,
		const byte *record, uint id, uint count) {
	if (!record) {
		window.printCentered(1, "NO PLAYER.DATA");
		return;
	}
	window.printCentered(0, Common::String::format("PLAYER %u OF %u", id, count - 1));

	Character c;
	c.loadWizardry5(record);
	Common::Array<Common::String> lines;
	characterLines(lines, c);
	lines.push_back(Common::String::format("AGE %d  MARKS %lld  RIP %d%s", c.age / 52, (long long)c.marks, c.deaths,
		c.inMaze ? "  OUT" : ""));
	itemLines(lines, c, messages, items);
	printLines(window, lines);
}

uint DataPages::drawPerson(TextWindow &window, const MessageFile &messages, const ScenarioFile &scenario, uint id,
		uint first) {
	enum {
		kPersonNames = 11000,
		kWordMonster = 3,
		kWordFlags = 4,
		kWordReactions = 16,   // five of three words
		kWordScripts = 40,     // thirteen of sixteen words
		kScripts = 13,
		kScriptWords = 16,
		kWords = 256
	};

	const ScenarioFile::Type &t = scenario.type(kRecordPerson);
	const byte *record = (id < t.count) ? scenario.record(kRecordPerson, id) : nullptr;
	if (!record || t.recordSize < kWords * 2) {
		window.printCentered(1, "NO PEOPLE IN THIS SCENARIO");
		return 0;
	}
	window.printCentered(0, Common::String::format("PERSON %u OF %u", id, t.count - 1));

	int16 w[kWords];
	for (uint i = 0; i < kWords; ++i)
		w[i] = READ_LE_INT16(record + i * 2);

	const uint width = window.width();
	Common::Array<Common::String> lines;
	lines.push_back(messages.get(kPersonNames + id));
	lines.push_back(Common::String::format("MONSTER %d ", w[kWordMonster]) +
		messages.get(MonsterList::nameMessage(w[kWordMonster], true, false)));
	lines.push_back(Common::String::format("FLAGS %s  0-2: %d %d %d", bits((uint16)w[kWordFlags]).c_str(),
		w[0], w[1], w[2]));
	wordLines(lines, " 5-15:", w + 5, 11, width);
	for (uint r = 0; r < 5; ++r) {
		const int16 *v = w + kWordReactions + r * 3;
		if (v[0] || v[1] || v[2])
			lines.push_back(Common::String::format("REACT %d %d -> %d", v[0], v[1], v[2]));
	}
	wordLines(lines, "31-39:", w + 31, 9, width);
	for (uint b = 0; b < kScripts; ++b)
		wordLines(lines, Common::String::format("%5d:", kWordScripts + b * kScriptWords),
			w + kWordScripts + b * kScriptWords, kScriptWords, width);
	const uint end = kWordScripts + kScripts * kScriptWords;
	wordLines(lines, Common::String::format("%3d-%d:", end, kWords - 1), w + end, kWords - end, width);

	printLines(window, lines, MIN<uint>(first, lines.size() ? lines.size() - 1 : 0));
	return lines.size();
}

void DataPages::drawRecord(TextWindow &window, const MessageFile &messages, const ScenarioFile &scenario,
		RecordType type, uint id, uint first) {
	enum {
		kWordsPerRow = 5
	};

	const ScenarioFile::Type &t = scenario.type(type);
	if (!t.count) {
		window.printCentered(1, Common::String::format("NO RECORDS OF TYPE %d", (int)type));
		return;
	}
	window.printCentered(0, Common::String::format("TYPE %d  RECORD %u OF %u  %u BYTES", (int)type, id, t.count - 1,
		t.recordSize));

	const byte *record = scenario.record(type, id);
	if (!record) {
		// The characters are in PLAYER.DATA
		window.printCentered(2, "NOT IN THIS FILE");
		return;
	}
	if (type == kRecordItem)
		window.PRINTSTR(0, 1, messages.get(ItemList::nameMessage(id, true)));
	else if (type == kRecordMonster)
		window.PRINTSTR(0, 1, messages.get(MonsterList::nameMessage(id, true, false)));

	const uint end = MIN<uint>(t.recordSize, first + recordBytesPerPage(window));
	for (uint pos = first; pos + 1 < end; pos += 2) {
		const uint column = (pos - first) / 2 % kWordsPerRow;
		const int row = 2 + (pos - first) / 2 / kWordsPerRow;
		if (!column)
			window.PRINTSTR(0, row, Common::String::format("%4u", pos));
		window.PRINTSTR(5 + column * 7, row, Common::String::format("%6d", READ_LE_INT16(record + pos)));
	}
}

uint DataPages::recordBytesPerPage(const TextWindow &window) {
	// Five words a row, between the name and the line of keys
	return MAX(window.height() - 3, 1) * 10;
}

int DataPages::spellsPerPage(const TextWindow &window) {
	return (window.height() - 3) * 2;
}

void DataPages::drawSpells(TextWindow &window, const MessageFile &messages, int first) {
	window.printCentered(0, Common::String::format("SPELLS %d TO %d", first,
		MIN<int>(first + spellsPerPage(window) - 1, kSpellCount)));

	static const char TARGETS[] = "-PG";
	const int rows = window.height() - 3;
	const int columnWidth = window.width() / 2;

	for (int i = 0; i < spellsPerPage(window); ++i) {
		const int spell = first + i;
		if (spell > kSpellCount)
			break;

		// Number, name, M or P with the level, and whom it is for
		Common::String line = Common::String::format("%2d ", spell) + Spells::name(messages, spell);
		while ((int)line.size() < columnWidth - 5)
			line += ' ';
		line += Common::String::format("%c%d %c", Spells::isMage(spell) ? 'M' : 'P', Spells::level(spell),
			TARGETS[Spells::target(spell)]);
		window.PRINTSTR((i / rows) * columnWidth, 2 + i % rows,
			Common::String(line.c_str(), MIN<uint>(line.size(), columnWidth)));
	}
}

} // End of namespace Wizardry
