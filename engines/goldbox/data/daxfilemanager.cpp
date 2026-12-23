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

#include "goldbox/data/daxfilemanager.h"
#include "common/debug.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "goldbox/data/daxresourcefile.h"
#include "goldbox/data/format/dax_format.h"

namespace Goldbox {
namespace Data {

namespace {

struct FamilyInfo {
    const char *pattern;
    ContentType type;
};

// By DaxFamily.
const FamilyInfo kFamilyInfo[] = {
    { "8x8d%d", ContentType::TILE },
    { "bacpac", ContentType::TILE },
    { "bigpic%d", ContentType::PIC },
    { "body%d", ContentType::PIC },
    { "cbody", ContentType::CTILE },
    { "chead", ContentType::CTILE },
    { "comspr", ContentType::CTILE },
    { "cpic%d", ContentType::CTILE },
    { "dungcom", ContentType::TILE },
    { "ecl%d", ContentType::ECL },
    { "final%d", ContentType::EGAPIC },
    { "geo%d", ContentType::GEO },
    { "head%d", ContentType::PIC },
    { "item%d", ContentType::ITEM },
    { "mon%dcha", ContentType::CHARACTER },
    { "mon%ditm", ContentType::ITEM },
    { "mon%dspc", ContentType::SPELL },
    { "pic%d", ContentType::EGAPIC },
    { "randcom", ContentType::TILE },
    { "sky", ContentType::PIC },
    { "sound", ContentType::MUSIC },
    { "sprit%d", ContentType::SPRIT },
    { "sqrpaci", ContentType::TILE },
    { "tiles", ContentType::PIC },
    { "title", ContentType::PIC },
    { "walldef%d", ContentType::WALLDEF },
    { "wildcom", ContentType::TILE }
};

static_assert(ARRAYSIZE(kFamilyInfo) == (int)DaxFamily::kCount,
        "one entry per DAX family");

const uint kRecentBlocks = 16;

uint32 cacheKey(DaxFamily family, uint fileIndex, uint8 blockId) {
    return (uint32)family << 16 | (uint32)(fileIndex & 0xFF) << 8 | blockId;
}

} // namespace

DaxFileManager::DaxFileManager(Common::Platform platform) :
    _format(DaxFormat::create(platform)) {
}

DaxFileManager::~DaxFileManager() {
    clear();
}

void DaxFileManager::setFamilies(const Family *families, uint count) {
    clear();
    for (uint i = 0; i < count; ++i) {
        const DaxFamily family = families[i].family;
        const uint16 dosAreas = families[i].dosAreas;
        Common::Array<Common::Path> paths;
        _format->familyFiles(kFamilyInfo[(int)family].pattern, dosAreas, paths);

        // DOS names one file per area, in area order; other platforms join
        // the areas into one file, which then has no area.
        Common::Array<uint8> areas;
        for (uint8 area = 1; area < 16; ++area) {
            if (dosAreas & (1 << area))
                areas.push_back(area);
        }
        const bool perArea = !areas.empty() && paths.size() == areas.size();

        for (uint f = 0; f < paths.size(); ++f) {
            DaxResourceFile file;
            if (!file.open(paths[f], *_format)) {
                warning("DaxFileManager: missing file %s",
                        paths[f].toString(Common::Path::kNativeSeparator).c_str());
                continue;
            }
            FileIndex index;
            index.path = paths[f];
            index.area = perArea ? areas[f] : 0;
            index.headers = file.getHeaderContainer().getHeaders();
            file.close();
            _files[(int)family].push_back(index);
        }
    }
}

bool DaxFileManager::find(DaxFamily family, uint8 area, uint8 blockId,
        uint &fileIndex, uint &headerIndex) const {
    const Common::Array<FileIndex> &files = _files[(int)family];
    // The area's own file first, then the first file that has the id.
    for (int pass = (area ? 0 : 1); pass < 2; ++pass) {
        for (uint f = 0; f < files.size(); ++f) {
            if (pass == 0 && files[f].area != area)
                continue;
            for (uint h = 0; h < files[f].headers.size(); ++h) {
                if (files[f].headers[h].id == blockId) {
                    fileIndex = f;
                    headerIndex = h;
                    return true;
                }
            }
        }
    }
    return false;
}

DaxBlockPtr DaxFileManager::readBlock(DaxFamily family, uint fileIndex,
        uint headerIndex) {
    const FileIndex &index = _files[(int)family][fileIndex];
    const DaxHeader &header = index.headers[headerIndex];
    const uint32 key = cacheKey(family, fileIndex, header.id);

    if (_live.contains(key)) {
        DaxBlockPtr held = _live[key].lock();
        if (held)
            return held;
    }

    DaxResourceFile file;
    if (!file.open(index.path, *_format)) {
        warning("DaxFileManager: can't open %s",
                index.path.toString(Common::Path::kNativeSeparator).c_str());
        return DaxBlockPtr();
    }
    DaxBlockPtr block(file.loadBlock(header, kFamilyInfo[(int)family].type));
    file.close();
    if (!block)
        return block;

    _live[key] = Common::WeakPtr<DaxBlock>(block);
    if (_recent.size() < kRecentBlocks) {
        _recent.push_back(block);
    } else {
        _recent[_recentNext] = block;
        _recentNext = (_recentNext + 1) % kRecentBlocks;
    }
    return block;
}

DaxBlockPtr DaxFileManager::load(DaxFamily family, uint8 blockId) {
    return loadFromArea(family, _area, blockId);
}

DaxBlockPtr DaxFileManager::loadFromArea(DaxFamily family, uint8 area,
        uint8 blockId) {
    uint fileIndex, headerIndex;
    if (find(family, area, blockId, fileIndex, headerIndex))
        return readBlock(family, fileIndex, headerIndex);

    uint8 target;
    if (_format->aliasBlock(kFamilyInfo[(int)family].pattern, blockId, target)
            && find(family, area, target, fileIndex, headerIndex))
        return readBlock(family, fileIndex, headerIndex);
    return DaxBlockPtr();
}

bool DaxFileManager::hasBlock(DaxFamily family, uint8 blockId) const {
    uint fileIndex, headerIndex;
    if (find(family, 0, blockId, fileIndex, headerIndex))
        return true;
    uint8 target;
    return _format->aliasBlock(kFamilyInfo[(int)family].pattern, blockId, target)
            && find(family, 0, target, fileIndex, headerIndex);
}

Common::Array<uint8> DaxFileManager::getBlockIds(DaxFamily family) const {
    Common::Array<uint8> ids;
    bool seen[256] = { false };
    const Common::Array<FileIndex> &files = _files[(int)family];
    for (uint f = 0; f < files.size(); ++f) {
        for (uint h = 0; h < files[f].headers.size(); ++h) {
            const uint8 id = files[f].headers[h].id;
            if (!seen[id]) {
                seen[id] = true;
                ids.push_back(id);
            }
        }
    }
    return ids;
}

ContentType DaxFileManager::getContentType(DaxFamily family) const {
    return kFamilyInfo[(int)family].type;
}

Common::String DaxFileManager::familyName(DaxFamily family) {
    Common::String name(kFamilyInfo[(int)family].pattern);
    const size_t pos = name.find("%d");
    if (pos != Common::String::npos)
        name.erase(pos, 2);
    name.toUppercase();
    return name;
}

bool DaxFileManager::familyByName(const Common::String &name,
        DaxFamily &family) {
    for (int i = 0; i < (int)DaxFamily::kCount; ++i) {
        if (familyName((DaxFamily)i).equalsIgnoreCase(name)) {
            family = (DaxFamily)i;
            return true;
        }
    }
    return false;
}

void DaxFileManager::clear() {
    for (int i = 0; i < (int)DaxFamily::kCount; ++i)
        _files[i].clear();
    _live.clear();
    _recent.clear();
    _recentNext = 0;
}

} // namespace Data
} // namespace Goldbox
