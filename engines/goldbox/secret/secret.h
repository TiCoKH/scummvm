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

#ifndef GOLDBOX_SECRET_SECRET_H
#define GOLDBOX_SECRET_SECRET_H

#include "goldbox/engine.h"

namespace Goldbox {
namespace Secret {

namespace Views {
struct Views;
}

/**
 * Secret of the Silver Blades (DOS v1.3). So far: its files, the title
 * pictures and the credits.
 */
class SecretEngine : public Goldbox::Engine {
public:
	SecretEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~SecretEngine() override;

	// There is no game to save yet.
	bool hasFeature(EngineFeature f) const override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

protected:
	GUI::Debugger *getConsole() override;
	bool initializeGameData() override;
	bool loadGameAssets() override;
	bool initializeRuntimeSystems() override;

private:
	Views::Views *_views = nullptr;
};

// Referenced by metaengine.cpp, so that static builds link this file and its
// GameFactory::Registrar.
extern int kForceLinkSecret;

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_H
