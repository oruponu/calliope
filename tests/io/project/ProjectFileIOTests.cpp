#include "io/project/ProjectFileIO.h"
#include "support/MidiNoteTestHelpers.h"
#include "support/TrackContentTestHelpers.h"
#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>
#include <vector>

using TrackContentTest::clipOf;
using TrackContentTest::notesOf;

TEST_CASE("a saved project file opens with the same contents", "[io][projectfile]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.setTrackName(0, "Piano");
    seq.addNote(clipOf(seq, 0), {60, 100, 0, 480});
    juce::TemporaryFile temp(".calliope");

    REQUIRE(ProjectFileIO::save(seq, {}, temp.getFile()));
    const auto loaded = ProjectFileIO::load(temp.getFile());

    REQUIRE(loaded);
    REQUIRE(loaded->tracks.size() == 1);
    CHECK(loaded->tracks[0].getName() == "Piano");
    CHECK(notesOf(loaded->tracks[0]) == std::vector<MidiNote>{{60, 100, 0, 480}});
}

TEST_CASE("a file that is not XML does not open", "[io][projectfile]")
{
    juce::TemporaryFile temp(".calliope");
    REQUIRE(temp.getFile().replaceWithText("MThd"));

    CHECK_FALSE(ProjectFileIO::load(temp.getFile()));
}

TEST_CASE("a missing file does not open", "[io][projectfile]")
{
    juce::TemporaryFile temp(".calliope");

    CHECK_FALSE(ProjectFileIO::load(temp.getFile()));
}
