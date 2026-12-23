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

#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/gfx/first_person_renderer.h"
#include "goldbox/gfx/viewport_background.h"
#include "goldbox/gfx/area_map_cache.h"
#include "goldbox/gfx/encounter_sprite_cache.h"
#include "goldbox/gfx/picture_display_cache.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/vm_interface.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/classic/views/dialogs/in_game_main_screen_dialog.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/runtime/runtime_exchange.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

InGameMainScreenDialog::InGameMainScreenDialog(const Common::String &name)
	: Dialog(name) {
	setBounds(Window(0, 0, 39, 24));
}

void InGameMainScreenDialog::setDrawMode(DrawMode mode) {
	if (_mode == mode)
		return;

	_mode = mode;
	redraw();
}

uint8 InGameMainScreenDialog::effectiveMapTypeFromRuntime() const {
	if (!::Goldbox::Classic::g_engine)
		return (_mode == kModeWilderness) ? 2 : 1;

	const RuntimeExchange *exchange =
		::Goldbox::Classic::g_engine->getRuntimeExchange();
	if (!exchange)
		return (_mode == kModeWilderness) ? 2 : 1;

	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!exchange->captureMapSnapshot(snapshot) || !snapshot.valid)
		return (_mode == kModeWilderness) ? 2 : 1;

	uint8 mapType = snapshot.mapType;
	if (snapshot.indoorMode)
		mapType = 1;

	return mapType;
}

void InGameMainScreenDialog::drawMap3dIfNeeded(Surface &s) {
	if (_mode != kModeDungeon && _mode != kModeWilderness
			&& _mode != kModeCombat && _mode != kModeCamping
			&& _mode != kModeShop && _mode != kModeAfterCombat)
		return;

	if (!::Goldbox::Classic::g_engine)
		return;

	// Some platforms change palette with what the viewport shows: the 3D
	// view (DisplayMapView), pictures (EclPicture) or portraits
	// (DisplayPortrait). Combat keeps the combat palette.
	auto setPalette = [this](::Goldbox::Gfx::GfxBackend::PaletteMode mode) {
		if (_mode != kModeCombat)
			::Goldbox::g_engine->getGfx().setPaletteMode(mode);
	};

	// Camping mode: draw picture from PictureDisplayCache (PIC 29 campfire).
	if (_mode == kModeCamping) {
		const ::Goldbox::Gfx::PictureDisplayCache &picCache =
			::Goldbox::Classic::g_engine->getPictureDisplayCache();
		const ::Goldbox::Gfx::Pic *headPic = picCache.currentHeadFrame();
		if (headPic) {
			const int vpX = 3 * FONT_W;
			const int vpY = 3 * FONT_H;
			setPalette(::Goldbox::Gfx::GfxBackend::kPalettePicture);
			headPic->draw(&s, vpX, vpY);
			return;
		}
	}

	// Shop/AfterCombat: draw portrait from PictureDisplayCache
	// (loaded by ECL PICTURE opcode before ENCOUNTER, preserved by VM yield).
	if (_mode == kModeShop || _mode == kModeAfterCombat) {
		const ::Goldbox::Gfx::PictureDisplayCache &picCache =
			::Goldbox::Classic::g_engine->getPictureDisplayCache();
		if (picCache.isActive()) {
			const int vpX = 3 * FONT_W;
			const int vpY = 3 * FONT_H;
			setPalette(picCache.bodyPic() ? ::Goldbox::Gfx::GfxBackend::kPaletteNormal : ::Goldbox::Gfx::GfxBackend::kPalettePicture);
			if (picCache.currentHeadFrame())
				picCache.currentHeadFrame()->draw(&s, vpX, vpY);
			if (picCache.bodyPic())
				picCache.bodyPic()->draw(&s, vpX, vpY + 5 * FONT_H);
		}
		return;
	}

	::Goldbox::RuntimeMapSnapshot snapshot;
	const RuntimeExchange *exchange =
		::Goldbox::Classic::g_engine->getRuntimeExchange();
	if (!exchange || !exchange->captureMapSnapshot(snapshot) || !snapshot.valid)
		return;

	uint16 mapX = snapshot.dungeonPos.x;
	uint16 mapY = snapshot.dungeonPos.y;
	uint8 mapDir = snapshot.dungeonDir;
	const uint8 effectiveType = effectiveMapTypeFromRuntime();

	if (effectiveType == 1) {
		// Check if area map mode is active.
		InGameView *igv = dynamic_cast<InGameView *>(
			::Goldbox::Classic::g_engine->findView("InGame"));
		if (igv && igv->isAreaMapMode()) {
			const Gfx::AreaMapCache &areaMap =
				::Goldbox::Classic::g_engine->getAreaMapCache();
			if (areaMap.isBuilt()) {
				setPalette(::Goldbox::Gfx::GfxBackend::kPaletteView3D);
				areaMap.drawViewport(s, (int)mapX, (int)mapY, mapDir,
					::Goldbox::Classic::g_engine->getTileCache());
				return;
			}
		}

		Common::SharedPtr<Data::DaxBlockGeo> geo =
			::Goldbox::Classic::g_engine->getActiveGeoBlock();
		if (!geo)
			return;

		// The sky and floor before the walls.
		::Goldbox::Classic::g_engine->drawViewBackdrop(s, mapDir);

		// Rendering priority:
		// 1. EncounterSpriteCache (SPRITE_START/ADVANCE) -> 3D + sprite overlay
		// 2. PictureDisplayCache (PICTURE opcode) -> portrait replaces 3D
		// 3. Neither -> normal 3D world
		const ::Goldbox::Gfx::EncounterSpriteCache &spriteCache =
			::Goldbox::Classic::g_engine->getEncounterSpriteCache();
		const ::Goldbox::Gfx::PictureDisplayCache &picCache =
			::Goldbox::Classic::g_engine->getPictureDisplayCache();

		if (!spriteCache.isSpriteLoaded() && picCache.isActive()) {
			// PICTURE opcode portrait/scene — replaces 3D view.
			const int vpX = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetX * FONT_W;
			const int vpY = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetY * FONT_H;
			setPalette(picCache.bodyPic() ? ::Goldbox::Gfx::GfxBackend::kPaletteNormal : ::Goldbox::Gfx::GfxBackend::kPalettePicture);
			if (picCache.headPic())
				picCache.headPic()->draw(&s, vpX, vpY);
			if (picCache.bodyPic())
				picCache.bodyPic()->draw(&s, vpX, vpY + 5 * FONT_H);
			return;
		}

		// Renderer expects wire format: cardinal * 2 (0=N,2=E,4=S,6=W).
		const uint8 wireDir = static_cast<uint8>((mapDir & 0x03) * 2);
		setPalette(::Goldbox::Gfx::GfxBackend::kPaletteView3D);
		Gfx::FirstPersonRenderer::draw3dWorld(&s, wireDir,
			(int)mapX, (int)mapY, *geo,
			::Goldbox::Classic::g_engine->getWalldefSlotCache());

		// Draw encounter sprite overlay if active.
		if (spriteCache.isSpriteLoaded() && spriteCache.spritePic()) {
			const ::Goldbox::Gfx::Pic *sprite = spriteCache.spritePic();
			const int vpX = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetX * FONT_W;
			const int vpY = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetY * FONT_H;
			// Sprite xPos/yPos from header are in char units; multiply by 8.
			::Goldbox::Data::DaxBlockPtr rawSp =
				::Goldbox::VmInterface::loadDax(::Goldbox::Data::DaxFamily::kSprit, 
					spriteCache.spriteBlockId());
			::Goldbox::Data::DaxBlockSprit *spBlock = rawSp
				? dynamic_cast< ::Goldbox::Data::DaxBlockSprit *>(rawSp.get()) : nullptr;
			int sprX = vpX, sprY = vpY;
			if (spBlock) {
				const ::Goldbox::Data::DaxBlockSprit::FrameInfo *fi =
					spBlock->frameInfo(static_cast<int>(spriteCache.distance()));
				if (fi) {
					sprX += static_cast<int>(fi->xPos) * FONT_W;
					sprY += static_cast<int>(fi->yPos) * FONT_H;
				}
			}
			sprite->trDraw(&s, sprX, sprY, sprite->getTransparentIndex());
		}
		// Draw head/portrait on top when at distance 0 (adjacent).
		if (spriteCache.isSpriteLoaded() && spriteCache.distance() == 0) {
			const int vpX = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetX * FONT_W;
			const int vpY = ::Goldbox::Gfx::FirstPersonRenderer::k3dViewOffsetY * FONT_H;
			const uint8 headPicId = spriteCache.lastHeadPicId();
			const uint8 bodyPicId = spriteCache.bodyPicId();

			if (headPicId == 0xFF) {
				// Scene picture from PIC DAX (no body/head composite).
				setPalette(::Goldbox::Gfx::GfxBackend::kPalettePicture);
				if (spriteCache.headPic())
					spriteCache.headPic()->draw(&s, vpX, vpY);
			} else {
				// Portrait composite: head at top, body 5 char rows below.
				setPalette(::Goldbox::Gfx::GfxBackend::kPaletteNormal);
				if (spriteCache.headPic())
					spriteCache.headPic()->draw(&s, vpX, vpY);
				::Goldbox::Data::DaxBlockPtr bodyRaw =
					::Goldbox::VmInterface::loadDax(::Goldbox::Data::DaxFamily::kBody, bodyPicId);
				::Goldbox::Data::DaxBlockPic *bodyBlock = bodyRaw
					? dynamic_cast< ::Goldbox::Data::DaxBlockPic *>(bodyRaw.get()) : nullptr;
				if (bodyBlock) {
					Common::SharedPtr< ::Goldbox::Gfx::Pic> bodyPic(
						::Goldbox::Gfx::Pic::read(bodyBlock));
					if (bodyPic)
						bodyPic->draw(&s, vpX, vpY + 5 * FONT_H);
				}
			}
		}
		return;
	}

	if (effectiveType > 1 && effectiveType < 5) {
		setPalette(::Goldbox::Gfx::GfxBackend::kPaletteView3D);
		::Goldbox::Classic::g_engine->drawOverland(s, effectiveType,
			snapshot.wildernessPos);
	}
}

void InGameMainScreenDialog::draw() {
	if (!_isVisible)
		return;

	if (_mode == kModeNone) {
		drawWindow(1, 1, 38, 22);
		return;
	}

	const ::Goldbox::Gfx::PictureDisplayCache *picCache = _mode == kModeDungeon
		&& ::Goldbox::Classic::g_engine
			? &::Goldbox::Classic::g_engine->getPictureDisplayCache() : nullptr;
	if (picCache && picCache->isBigPicture()) {
		drawMainScreenWindows(false);
		Surface screen = getSurface();
		::Goldbox::g_engine->getGfx().setPaletteMode(
			::Goldbox::Gfx::GfxBackend::kPalettePicture);
		picCache->headPic()->draw(&screen, FONT_W, FONT_H);
		return;
	}

	const bool showMiniWindow = (_mode != kModeWilderness);
	drawMainScreenWindows(showMiniWindow);

	Surface s = getSurface();
	drawMap3dIfNeeded(s);
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
