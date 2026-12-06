#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include "model/track/OnlyClip.h"
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <utility>
#include <vector>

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
} // namespace

TEST_CASE("Every added track holds one clip with its own id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
    REQUIRE(seq.getTrack(0).getClips().size() == 1);
    REQUIRE(seq.getTrack(1).getClips().size() == 1);
    CHECK(seq.getTrack(0).getClips()[0].getId() != ClipId{});
    CHECK(seq.getTrack(0).getClips()[0].getId() != seq.getTrack(1).getClips()[0].getId());
    CHECK(seq.getTrack(0).getClips()[0].getLength() == 1920);
}

TEST_CASE("Adding a note past the clip's end grows the clip to the end of that bar", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 3000, 100});
    CHECK(seq.getClip(id).getLength() == 3840);
}

TEST_CASE("Lengthening a note, replacing events and setting timed contents also grow the clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    seq.setNote(id, 0, {60, 100, 0, 2000});
    CHECK(seq.getClip(id).getLength() == 3840);
    seq.setEvents(id, {{.tick = 4000, .data1 = 7, .data2 = 1}});
    CHECK(seq.getClip(id).getLength() == 5760);
    auto timed = seq.getTimedContents();
    timed.tracks[0].notes.push_back({60, 100, 6000, 10});
    seq.setTimedContents(timed);
    CHECK(seq.getClip(id).getLength() == 7680);
}

TEST_CASE("Inserting a note or an event past the clip's end also grows the clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.insertNote(id, 0, {60, 100, 2000, 10});
    CHECK(seq.getClip(id).getLength() == 3840);
    seq.insertEvent(id, 0, {.tick = 4000, .data1 = 7, .data2 = 1});
    CHECK(seq.getClip(id).getLength() == 5760);
}

TEST_CASE("setTimedContents measures the clip with the time signatures it sets", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    auto timed = seq.getTimedContents();
    timed.timeSignatureChanges = {{0, 4, 4}, {1920, 3, 4}};
    timed.tracks[0].notes = {{60, 100, 1920, 100}};
    seq.setTimedContents(timed);
    CHECK(seq.getClip(id).getLength() == 3360);
}

TEST_CASE("replaceContents grows a clip that does not reach its content", "[model][clip]")
{
    MidiSequence seq;
    SequenceContents contents;
    MidiTrack track;
    track.addClip(MidiClip{0, 1, 0, {.events = {{.tick = 100, .data1 = 7, .data2 = 1}}}});
    contents.tracks.push_back(std::move(track));
    seq.replaceContents(std::move(contents));
    CHECK(onlyClip(seq.getTrack(0)).getLength() == 1920);
}

TEST_CASE("A track not yet in a sequence has no clip", "[model][clip]")
{
    CHECK(MidiTrack{}.getClips().empty());
}

TEST_CASE("Removing notes never shrinks the clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 3000, 100});
    seq.removeNote(id, 0);
    CHECK(seq.getClip(id).getLength() == 3840);
}

TEST_CASE("Reinserting a removed track keeps its clip id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
    const MidiTrack removed = seq.getTrack(0);
    const auto id = onlyClip(removed).getId();
    seq.removeTrack(0);
    seq.insertTrack(0, removed);
    CHECK(seq.locate(id)->trackIndex == 0);
}

TEST_CASE("A copied track gets new clip ids and editing it leaves the original alone", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto original = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(original, {60, 100, 0, 100});
    seq.addTrackAt(1, seq.getTrack(0));
    const auto copy = onlyClip(seq.getTrack(1)).getId();
    CHECK(copy != original);
    seq.setNote(copy, 0, {72, 100, 0, 100});
    CHECK(seq.getClip(original).getContent().notes[0].noteNumber == 60);
}

TEST_CASE("locate follows a clip when tracks are reordered", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.reorderTracks({1, 0});
    CHECK(seq.locate(id)->trackIndex == 1);
}

TEST_CASE("replaceContents gives every track one clip with fresh ids", "[model][clip]")
{
    MidiSequence seq;
    SequenceContents contents;
    contents.tracks.resize(2);
    seq.replaceContents(std::move(contents));
    CHECK(seq.getTrack(0).getClips().size() == 1);
    CHECK(seq.getTrack(1).getClips().size() == 1);
    CHECK(onlyClip(seq.getTrack(0)).getId() != onlyClip(seq.getTrack(1)).getId());
}

TEST_CASE("Editing a clip's notes notifies its track", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
    RecordingListener listener;
    seq.addListener(&listener);
    seq.addNote(onlyClip(seq.getTrack(1)).getId(), {60, 100, 0, 100});
    CHECK(listener.calls == std::vector<std::string>{"notes 1"});
}
