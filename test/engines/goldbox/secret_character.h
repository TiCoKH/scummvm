#include <cxxtest/TestSuite.h>

#include "common/memstream.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/secret_saves.h"

using Goldbox::Data::Items::CharacterInventory;
using Goldbox::Secret::SecretCharacter;

class GoldboxSecretCharacterTestSuite : public CxxTest::TestSuite {
public:
	// Every byte of a record comes back, also those with no meaning here.
	void test_record_round_trip() {
		byte record[SecretCharacter::kRecordSize];
		for (uint i = 0; i < sizeof(record); ++i)
			record[i] = (byte)(i * 7 + 1);
		record[0x000] = 5;
		record[0x06B] = 2;
		record[0x11F] = 1;
		record[0x1A8] = 0;

		Common::MemoryReadStream in(record, sizeof(record));
		SecretCharacter character;
		TS_ASSERT(character.loadFile(in));
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		character.save(out);
		TS_ASSERT_EQUALS(out.size(), (int64)sizeof(record));
		for (uint i = 0; i < sizeof(record); ++i)
			TS_ASSERT_EQUALS(out.getData()[i], record[i]);
	}

	// A bundle's scrolls follow it in the file but are no items of their own.
	void test_scroll_bundle() {
		const uint kItemSize = 67;
		byte file[kItemSize * 4] = {};
		static const byte kTypes[4] = { 73, 61, 61, 1 };
		for (uint i = 0; i < 4; ++i) {
			file[i * kItemSize + 46] = kTypes[i];
			file[i * kItemSize + 60] = (byte)(10 + i);
		}
		file[57] = 2;

		Common::MemoryReadStream in(file, sizeof(file));
		CharacterInventory inventory;
		TS_ASSERT(Goldbox::Secret::loadItems(in, inventory));
		TS_ASSERT_EQUALS(inventory.count(), 2);
		TS_ASSERT_EQUALS(inventory[0].contents.size(), 2u);
		TS_ASSERT_EQUALS(inventory[0].contents[1].effect1, 12);
		TS_ASSERT_EQUALS(inventory[1].typeIndex, 1);

		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		Goldbox::Secret::saveItems(out, inventory);
		TS_ASSERT_EQUALS(out.size(), (int64)sizeof(file));
		for (uint i = 0; i < sizeof(file); ++i)
			TS_ASSERT_EQUALS(out.getData()[i], file[i]);
	}

	void test_file_name() {
		TS_ASSERT_EQUALS(Goldbox::Secret::characterFileBase("Sir A.Longname"), "SIRALONG");
	}
};
