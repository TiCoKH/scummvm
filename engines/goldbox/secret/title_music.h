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

#ifndef GOLDBOX_SECRET_TITLE_MUSIC_H
#define GOLDBOX_SECRET_TITLE_MUSIC_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/scummsys.h"

namespace OPL {
class OPL;
}

namespace Goldbox {
namespace Secret {

/**
 * The title song, as the driver in SOUND.DAX plays it on an AdLib card: a
 * voice for each of three tracks, over and over until stop(). The first of
 * the song's four tracks is the PC speaker's version.
 */
class TitleMusic {
public:
	TitleMusic();
	~TitleMusic();

	/** Play the song of a "GLBR" block; false when it is damaged. */
	bool start(const Common::Array<uint8> &data);
	void stop();

private:
	static const int kVoices = 3;
	static const int kInstrumentSize = 12;

	/** What becomes of a track's sounding note at its next event. */
	enum NoteState {
		kNoteRepeats, ///< Cut short: the same note follows
		kNoteEnds,
		kNoteTied,    ///< The next note does not start anew
		kNoteSilent
	};

	struct Track {
		uint32 pos = 0;      ///< Next event
		uint32 time = 0;     ///< When it is due
		uint32 fraction = 0; ///< Time not yet counted, in 1/kTempo ticks
		NoteState state = kNoteSilent;
		bool playing = false;
	};

	bool parse();
	void startTracks();
	void onTimer();
	void runTrack(int voice);
	void playEvent(int voice);
	void silence(int voice);

	void resetChip();
	void setInstrument(int voice);
	void noteOff(int voice);
	void noteOn(int voice, uint8 note);

	Common::ScopedPtr<OPL::OPL> _opl;
	Common::Array<uint8> _data;
	byte _instruments[kVoices][kInstrumentSize];
	uint32 _trackStart[kVoices];
	Track _tracks[kVoices];
	uint32 _ticks = 0;
	int _attenuation = 0; ///< For the music volume, in 0.75 dB
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_TITLE_MUSIC_H
