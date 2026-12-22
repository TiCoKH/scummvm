#include <cxxtest/TestSuite.h>

#include "common/array.h"
#include "common/memstream.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/format/amiga_dax_format.h"
#include "goldbox/data/format/dos_dax_format.h"
#include "goldbox/data/format/pc98_dax_format.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/poolrad/data/legacy_save_utils.h"
#include "goldbox/poolrad/data/poolrad_character.h"

using Goldbox::Data::RecordLayout;
using Goldbox::Poolrad::Data::PoolradCharacter;

class GoldboxLegacyRecordsTestSuite : public CxxTest::TestSuite {
public:
	void test_game_file_sizes() {
		// Measured on saves written by the original games.
		TS_ASSERT_EQUALS(Goldbox::Poolrad::Data::legacyGameFileSize(
			Goldbox::Data::DosDaxFormat().saveFileLayout()), 13137u);
		TS_ASSERT_EQUALS(Goldbox::Poolrad::Data::legacyGameFileSize(
			Goldbox::Data::AmigaDaxFormat().saveFileLayout()), 13141u);
		TS_ASSERT_EQUALS(Goldbox::Poolrad::Data::legacyGameFileSize(
			Goldbox::Data::Pc98DaxFormat().saveFileLayout()), 15609u);
	}

	void test_character_round_trip() {
		checkCharacterRoundTrip(RecordLayout::dos(), 285);
		checkCharacterRoundTrip(amiga(), 288);
	}

	void test_character_of_the_wrong_size() {
		checkCharacterSizes(RecordLayout::dos());
		checkCharacterSizes(amiga());
	}

	void test_character_of_another_platform() {
		Common::Array<byte> record(PoolradCharacter::recordSize(amiga()), 0);
		PoolradCharacter character;
		Common::MemoryReadStream stream(record.data(), record.size());
		TS_ASSERT(!character.loadFile(stream, RecordLayout::dos()));
		// Nothing was read.
		TS_ASSERT_EQUALS(stream.pos(), 0);
	}

	void test_items() {
		checkItems(RecordLayout::dos(), 63);
		checkItems(amiga(), 65);
	}

	void test_effects() {
		checkEffects(RecordLayout::dos(), 9);
		checkEffects(amiga(), 10);
	}

private:
	static const RecordLayout &amiga() {
		static const Goldbox::Data::AmigaDaxFormat kFormat;
		return kFormat.recordLayout();
	}

	static void checkCharacterRoundTrip(const RecordLayout &layout, uint size) {
		TS_ASSERT_EQUALS(PoolradCharacter::recordSize(layout), size);

		PoolradCharacter character;
		character.name = "TESTER";
		character.abilities.strength.current = 18;
		character.experiencePoints = 0x12345678;
		character.hitPointsRolled = 77;
		character.hitPoints.max = 99;
		character.hitPoints.current = 42;
		character.movement.current = 12;
		character.npc = static_cast<int8>(0xB2);

		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		character.save(out, layout);
		TS_ASSERT_EQUALS(out.size(), size);

		PoolradCharacter loaded;
		Common::MemoryReadStream in(out.getData(), out.size());
		TS_ASSERT(loaded.loadFile(in, layout));
		TS_ASSERT(loaded.name == "TESTER");
		TS_ASSERT_EQUALS(loaded.abilities.strength.current, 18);
		TS_ASSERT_EQUALS(loaded.experiencePoints, 0x12345678u);
		TS_ASSERT_EQUALS(loaded.hitPointsRolled, 77);
		TS_ASSERT_EQUALS(loaded.hitPoints.max, 99);
		// The last two bytes of the record.
		TS_ASSERT_EQUALS(loaded.hitPoints.current, 42);
		TS_ASSERT_EQUALS(loaded.movement.current, 12);

		// Combat reads the NPC byte through the common class.
		const Goldbox::Data::PlayerCharacter &common = loaded;
		TS_ASSERT_EQUALS(static_cast<uint8>(common.npc), 0xB2);
		TS_ASSERT(loaded.isNpc());
	}

	static void checkCharacterSizes(const RecordLayout &layout) {
		const uint size = PoolradCharacter::recordSize(layout);
		Common::Array<byte> record(size + 1, 0);
		static const int kSizes[] = { -1, 0, 1 };
		for (uint i = 0; i < ARRAYSIZE(kSizes); ++i) {
			PoolradCharacter character;
			Common::MemoryReadStream stream(record.data(), size + kSizes[i]);
			TS_ASSERT_EQUALS(character.loadFile(stream, layout), kSizes[i] == 0);
		}
		PoolradCharacter character;
		Common::MemoryReadStream empty(record.data(), 0);
		TS_ASSERT(!character.loadFile(empty, layout));
	}

	static void checkItems(const RecordLayout &layout, uint size) {
		Common::Array<byte> data(3 * size, 0);
		Goldbox::Data::Items::CharacterInventory inventory;

		Common::MemoryReadStream whole(data.data(), 3 * size);
		TS_ASSERT(inventory.loadFromStream(whole, layout));
		TS_ASSERT_EQUALS(inventory.items().size(), 3u);

		Common::MemoryReadStream none(data.data(), 0);
		TS_ASSERT(inventory.loadFromStream(none, layout));
		TS_ASSERT(inventory.items().empty());

		Common::MemoryReadStream cut(data.data(), 2 * size - 1);
		TS_ASSERT(!inventory.loadFromStream(cut, layout));

		Common::MemoryReadStream longer(data.data(), 2 * size + 1);
		TS_ASSERT(!inventory.loadFromStream(longer, layout));
	}

	static void checkEffects(const RecordLayout &layout, uint size) {
		Common::Array<byte> data(3 * size, 0);
		Goldbox::Data::Effects::CharacterEffects effects;

		Common::MemoryReadStream whole(data.data(), 3 * size);
		TS_ASSERT(effects.loadFromStream(whole, layout));
		TS_ASSERT_EQUALS(effects.effects().size(), 3u);

		Common::MemoryReadStream none(data.data(), 0);
		TS_ASSERT(effects.loadFromStream(none, layout));
		TS_ASSERT(effects.effects().empty());

		Common::MemoryReadStream cut(data.data(), 2 * size - 1);
		TS_ASSERT(!effects.loadFromStream(cut, layout));

		Common::MemoryReadStream longer(data.data(), 2 * size + 1);
		TS_ASSERT(!effects.loadFromStream(longer, layout));
	}
};
