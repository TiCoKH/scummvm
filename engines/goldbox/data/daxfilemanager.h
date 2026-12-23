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

#ifndef GOLDBOX_DATA_DAXFILEMANAGER_H
#define GOLDBOX_DATA_DAXFILEMANAGER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/platform.h"
#include "common/ptr.h"
#include "common/str.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/daxheadercontainer.h"

namespace Goldbox {
namespace Data {

class DaxFormat;

/** The kinds of DAX files; DOS keeps most of them in one file per area. */
enum class DaxFamily : uint8 {
    k8x8d, kBacpac, kBigpic, kBody, kCBody, kCHead, kComSpr, kCPic, kDungcom,
    kEcl, kFinal, kGeo, kHead, kItem, kMonCha, kMonItm, kMonSpc, kPic,
    kRandcom, kSky, kSound, kSprit, kSqrpaci, kTiles, kTitle, kWalldef,
    kWildcom,
    kCount
};

typedef Common::SharedPtr<DaxBlock> DaxBlockPtr;

/**
 * Reads DAX blocks from their files when they are needed, as the original
 * does. Only the block headers of each file are kept; a block lives while a
 * caller holds it, and a few recent ones are kept for repeated draws.
 *
 * DOS has one file per area for most families, and an id can be another
 * resource in another area's file: a block comes from the file of the
 * current game area. Area 0 (or a block that file lacks) takes the first
 * file that has the id, as do the merged files of the other platforms.
 */
class DaxFileManager {
public:
    /** A family a game has, and the DOS areas it has files for. */
    struct Family {
        DaxFamily family;
        uint16 dosAreas; ///< Bit set of DOS area numbers, 0 for one file
    };

    explicit DaxFileManager(Common::Platform platform = Common::kPlatformUnknown);
    ~DaxFileManager();

    /** Platform layout of the DAX files. */
    const DaxFormat &getFormat() const { return *_format; }

    /** Index the game's DAX files; reads their block headers only. */
    void setFamilies(const Family *families, uint count);

    /** The game area whose files are searched first; 0 for none. */
    void setGameArea(uint8 area) { _area = area; }
    uint8 getGameArea() const { return _area; }

    /** A block of the current game area, or nullptr. */
    DaxBlockPtr load(DaxFamily family, uint8 blockId);
    /** A block of the given area's file (0: the first file that has it). */
    DaxBlockPtr loadFromArea(DaxFamily family, uint8 area, uint8 blockId);

    template<class T>
    Common::SharedPtr<T> loadAs(DaxFamily family, uint8 blockId) {
        return load(family, blockId).dynamicCast<T>();
    }

    bool hasBlock(DaxFamily family, uint8 blockId) const;
    /** The ids of a family, of all its files. */
    Common::Array<uint8> getBlockIds(DaxFamily family) const;
    ContentType getContentType(DaxFamily family) const;

    /** "8x8d%d" -> "8X8D": the family's name in the console. */
    static Common::String familyName(DaxFamily family);
    static bool familyByName(const Common::String &name, DaxFamily &family);

    /** Forget the index and the cached blocks. */
    void clear();

private:
    struct FileIndex {
        Common::Path path;
        uint8 area;
        Common::Array<DaxHeader> headers;
    };

    Common::ScopedPtr<DaxFormat> _format;
    Common::Array<FileIndex> _files[(int)DaxFamily::kCount];
    uint8 _area = 0;
    // Blocks still held by a caller, and the last ones loaded.
    Common::HashMap<uint32, Common::WeakPtr<DaxBlock> > _live;
    Common::Array<DaxBlockPtr> _recent;
    uint _recentNext = 0;

    bool find(DaxFamily family, uint8 area, uint8 blockId, uint &fileIndex,
            uint &headerIndex) const;
    DaxBlockPtr readBlock(DaxFamily family, uint fileIndex, uint headerIndex);
};

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_DAXFILEMANAGER_H
