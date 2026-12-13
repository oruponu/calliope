#include "model/MidiSequence.h"
#include "support/TrackContentTestHelpers.h"
#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using TrackContentTest::clipOf;
using TrackContentTest::eventsOf;
using TrackContentTest::notesOf;

namespace
{
struct RecordingListener : MidiSequence::Listener
{
    std::vector<std::string> calls;

    void notesChanged(int trackIndex) override { calls.push_back("notes " + std::to_string(trackIndex)); }
    void tracksChanged() override { calls.push_back("tracks"); }
    void tempoChanged() override { calls.push_back("tempo"); }
    void timelineMetadataChanged() override { calls.push_back("metadata"); }
    void sequenceReset() override { calls.push_back("reset"); }
};

const MidiNote note{60, 100, 0, 480};
} // namespace

TEST_CASE("adding, inserting and removing tracks each notify tracksChanged once", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addListener(&listener);

    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const MidiTrack saved = seq.getTrack(0);
    seq.removeTrack(0);
    seq.insertTrack(0, saved);

    CHECK(listener.calls == std::vector<std::string>{"tracks", "tracks", "tracks"});
}

TEST_CASE("each track property setter notifies tracksChanged once", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const TrackId other = seq.addTrack(TrackContentTest::trackWithEmptyClip()).getId();
    seq.addListener(&listener);

    seq.setTrackMuted(0, true);
    seq.setTrackSolo(0, true);
    seq.setTrackName(0, "Lead");
    seq.setTrackChannel(0, 2);
    seq.setTrackOutputDestination(0, MidiTrack::OutputDestination::None);
    seq.setTrackRouteTarget(0, other);
    seq.setTrackPluginAssignment(0, std::make_shared<const PluginAssignment>(PluginAssignment{"<PLUGIN/>", {}}));

    CHECK(listener.calls == std::vector<std::string>(7, "tracks"));
    CHECK(seq.getTrack(0).isMuted());
    CHECK(seq.getTrack(0).isSolo());
    CHECK(seq.getTrack(0).getName() == "Lead");
    CHECK(seq.getTrack(0).getChannel() == 2);
    CHECK(seq.getTrack(0).getOutputDestination() == MidiTrack::OutputDestination::None);
}

TEST_CASE("track property setters given the current value do not notify", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);
    const MidiTrack track = seq.getTrack(0);

    seq.setTrackMuted(0, track.isMuted());
    seq.setTrackSolo(0, track.isSolo());
    seq.setTrackName(0, track.getName());
    seq.setTrackChannel(0, track.getChannel());
    seq.setTrackOutputDestination(0, track.getOutputDestination());
    seq.setTrackRouteTarget(0, track.getRouteTarget());
    seq.setTrackPluginAssignment(0, track.getPluginAssignment());

    CHECK(listener.calls.empty());
}

TEST_CASE("note edits notify notesChanged with the track index", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    seq.addNote(clipOf(seq, 1), note);
    seq.insertNote(clipOf(seq, 1), 0, {62, 100, 0, 480});
    seq.setNote(clipOf(seq, 1), 1, {64, 90, 480, 240});
    seq.removeNote(clipOf(seq, 1), 0);

    CHECK(listener.calls == std::vector<std::string>(4, "notes 1"));
    REQUIRE(notesOf(seq.getTrack(1)).size() == 1);
    CHECK(notesOf(seq.getTrack(1))[0].noteNumber == 64);
    CHECK(notesOf(seq.getTrack(1))[0].velocity == 90);
    CHECK(notesOf(seq.getTrack(1))[0].startTick == 480);
    CHECK(notesOf(seq.getTrack(1))[0].duration == 240);
}

TEST_CASE("setting tempo changes notifies tempoChanged", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addListener(&listener);

    seq.setTempoChanges({{0, 90.0}});

    CHECK(listener.calls == std::vector<std::string>{"tempo"});
}

TEST_CASE("setting time signatures, key signatures and chords notifies timelineMetadataChanged",
          "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addListener(&listener);

    seq.setTimeSignatureChanges({{0, 3, 4}});
    seq.setKeySignatureChanges({{0, 2, false}});
    seq.setChordChanges({ChordChange::noChord(0)});

    CHECK(listener.calls == std::vector<std::string>(3, "metadata"));
}

TEST_CASE("a batch holds notifications until it ends", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.setTrackMuted(0, true);
        seq.addNote(clipOf(seq, 0), note);
        CHECK(listener.calls.empty());
    }

    CHECK(listener.calls == std::vector<std::string>{"tracks", "notes 0"});
}

TEST_CASE("a batch notifies each kind once in a fixed order", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.setChordChanges({ChordChange::noChord(0)});
        seq.setTempoChanges({{0, 90.0}});
        seq.addNote(clipOf(seq, 0), note);
        seq.setTrackMuted(0, true);
        seq.setTempoChanges({{0, 100.0}});
        seq.setTrackSolo(0, true);
    }

    CHECK(listener.calls == std::vector<std::string>{"tracks", "notes 0", "tempo", "metadata"});
}

TEST_CASE("a batch that changes notes in one track passes that track's index", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.addNote(clipOf(seq, 1), note);
        seq.addNote(clipOf(seq, 1), note);
    }

    CHECK(listener.calls == std::vector<std::string>{"notes 1"});
}

TEST_CASE("a batch that changes notes in two tracks passes -1", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.addNote(clipOf(seq, 0), note);
        seq.addNote(clipOf(seq, 1), note);
    }

    CHECK(listener.calls == std::vector<std::string>{"notes -1"});
}

TEST_CASE("a batch that changes notes and removes a track passes -1", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.addNote(clipOf(seq, 1), note);
        seq.removeTrack(0);
    }

    CHECK(listener.calls == std::vector<std::string>{"tracks", "notes -1"});
}

TEST_CASE("nested batches notify only when the outermost batch ends", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch outer(seq);
        {
            MidiSequence::ChangeBatch inner(seq);
            seq.setTrackMuted(0, true);
        }
        CHECK(listener.calls.empty());
        seq.setTrackSolo(0, true);
    }

    CHECK(listener.calls == std::vector<std::string>{"tracks"});
}

TEST_CASE("replacing contents notifies sequenceReset once", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addListener(&listener);

    SequenceContents contents;
    contents.tracks.emplace_back();
    contents.tracks.emplace_back();
    seq.replaceContents(std::move(contents));

    CHECK(listener.calls == std::vector<std::string>{"reset"});
    CHECK(seq.getNumTracks() == 2);
}

TEST_CASE("replacing contents inside a batch notifies only sequenceReset", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    {
        MidiSequence::ChangeBatch batch(seq);
        seq.setTrackMuted(0, true);
        seq.replaceContents({});
        seq.setTempoChanges({{0, 90.0}});
    }

    CHECK(listener.calls == std::vector<std::string>{"reset"});
}

TEST_CASE("replacing contents renumbers route targets and drops unknown ones", "[model][sequence]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());

    MidiSequence source;
    source.addTrack(TrackContentTest::trackWithEmptyClip());
    source.addTrack(TrackContentTest::trackWithEmptyClip());
    source.addTrack(TrackContentTest::trackWithEmptyClip());
    source.setTrackRouteTarget(0, source.getTrack(1).getId());
    source.setTrackRouteTarget(1, source.getTrack(2).getId());

    SequenceContents contents;
    contents.tracks = {source.getTrack(0), source.getTrack(1)};
    seq.replaceContents(std::move(contents));

    REQUIRE(seq.getNumTracks() == 2);
    CHECK(seq.getTrack(0).getRouteTarget() == std::optional<TrackId>{seq.getTrack(1).getId()});
    CHECK_FALSE(seq.getTrack(1).getRouteTarget().has_value());
}

TEST_CASE("inserting and removing an event each notify notesChanged for its track", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    seq.insertEvent(clipOf(seq, 1), 0, {.type = MidiEvent::Type::ControlChange, .tick = 0, .data1 = 7, .data2 = 100});
    seq.removeEvent(clipOf(seq, 1), 0);

    CHECK(listener.calls == std::vector<std::string>{"notes 1", "notes 1"});
    CHECK(eventsOf(seq.getTrack(1)).empty());
}

TEST_CASE("setting events notifies notesChanged for the track", "[model][notification]")
{
    RecordingListener listener;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addListener(&listener);

    seq.setEvents(clipOf(seq, 1), {{.type = MidiEvent::Type::ControlChange, .tick = 0, .data1 = 7, .data2 = 100}});

    CHECK(listener.calls == std::vector<std::string>{"notes 1"});
    CHECK(eventsOf(seq.getTrack(1)).size() == 1);
}
