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

#include "common/endian.h"
#include "wizardry/resources/files.h"
#include "wizardry/resources/picture_file.h"

namespace Wizardry {

enum {
	kC64RecordSize = 256,
	kC64TileSize = 8
};

bool PictureFile::open(const Profile &profile, const GfxSet &gfx) {
	_index.clear();
	_data.clear();

	if (!gfx.pictures || !readFile(gfx.pictures, _data))
		return false;

	_cols = profile.pictureCols;
	_rows = profile.pictureRows;
	_tileW = gfx.tileW;
	_tileH = gfx.tileH;
	_planes = (gfx.layout == kPixelsPlanarBRG) ? 3 : 1;
	_layout = gfx.layout;
	_packing = profile.picturePacking;

	switch (_packing) {
	case kPicturesPackedIndexed: {
		Common::Array<byte> interp;
		if (!profile.interpreter || !readFile(profile.interpreter, interp) || !readTable(interp))
			return false;
		break;
	}

	case kPicturesPackedSequential:
		walkPictures();
		break;

	case kPicturesPackedRuns:
		readFileTable();
		break;

	default: {
		const uint size = recordSize();
		for (uint offset = 0; offset + size <= _data.size(); offset += size) {
			Entry e = { offset, size };
			_index.push_back(e);
		}
		break;
	}
	}

	return !_index.empty();
}

uint PictureFile::recordSize() const {
	if (_layout == kPixelsC64)
		return kC64RecordSize;

	// A whole number of blocks
	return (pictureDataSize() + kFileBlockSize - 1) / kFileBlockSize * kFileBlockSize;
}

bool PictureFile::readTable(const Common::Array<byte> &interp) {
	// Four bytes a picture: first block (word), blocks, zero. The table's place differs
	// between builds: take the longest run in which the pictures follow each other
	const uint fileBlocks = _data.size() / kFileBlockSize;
	uint bestPos = 0, bestCount = 0;

	for (uint base = 0; base + 8 < interp.size(); ++base) {
		if (interp[base] || interp[base + 1] || !interp[base + 2] || interp[base + 2] >= 64)
			continue;

		uint count = 0, expect = 0;
		for (uint pos = base; pos + 4 <= interp.size(); pos += 4, ++count) {
			const uint start = READ_LE_UINT16(&interp[pos]);
			const uint blocks = interp[pos + 2];
			if (start != expect || interp[pos + 3] || !blocks || blocks >= 64 ||
					start + blocks > fileBlocks)
				break;
			expect = start + blocks;
		}

		if (count > bestCount) {
			bestCount = count;
			bestPos = base;
		}
	}

	if (bestCount < 8)
		return false;

	for (uint i = 0; i < bestCount; ++i) {
		const byte *p = &interp[bestPos + i * 4];
		Entry e = { READ_LE_UINT16(p) * kFileBlockSize, p[2] * kFileBlockSize };
		_index.push_back(e);
	}

	return true;
}

static bool anyByteSet(const Common::Array<byte> &data, uint pos, uint count) {
	for (uint i = pos; i < pos + count && i < data.size(); ++i) {
		if (data[i])
			return true;
	}
	return false;
}

void PictureFile::walkPictures() {
	// Every picture starts on a block boundary; empty blocks end the file
	const uint groups = pictureDataSize() / 64;
	Common::Array<byte> scratch;

	for (uint pos = 0; pos < _data.size() && anyByteSet(_data, pos, 4 * kFileBlockSize);) {
		const uint used = unpack(&_data[pos], _data.size() - pos, scratch, groups);
		const uint size = (used + kFileBlockSize - 1) / kFileBlockSize * kFileBlockSize;
		Entry e = { pos, size };
		_index.push_back(e);
		pos += size;
	}
}

void PictureFile::readFileTable() {
	// Four bytes a picture: first block, word within it, length (word); a zero ends the table
	for (uint pos = 0; pos + 4 <= MIN<uint>(kFileBlockSize, _data.size()) && _data[pos]; pos += 4) {
		const uint32 offset = _data[pos] * kFileBlockSize + _data[pos + 1] * 2;
		const uint32 size = READ_LE_UINT16(&_data[pos + 2]);
		if (offset + size > _data.size())
			break;
		Entry e = { offset, size };
		_index.push_back(e);
	}
}

uint PictureFile::unpack(const byte *src, uint srcSize, Common::Array<byte> &dst, uint groups) {
	// Groups of 64 bytes: a mask of rows, then for each row a mask of bytes; zero bytes
	// are not stored
	uint pos = 0;
	dst.clear();
	dst.resize(groups * 64);
	byte *out = dst.empty() ? nullptr : &dst[0];

	for (uint g = 0; g < groups && pos < srcSize; ++g, out += 64) {
		const byte rowMask = src[pos++];
		if (!rowMask)
			continue;

		for (uint row = 0; row < 8; ++row) {
			if (!(rowMask & (0x80 >> row)))
				continue;

			const byte byteMask = (pos < srcSize) ? src[pos] : 0;
			++pos;
			for (uint col = 0; col < 8; ++col) {
				if (byteMask & (0x80 >> col)) {
					out[row * 8 + col] = (pos < srcSize) ? src[pos] : 0;
					++pos;
				}
			}
		}
	}

	return pos;
}

bool PictureFile::unpackRuns(const byte *src, uint srcSize, Common::Array<byte> &dst) {
	// The unpacked size, then streams, each with every count-th byte. A stream begins
	// with 0x80 + 16 * number + count and ends with 0
	dst.clear();
	if (srcSize < 3)
		return false;
	dst.resize(READ_LE_UINT16(src));

	const uint count = src[2] & 15;
	uint pos = 2;
	for (uint stream = 0; stream < count; ++stream) {
		if (pos >= srcSize || src[pos++] != (0x80 | stream << 4 | count))
			return false;

		uint out = stream;
		while (pos < srcSize && src[pos]) {
			const bool repeated = (src[pos] & 0x80) != 0;
			const uint length = src[pos++] & 0x7f;
			const uint used = repeated ? 1 : length;
			if (pos + used > srcSize)
				return false;
			for (uint i = 0; i < length; ++i, out += count) {
				if (out >= dst.size())
					return false;
				dst[out] = src[pos + (repeated ? 0 : i)];
			}
			pos += used;
		}
		++pos;
	}

	return count != 0;
}

void PictureFile::loadC64(const byte *record, TileImage &image) const {
	// The tiles, then four bits of colour for each, high half first
	const uint count = _cols * _rows;
	const byte *colours = record + count * kC64TileSize;

	for (uint tile = 0; tile < count; ++tile) {
		const byte pair = colours[tile / 2];
		decodeTileC64(record + tile * kC64TileSize, (tile & 1) ? pair & 15 : pair >> 4,
			image.getBasePtr((tile % _cols) * _tileW, (tile / _cols) * _tileH), image.width());
	}
}

bool PictureFile::loadRuns(const byte *src, uint srcSize, TileImage &image) const {
	// Three words, the last two the places of the cells and of the tiles
	Common::Array<byte> cells, tiles;
	const uint count = _cols * _rows;
	if (srcSize < 6)
		return false;
	const uint cellsPos = READ_LE_UINT16(src + 2), tilesPos = READ_LE_UINT16(src + 4);
	if (cellsPos > srcSize || !unpackRuns(src + cellsPos, srcSize - cellsPos, cells) ||
			tilesPos > srcSize || !unpackRuns(src + tilesPos, srcSize - tilesPos, tiles) ||
			cells.size() < 2 + count * 2)
		return false;

	// The number of tiles, two colours all cells share, then a tile and a colour for each cell
	image.create(_cols, _rows, _tileW, _tileH);
	for (uint i = 0; i < count; ++i) {
		const byte *cell = &cells[2 + i * 2];
		const byte colours[4] = { 0, (byte)(cells[1] >> 4), (byte)(cells[1] & 15), (byte)(cell[1] & 15) };
		const uint tile = cell[0] * kC64TileSize;
		if (tile + kC64TileSize <= tiles.size())
			decodeTileWide(&tiles[tile], colours,
				image.getBasePtr((i % _cols) * _tileW, (i / _cols) * _tileH), image.width());
	}

	return true;
}

bool PictureFile::load(uint id, TileImage &image) const {
	if (id < 1 || id > _index.size())
		return false;

	const Entry &e = _index[id - 1];
	const byte *src = &_data[e.offset];
	uint srcSize = MIN<uint>(e.size, _data.size() - e.offset);
	Common::Array<byte> unpacked;

	if (_packing == kPicturesPackedRuns)
		return loadRuns(src, srcSize, image);

	if (_packing != kPicturesPlain) {
		unpack(src, srcSize, unpacked, pictureDataSize() / 64);
		src = &unpacked[0];
		srcSize = unpacked.size();
	}

	image.create(_cols, _rows, _tileW, _tileH);
	if (_layout == kPixelsC64) {
		loadC64(src, image);
		return true;
	}

	const uint tileBytes = tileDataSize(_tileH, _planes);

	for (uint tile = 0; tile < (uint)_cols * _rows; ++tile) {
		const uint offset = tile * tileBytes;
		decodeTile(src + MIN(offset, srcSize), (offset < srcSize) ? srcSize - offset : 0,
			image.getBasePtr((tile % _cols) * _tileW, (tile / _cols) * _tileH),
			image.width(), _tileW, _tileH, _planes);
	}

	return true;
}

} // End of namespace Wizardry
