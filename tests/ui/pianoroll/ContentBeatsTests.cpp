#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "ui/pianoroll/ContentBeats.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("an empty sequence shows sixteen beats", "[ui][content]")
{
    CHECK(initialContentBeats(nullptr) == 16);
    MidiSequence sequence;
    CHECK(initialContentBeats(&sequence) == 16);
}

TEST_CASE("content reaches four beats past the latest note end", "[ui][content]")
{
    MidiSequence sequence;
    MidiTrack first;
    first.addClip(MidiClip{0, 0, 0, {{{60, 100, 0, 480 * 30}}, {}}});
    sequence.addTrack(first);
    MidiTrack second;
    second.addClip(MidiClip{0, 0, 0, {{{60, 100, 480 * 20, 480}}, {}}});
    sequence.addTrack(second);
    CHECK(initialContentBeats(&sequence) == 34);
}

TEST_CASE("short content still shows sixteen beats", "[ui][content]")
{
    MidiSequence sequence;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 0, 480}}, {}}});
    sequence.addTrack(track);
    CHECK(initialContentBeats(&sequence) == 16);
}
