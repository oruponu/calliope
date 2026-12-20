#include "edit/track/NewTrack.h"
#include "model/MidiSequence.h"
#include "model/clip/ClipFlattening.h"
#include "model/clip/MidiClip.h"
#include "support/OnlyClip.h"
#include "support/TrackContentTestHelpers.h"
#include <algorithm>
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

MidiTrack trackWithClip(MidiClip clip)
{
    MidiTrack track;
    track.addClip(std::move(clip));
    return track;
}

std::vector<int> clipStarts(const MidiTrack& track)
{
    std::vector<int> starts;
    for (const auto& clip : track.getClips())
        starts.push_back(clip.getStart());
    return starts;
}
} // namespace

TEST_CASE("A new track has no clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrackAt(0);
    CHECK(seq.getTrack(0).getClips().empty());
    CHECK(seq.getTrack(1).getClips().empty());
}

TEST_CASE("A new document's track has no clip", "[model][clip]")
{
    MidiSequence seq;
    SequenceContents contents;
    contents.tracks.push_back(NewTrack::make(0));
    seq.replaceContents(std::move(contents));
    CHECK(seq.getTrack(0).getClips().empty());
}

TEST_CASE("An added empty clip gets its own id and a bar", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(trackWithClip(MidiClip{}));
    seq.addTrack(trackWithClip(MidiClip{}));
    CHECK(onlyClip(seq.getTrack(0)).getId() != ClipId{});
    CHECK(onlyClip(seq.getTrack(0)).getId() != onlyClip(seq.getTrack(1)).getId());
    CHECK(onlyClip(seq.getTrack(0)).getLength() == 1920);
}

TEST_CASE("Adding a note past the clip's end grows the clip to the end of that bar", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 3000, 100});
    CHECK(seq.getClip(id).getLength() == 3840);
}

TEST_CASE("Lengthening a note, replacing events and setting timed contents also grow the clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 0, 100});
    seq.setNote(id, 0, {60, 100, 0, 2000});
    CHECK(seq.getClip(id).getLength() == 3840);
    seq.setEvents(id, {{.tick = 4000, .data1 = 7, .data2 = 1}});
    CHECK(seq.getClip(id).getLength() == 5760);
    auto timed = seq.getTimedContents();
    auto notes = timed.tracks[0].clips[0].getContent().notes;
    notes.push_back({60, 100, 6000, 10});
    timed.tracks[0].clips[0] =
        timed.tracks[0].clips[0].withContent({notes, timed.tracks[0].clips[0].getContent().events});
    seq.setTimedContents(timed);
    CHECK(seq.getClip(id).getLength() == 7680);
}

TEST_CASE("Inserting a note or an event past the clip's end also grows the clip", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.insertNote(id, 0, {60, 100, 2000, 10});
    CHECK(seq.getClip(id).getLength() == 3840);
    seq.insertEvent(id, 0, {.tick = 4000, .data1 = 7, .data2 = 1});
    CHECK(seq.getClip(id).getLength() == 5760);
}

TEST_CASE("setTimedContents measures the clip with the time signatures it sets", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    auto timed = seq.getTimedContents();
    timed.timeSignatureChanges = {{0, 4, 4}, {1920, 3, 4}};
    timed.tracks[0].clips[0] = timed.tracks[0].clips[0].withContent({.notes = {{60, 100, 1920, 100}}});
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
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.addNote(id, {60, 100, 3000, 100});
    seq.removeNote(id, 0);
    CHECK(seq.getClip(id).getLength() == 3840);
}

TEST_CASE("Reinserting a removed track keeps its clip id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const MidiTrack removed = seq.getTrack(0);
    const auto id = onlyClip(removed).getId();
    seq.removeTrack(0);
    seq.insertTrack(0, removed);
    CHECK(seq.locate(id)->trackIndex == 0);
}

TEST_CASE("A copied track gets new clip ids and editing it leaves the original alone", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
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
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    seq.reorderTracks({1, 0});
    CHECK(seq.locate(id)->trackIndex == 1);
}

TEST_CASE("replaceContents gives each clip a fresh id and adds none", "[model][clip]")
{
    MidiSequence seq;
    SequenceContents contents;
    contents.tracks.push_back(trackWithClip(MidiClip{}));
    contents.tracks.push_back(trackWithClip(MidiClip{}));
    contents.tracks.emplace_back();
    seq.replaceContents(std::move(contents));
    CHECK(onlyClip(seq.getTrack(0)).getId() != ClipId{});
    CHECK(onlyClip(seq.getTrack(0)).getId() != onlyClip(seq.getTrack(1)).getId());
    CHECK(seq.getTrack(2).getClips().empty());
}

TEST_CASE("Editing a clip's notes notifies its track", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    RecordingListener listener;
    seq.addListener(&listener);
    seq.addNote(onlyClip(seq.getTrack(1)).getId(), {60, 100, 0, 100});
    CHECK(listener.calls == std::vector<std::string>{"notes 1"});
}

TEST_CASE("Adding a note before a clip's start grows the clip forward and keeps the other notes where they sound",
          "[model][clip]")
{
    MidiSequence seq;
    const auto id =
        onlyClip(seq.addTrack(trackWithClip(MidiClip{3840, 1920, 0, {.notes = {{60, 100, 160, 100}}}}))).getId();
    seq.addNote(id, {60, 100, 2000, 100});
    const auto& clip = seq.getClip(id);
    CHECK(clip.getStart() == 1920);
    CHECK(clip.getLength() == 3840);
    CHECK(clip.getContentOffset() == 0);
    std::vector<int> starts;
    for (const auto& note : ClipFlattening::playedNotes(seq.getTrack(0).getClips()))
        starts.push_back(note.startTick);
    CHECK(starts == std::vector<int>{2000, 4000});
}

TEST_CASE("addNote returns the note's index in the clip's content", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    CHECK(seq.addNote(id, {60, 100, 0, 100}) == 0);
    CHECK(seq.addNote(id, {62, 100, 0, 100}) == 1);
}

TEST_CASE("Clips stay ordered by start, then id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(trackWithClip(MidiClip{7680, 0, 0, {}}));
    seq.addClip(0, MidiClip{3840, 0, 0, {}});
    const auto first = seq.addClip(0, MidiClip{0, 0, 0, {}});
    const auto second = seq.addClip(0, MidiClip{0, 0, 0, {}});
    CHECK(clipStarts(seq.getTrack(0)) == std::vector<int>{0, 0, 3840, 7680});
    CHECK(seq.getTrack(0).getClips()[0].getId() == first);
    CHECK(seq.getTrack(0).getClips()[1].getId() == second);
}

TEST_CASE("A clip that grows forward moves to its new place in the order", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(trackWithClip(MidiClip{1920, 5760, 0, {}}));
    const auto later = seq.addClip(0, MidiClip{5760, 0, 0, {}});
    seq.addNote(later, {60, 100, 100, 100});
    CHECK(seq.getTrack(0).getClips()[0].getId() == later);
    CHECK(clipStarts(seq.getTrack(0)) == std::vector<int>{0, 1920});
}

TEST_CASE("An added clip gets a fresh id and covers its content", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto existing = onlyClip(seq.getTrack(0)).getId();
    const auto id = seq.addClip(0, MidiClip{1920, 0, 0, {.notes = {{60, 100, 2000, 100}}}});
    CHECK(id != ClipId{});
    CHECK(id != existing);
    CHECK(seq.getClip(id).getLength() == 3840);
}

TEST_CASE("A removed clip comes back with its id", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = seq.addClip(0, MidiClip{3840, 0, 0, {.notes = {{60, 100, 0, 100}}}});
    const auto location = seq.locate(id);
    const auto removed = seq.removeClip(id);
    CHECK_FALSE(seq.locate(id).has_value());
    seq.insertClip(0, removed);
    CHECK(seq.locate(id)->trackIndex == location->trackIndex);
    CHECK(seq.locate(id)->clipIndex == location->clipIndex);
    CHECK(seq.getClip(id).getContent() == removed.getContent());
}

TEST_CASE("Restoring a clip puts back its range and content", "[model][clip]")
{
    MidiSequence seq;
    const auto id =
        onlyClip(seq.addTrack(trackWithClip(MidiClip{3840, 1920, 0, {.notes = {{60, 100, 160, 100}}}}))).getId();
    const MidiClip before = seq.getClip(id);
    seq.addNote(id, {60, 100, 2000, 100});
    seq.restoreClip(before);
    const auto& clip = seq.getClip(id);
    CHECK(clip.getStart() == 3840);
    CHECK(clip.getLength() == 1920);
    CHECK(clip.getContentOffset() == 0);
    CHECK(clip.getContent() == before.getContent());
}

TEST_CASE("Clip edits take song ticks in a clip that starts later", "[model][clip]")
{
    MidiSequence seq;
    const auto id = onlyClip(seq.addTrack(trackWithClip(MidiClip{3840, 1920, 960, {}}))).getId();
    seq.addNote(id, {60, 100, 4000, 100});
    seq.insertEvent(id, 0, {.tick = 4100, .data1 = 7, .data2 = 1});
    CHECK(seq.getClip(id).getContent().notes == std::vector<MidiNote>{{60, 100, 1120, 100}});
    CHECK(seq.getClip(id).getContent().events[0].tick == 1220);
    seq.setNote(id, 0, {60, 100, 4200, 100});
    CHECK(seq.getClip(id).getContent().notes[0].startTick == 1320);
    seq.setEvents(id, {{.tick = 3900, .data1 = 7, .data2 = 1}});
    CHECK(seq.getClip(id).getContent().events[0].tick == 1020);
}

TEST_CASE("Adding a note inside a clip shorter than a bar keeps its range", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(MidiTrack{});
    const auto id = seq.addClip(0, MidiClip{0, 0, 0, {}});
    seq.restoreClip(seq.getClip(id).withRange(480, 480, 0));
    seq.addNote(id, {60, 100, 600, 100});
    CHECK(seq.getClip(id).getStart() == 480);
    CHECK(seq.getClip(id).getLength() == 480);
}

TEST_CASE("replaceContents keeps an empty clip shorter than a bar", "[model][clip]")
{
    MidiSequence seq;
    SequenceContents contents;
    contents.tracks.push_back(trackWithClip(MidiClip{480, 480, 0, {}}));
    seq.replaceContents(std::move(contents));
    CHECK(onlyClip(seq.getTrack(0)).getStart() == 480);
    CHECK(onlyClip(seq.getTrack(0)).getLength() == 480);
}

TEST_CASE("setTimedContents keeps a clip that ends in the middle of a bar", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto id = onlyClip(seq.getTrack(0)).getId();
    auto timed = seq.getTimedContents();
    timed.tracks[0].clips[0] =
        timed.tracks[0].clips[0].withRange(0, 2880, 0).withContent({.notes = {{60, 100, 2000, 100}}});
    seq.setTimedContents(timed);
    CHECK(seq.getClip(id).getStart() == 0);
    CHECK(seq.getClip(id).getLength() == 2880);
}

TEST_CASE("A note reaching past the next clip keeps its length and the clip stops there", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = seq.addClip(0, MidiClip{0, 480, 0, {}});
    seq.addClip(0, MidiClip{1440, 480, 0, {}});
    seq.addNote(a, {60, 100, 960, 960});
    CHECK(seq.getClip(a).getStart() == 0);
    CHECK(seq.getClip(a).getEnd() == 1440);
    CHECK(seq.getClip(a).getContent().notes == std::vector<MidiNote>{{60, 100, 960, 960}});
    CHECK(ClipFlattening::playedNotes(seq.getTrack(0).getClips()) == std::vector<MidiNote>{{60, 100, 960, 480}});
}

TEST_CASE("A clip cut short by its neighbour stays so after replaceContents and setTimedContents", "[model][clip]")
{
    MidiTrack track;
    track.addClip(MidiClip{0, 1440, 0, {.notes = {{60, 100, 960, 960}}}});
    track.addClip(MidiClip{1440, 480, 0, {}});
    MidiSequence seq;
    SequenceContents contents;
    contents.tracks.push_back(std::move(track));
    seq.replaceContents(std::move(contents));
    CHECK(seq.getTrack(0).getClips()[0].getEnd() == 1440);

    seq.setTimedContents(seq.getTimedContents());
    CHECK(seq.getTrack(0).getClips()[0].getEnd() == 1440);
}

TEST_CASE("Editing an overlapped clip neither shrinks it nor stops at the overlap", "[model][clip]")
{
    MidiSequence seq;
    seq.addTrack();
    const auto a = seq.addClip(0, MidiClip{0, 1920, 0, {}});
    seq.addClip(0, MidiClip{960, 1920, 0, {}});
    seq.addNote(a, {60, 100, 2000, 100});
    CHECK(seq.getClip(a).getStart() == 0);
    CHECK(seq.getClip(a).getEnd() == 3840);
}
