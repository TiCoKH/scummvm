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
#ifndef WIZARDRY_RESOURCES_RELEASE_READER_H
#define WIZARDRY_RESOURCES_RELEASE_READER_H

#include "common/str.h"
#include "wizardry/profile.h"

namespace Wizardry {

class CharSet;
class MessageData;
class ScenarioFile;
class TileRenderer;
class WideFont;
struct TileImage;

/** What the text of a release needs besides its messages */
struct TextSetup {
	enum {
		kTitleFirst = 2018,   ///< message of the title's first line, TitleScreens::kTitleFirst
		kTitleLines = 5
	};

	const WideFont *wideFont = nullptr;   ///< two-byte characters the character set does not have
	bool twoByte = false;                 ///< the text holds two-byte (Shift-JIS) characters
	bool kana = false;                    ///< the kana or kanji text is shown
	Common::String titleLines[kTitleLines];   ///< the title's lines, from the ASCII text
};

/**
 * Reads the files of one kind of release, and knows what its machine
 * does with them. There is a class for each kind; the rest of the engine
 * asks this one rather than which platform it runs on.
 */
class ReleaseReader {
protected:
	const Profile &_profile;

public:
	explicit ReleaseReader(const Profile &profile) : _profile(profile) {}
	virtual ~ReleaseReader() {}

	const Profile &profile() const { return _profile; }

	/** @returns false if the set's glyphs cannot be read */
	virtual bool openCharSet(const GfxSet &gfx, CharSet &charset) const;

	/** Whether the game options choose the "400" set over the "200" one */
	virtual bool prefersHighSet() const = 0;

	/** Sets the colours the game options choose */
	virtual void setColours(TileRenderer &renderer) const {}

	/** Whether the machine beeps with its speaker, as the original does */
	virtual bool hasSpeaker() const { return true; }

	/** Whether the title is built as the original program builds it */
	virtual bool hasOriginalTitle() const { return true; }

	/**
	 * Opens the messages in the language the game options ask for. Calls
	 * error() if they cannot be read.
	 */
	virtual void openText(MessageData &messages, TextSetup &setup);

	/** @returns false if the scenario is missing or not of the kind expected */
	virtual bool openScenario(ScenarioFile &scenario) const;

	/** @returns false if the set has no title picture */
	virtual bool openTitle(const GfxSet &gfx, TileImage &image) const = 0;
};

/** The IBM-PC releases */
class IbmReader : public ReleaseReader {
public:
	explicit IbmReader(const Profile &profile) : ReleaseReader(profile) {}

	bool prefersHighSet() const override;
	void setColours(TileRenderer &renderer) const override;
	bool openTitle(const GfxSet &gfx, TileImage &image) const override;
};

/** The NEC PC-98 releases: kana and kanji text, Shift-JIS */
class Pc98Reader : public ReleaseReader {
private:
	WideFont *_kanjiFont = nullptr;

public:
	explicit Pc98Reader(const Profile &profile) : ReleaseReader(profile) {}
	~Pc98Reader() override;

	bool prefersHighSet() const override;
	void openText(MessageData &messages, TextSetup &setup) override;
	bool openTitle(const GfxSet &gfx, TileImage &image) const override;
};

ReleaseReader *createReleaseReader(const Profile &profile);

} // End of namespace Wizardry

#endif
