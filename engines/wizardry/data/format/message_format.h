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

#ifndef WIZARDRY_DATA_FORMAT_MESSAGE_FORMAT_H
#define WIZARDRY_DATA_FORMAT_MESSAGE_FORMAT_H

#include "common/array.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

/**
 * The layout of a message file. A format adds what it finds to a
 * MessageData; a file whose layout is not the expected one gives none.
 */
class MessageFormat {
protected:
	virtual void load(const Common::Array<byte> &data, MessageData &messages) const = 0;

public:
	virtual ~MessageFormat() {}

	/** @returns false if the file is missing or holds no messages */
	bool open(const char *name, MessageData &messages) const;

	/**
	 * The text of Wizardry I to V
	 * @param huffmanTable  File with the decoding table (Wizardry IV and V),
	 *                      or nullptr for the layout of Wizardry I to III
	 */
	static bool openOriginal(const char *name, const char *huffmanTable, MessageData &messages);
};

/** Wizardry I to III: scrambled strings found through ranges of numbers */
class PascalMessageFormat : public MessageFormat {
protected:
	void load(const Common::Array<byte> &data, MessageData &messages) const override;
};

/** Wizardry IV and V: blocks of messages compressed with a Huffman table */
class HuffmanMessageFormat : public MessageFormat {
private:
	Common::Array<byte> _table;

protected:
	void load(const Common::Array<byte> &data, MessageData &messages) const override;

public:
	explicit HuffmanMessageFormat(const Common::Array<byte> &table) : _table(table) {}
};

/**
 * MSG.DBS of the PlayStation Llylgamyn Saga and of New Age, in the codes
 * of its font (see PsxFont)
 */
class DbsMessageFormat : public MessageFormat {
private:
	bool _english;

protected:
	void load(const Common::Array<byte> &data, MessageData &messages) const override;

public:
	/**
	 * @param english  The English text where there is one, else the
	 *                 Japanese; otherwise the Japanese where there is one
	 */
	explicit DbsMessageFormat(bool english) : _english(english) {}
};

} // End of namespace Wizardry

#endif
