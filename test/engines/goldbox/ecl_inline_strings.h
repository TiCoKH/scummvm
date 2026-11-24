#include <cxxtest/TestSuite.h>

#include "goldbox/ecl/ecl_decoder.h"
#include "goldbox/ecl/ecl_memory.h"

using namespace Goldbox::ECL;

class GoldboxInlineStringsTestSuite : public CxxTest::TestSuite {
public:
	void tearDown() {
		setPlainInlineStrings(false);
		setInlineStringTranslator(nullptr);
	}

	void test_plain_string() {
		AddressSpace memory;
		put(memory, 0x8000, "BC");
		memory.setScriptEnd(0x8010);
		setPlainInlineStrings(true);

		bool overrun = true;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8000, 'A', &overrun), 0x8003);
		TS_ASSERT(!overrun);
		TS_ASSERT(readInlineString(memory, 0x8000, 'A') == "ABC");
	}

	void test_empty_plain_string() {
		AddressSpace memory;
		memory.setScriptEnd(0x8010);
		setPlainInlineStrings(true);

		bool overrun = true;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8000, 0, &overrun), 0x8000);
		TS_ASSERT(!overrun);
		TS_ASSERT(readInlineString(memory, 0x8000, 0).empty());
	}

	void test_terminator_on_the_last_byte() {
		AddressSpace memory;
		put(memory, 0x8000, "BC");
		memory.setScriptEnd(0x8003);
		setPlainInlineStrings(true);

		bool overrun = true;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8000, 'A', &overrun), 0x8003);
		TS_ASSERT(!overrun);
	}

	void test_unterminated_string_stops_at_the_script_end() {
		AddressSpace memory;
		for (uint32 a = 0; a < AddressSpace::MEMORY_SIZE; ++a)
			memory.write8(static_cast<uint16>(a), 'x');
		memory.setScriptEnd(0x8010);
		setPlainInlineStrings(true);

		bool overrun = false;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8000, 'A', &overrun), 0x8010);
		TS_ASSERT(overrun);
		// The first character and 16 bytes of the script.
		TS_ASSERT_EQUALS(readInlineString(memory, 0x8000, 'A').size(), 17u);
	}

	void test_unterminated_string_does_not_wrap_memory() {
		AddressSpace memory;
		for (uint32 a = 0; a < AddressSpace::MEMORY_SIZE; ++a)
			memory.write8(static_cast<uint16>(a), 'x');
		setPlainInlineStrings(true);

		bool overrun = false;
		inlineStringEnd(memory, 0xFFF0, 'A', &overrun);
		TS_ASSERT(overrun);
		TS_ASSERT_EQUALS(readInlineString(memory, 0xFFF0, 'A').size(), 17u);
	}

	void test_packed_string_past_the_script_end() {
		AddressSpace memory;
		memory.setScriptEnd(0x8004);

		bool overrun = true;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8000, 4, &overrun), 0x8004);
		TS_ASSERT(!overrun);
		inlineStringEnd(memory, 0x8000, 5, &overrun);
		TS_ASSERT(overrun);
	}

	void test_packed_string() {
		// "HI!" in 6-bit codes: 08 09 21, then 0 ends it.
		AddressSpace memory;
		memory.write8(0x8000, 0x20);
		memory.write8(0x8001, 0x98);
		memory.write8(0x8002, 0x40);
		memory.setScriptEnd(0x8003);
		TS_ASSERT(readInlineString(memory, 0x8000, 3) == "HI!");
	}

	void test_start_past_the_script_end() {
		AddressSpace memory;
		memory.write8(0x8010, 'x');
		memory.setScriptEnd(0x8000);

		setPlainInlineStrings(true);
		bool overrun = false;
		TS_ASSERT_EQUALS(inlineStringEnd(memory, 0x8010, 'A', &overrun), 0x8010);
		TS_ASSERT(overrun);
		TS_ASSERT(readInlineString(memory, 0x8010, 'A') == "A");

		setPlainInlineStrings(false);
		TS_ASSERT(readInlineString(memory, 0x8010, 4).empty());
	}

private:
	/** Write text and its terminator. */
	static void put(AddressSpace &memory, uint16 addr, const char *text) {
		do {
			memory.write8(addr++, static_cast<uint8>(*text));
		} while (*text++);
	}
};
