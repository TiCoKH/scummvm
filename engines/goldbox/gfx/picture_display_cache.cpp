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

#include "goldbox/gfx/picture_display_cache.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/gfx/menu_animation.h"
#include "goldbox/vm_interface.h"
#include "goldbox/data/daxblock.h"
#include "common/debug.h"
#include "common/system.h"
#include "common/textconsole.h"

namespace Goldbox {
namespace Gfx {

PictureDisplayCache::PictureDisplayCache()
    : _active(false), _headPicId(0xFF), _bodyPicId(0),
      _currentFrame(0),
      _lastFrameTime(0), _animInterval(500) {
}

PictureDisplayCache::~PictureDisplayCache() {
}

void PictureDisplayCache::clear() {
    _active = false;
    _bigPicture = false;
    _headPicId = 0xFF;
    _bodyPicId = 0;
    _headPic.reset();
    _bodyPic.reset();
    _headFrames.clear();
    _frameDelays.clear();
    _currentFrame = 0;
    _lastFrameTime = 0;
}

void PictureDisplayCache::load(uint8 headPicId, uint8 bodyPicId) {
    _bigPicture = false;
    _headPicId = headPicId;
    _bodyPicId = bodyPicId;
    _headPic.reset();
    _bodyPic.reset();
    _headFrames.clear();
    _frameDelays.clear();
    _currentFrame = 0;
    _lastFrameTime = 0;

    if (headPicId == 0xFF) {
        // Scene picture from PIC DAX (EGAPIC/DaxBlockSprit format).
        Data::DaxBlockPtr rawBlock = VmInterface::loadDax(::Goldbox::Data::DaxFamily::kPic, bodyPicId);
        Data::DaxBlockSprit *spritBlock = rawBlock
            ? dynamic_cast<Data::DaxBlockSprit *>(rawBlock.get()) : nullptr;
        if (spritBlock && spritBlock->frameCount() >= 1) {
            for (int i = 0; i < spritBlock->frameCount(); ++i) {
                Pic *frame = Pic::readEgaPicFrame(spritBlock, i);
                if (frame)
                    _headFrames.push_back(Common::SharedPtr<Pic>(frame));
                else
                    break;
            }
            _frameDelays = picFrameDelaysMs(*spritBlock, bodyPicId,
                (int)_headFrames.size());
            _headFrames.resize(_frameDelays.size());
        }
    } else {
        // Portrait from HEAD DAX (DaxBlockPic format).
        Data::DaxBlockPtr rawBlock = VmInterface::loadDax(::Goldbox::Data::DaxFamily::kHead, headPicId);
        Data::DaxBlockPic *block = rawBlock
            ? dynamic_cast<Data::DaxBlockPic *>(rawBlock.get()) : nullptr;
        if (block) {
            const int frames = (block->frameCount > 1) ? block->frameCount : 1;
            for (int i = 0; i < frames; ++i) {
                Pic *frame = Pic::readFrame(block, i);
                if (frame)
                    _headFrames.push_back(Common::SharedPtr<Pic>(frame));
                else
                    break;
            }
        }

        // Body from BODY DAX (DaxBlockPic format).
        Data::DaxBlockPtr bodyRaw = VmInterface::loadDax(::Goldbox::Data::DaxFamily::kBody, bodyPicId);
        Data::DaxBlockPic *bodyBlock = bodyRaw
            ? dynamic_cast<Data::DaxBlockPic *>(bodyRaw.get()) : nullptr;
        if (bodyBlock)
            _bodyPic.reset(Pic::read(bodyBlock));
    }

    if (!_headFrames.empty()) {
        _headPic = _headFrames[0];
        _lastFrameTime = g_system->getMillis();
    }

    _active = (_headPic.get() != nullptr);
    if (!_active) {
        debug(3, "PictureDisplayCache::load: failed to load head=%u body=%u",
            (unsigned)headPicId, (unsigned)bodyPicId);
    }
}

void PictureDisplayCache::loadBigPicture(uint8 picId) {
    clear();
    _bodyPicId = picId;
    Data::DaxBlockPtr rawBlock = VmInterface::loadDax(
        ::Goldbox::Data::DaxFamily::kBigpic, picId);
    Data::DaxBlockPic *block = rawBlock
        ? dynamic_cast<Data::DaxBlockPic *>(rawBlock.get()) : nullptr;
    if (block)
        _headPic.reset(Pic::read(block));
    _active = _bigPicture = (_headPic.get() != nullptr);
    if (!_active)
        warning("BIGPIC block %u not found", (unsigned)picId);
}

const Pic *PictureDisplayCache::currentHeadFrame() const {
    if (_headFrames.empty())
        return _headPic.get();
    return _headFrames[_currentFrame].get();
}

bool PictureDisplayCache::tickAnimation(uint32 intervalMs) {
    if (!advanceMenuAnimation(_currentFrame, _lastFrameTime,
            g_system->getMillis(), _headFrames.size(), _frameDelays,
            intervalMs))
        return false;

    _headPic = _headFrames[_currentFrame];
    return true;
}

bool PictureDisplayCache::tickAnimation() {
    return tickAnimation(_animInterval);
}

} // namespace Gfx
} // namespace Goldbox
