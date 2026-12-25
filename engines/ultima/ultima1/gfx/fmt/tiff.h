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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_TIFF_H
#define ULTIMA_ULTIMA1_GFX_FMT_TIFF_H

#include "common/array.h"
#include "common/endian.h"
#include "common/stream.h"
#include "graphics/surface.h"

#include "common/scummsys.h"
#include "common/str.h"
#include "image/image_decoder.h"

/*-------------------------*/
/* TIFF format definition  */
/*-------------------------*/
#define ID_II	0x4949
#define ID_MM	0x4d4d
#define VERSION	0x2A

/*-------------------------*/
/* for towns  color modes  */
/*-------------------------*/
#define TIFF_NOTSET	0
#define TIFF_16		4
#define TIFF_256	8
#define TIFF_32K	16

#define TIFF_COMPRESSION_NONE	1

#define TIFF_SHORT		3	/* 16-bit unsigned integer */
#define TIFF_LONG		4	/* 32-bit unsigned integer */

/*-------------------------*/
/* FM TOWNS common tags    */
/*-------------------------*/
#define TIFFTAG_IMAGEWIDTH				0x100	/* image width in pixels */
#define TIFFTAG_IMAGELENGTH				0x101	/* image height in pixels */
#define TIFFTAG_BITSPERSAMPLE			0x102	/* bits per channel (sample) */
#define TIFFTAG_COMPRESSION				0x103	/* data compression technique */
#define TIFFTAG_PHOTOMETRIC				0x106	/* photometric interpretation */
#define TIFFTAG_FILLORDER				0x10A	/* data order within a byte */
#define TIFFTAG_STRIPOFFSETS			0x111	/* offsets to data strips */
#define TIFFTAG_SAMPLESPERPIXEL			0x115	/* samples per pixel */
#define TIFFTAG_STRIPBYTECOUNTS			0x117	/* bytes counts for strips */

namespace Common {
class SeekableReadStream;
}

namespace Graphics {
struct Surface;
}

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/**
 * @defgroup image_tiff TIFF decoder (FMTowns specific)
 * @ingroup image
 *
 * @brief Decoder for uncompressed, single-strip FM Towns TIFF images.
 *
 * A single 16-bit grayscale sample denotes packed FM Towns color, not luminance.
 * The little-endian pixel payload is independent of the directory byte order.
 * The surface retains the native B5R5G5 words, including the superimpose bit
 * (bit 15). It has no alpha channel; PixelFormat conversion expands RGB to
 * 8-bit channels without interpreting the superimpose bit as transparency.
 * Indexed surfaces use the engine's active palette; getPalette() is empty.
 * FM Towns 4-bit pixels are low-nibble first, including FillOrder=2 assets.
 * Decoded image storage is limited to 64 MiB.
 *
 * Used in engines:
 * - Ultima 1 (FMTowns)
 * @{
 */

class TIFFDecoder : public Image::ImageDecoder {
public:
	TIFFDecoder();
	virtual ~TIFFDecoder();

	// ImageDecoder API
	void destroy() override;
	bool loadStream(Common::SeekableReadStream &stream) override;
	const Graphics::Surface *getSurface() const override { return _surface; }
	const Graphics::Palette &getPalette() const override { return _palette; }
	uint16 getPaletteColorCount() const { return _palette.size(); }
private:
	struct IFDEntry {
		uint16 tag;
		uint16 type;
		uint32 count;
		uint32 value;
	};
	Common::Array<IFDEntry> _tags;
	Graphics::Surface *_surface;
	uint16 _width;
	uint16 _height;
	byte _bits_per_pixel;
	byte _photometric_int;
	byte _fill_order;
	Graphics::Palette _palette;
	uint32 _offset;
	uint32 _stripByteCount;

	bool loadHeader(Common::SeekableReadStream &stream);
	bool processImageFileDirectory();
	bool loadBitmap(Common::SeekableReadStream &stream);
};
/** @} */
} // End of namespace Gfx
} // End of namespace Ultima1
} // End of namespace Ultima

#endif
