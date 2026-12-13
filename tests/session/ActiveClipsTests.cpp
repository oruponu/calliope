#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include "session/ActiveClips.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>

namespace
{
struct TwoClips
{
    MidiSequence sequence;
    ClipId first{};
    ClipId second{};

    TwoClips()
    {
        MidiTrack track;
        track.addClip(MidiClip{0, 1920, 0, {}});
        track.addClip(MidiClip{5760, 1920, 0, {}});
        sequence.addTrack(std::move(track));
        first = sequence.getTrack(0).getClips()[0].getId();
        second = sequence.getTrack(0).getClips()[1].getId();
    }
};
} // namespace

TEST_CASE("A remembered clip stays active", "[session][clip]")
{
    TwoClips song;
    ActiveClips active;
    active.remember(song.sequence, song.second);
    CHECK(active.resolve(song.sequence, 0, 0) == song.second);
}

TEST_CASE("A gone clip gives way to the one holding the playhead", "[session][clip]")
{
    TwoClips song;
    ActiveClips active;
    const auto gone = song.sequence.addClip(0, MidiClip{9600, 1920, 0, {}});
    active.remember(song.sequence, gone);
    song.sequence.removeClip(gone);
    CHECK(active.resolve(song.sequence, 0, 6000) == song.second);
    CHECK(active.resolve(song.sequence, 0, 0) == song.second);
}

TEST_CASE("Without a clip at the playhead the nearest one is active", "[session][clip]")
{
    TwoClips song;
    CHECK(ActiveClips{}.resolve(song.sequence, 0, 2000) == song.first);
    CHECK(ActiveClips{}.resolve(song.sequence, 0, 5000) == song.second);
    CHECK(ActiveClips{}.resolve(song.sequence, 0, 9000) == song.second);
}

TEST_CASE("A tie in distance goes to the earlier clip", "[session][clip]")
{
    MidiSequence sequence;
    MidiTrack track;
    track.addClip(MidiClip{0, 1920, 0, {}});
    track.addClip(MidiClip{3839, 1920, 0, {}});
    sequence.addTrack(std::move(track));
    CHECK(ActiveClips{}.resolve(sequence, 0, 2879) == sequence.getTrack(0).getClips()[0].getId());
}

TEST_CASE("A track without clips has no active clip", "[session][clip]")
{
    MidiSequence sequence;
    sequence.addTrack();
    CHECK(ActiveClips{}.resolve(sequence, 0, 0) == ClipId{});
}

TEST_CASE("A clip is remembered for its own track, whichever track is active", "[session][clip]")
{
    MidiSequence sequence;
    MidiTrack piano;
    piano.addClip(MidiClip{0, 1920, 0, {}});
    sequence.addTrack(std::move(piano));
    MidiTrack bass;
    bass.addClip(MidiClip{0, 1920, 0, {}});
    bass.addClip(MidiClip{5760, 1920, 0, {}});
    sequence.addTrack(std::move(bass));
    const auto pianoClip = sequence.getTrack(0).getClips()[0].getId();
    const auto laterBassClip = sequence.getTrack(1).getClips()[1].getId();

    ActiveClips active;
    active.remember(sequence, pianoClip);
    active.remember(sequence, laterBassClip);
    CHECK(active.resolve(sequence, 0, 0) == pianoClip);
    CHECK(active.resolve(sequence, 1, 0) == laterBassClip);
}
