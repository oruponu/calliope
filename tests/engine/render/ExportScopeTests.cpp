#include "engine/render/ExportScope.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("only tracks that output to a loaded plugin are rendered", "[export-scope]")
{
    MidiSequence seq;
    MidiTrack loadedPlugin;
    loadedPlugin.setOutputDestination(MidiTrack::OutputDestination::Plugin);
    loadedPlugin.addNote({60, 100, 0, 480});
    seq.addTrack(loadedPlugin);
    MidiTrack missingPlugin;
    missingPlugin.setOutputDestination(MidiTrack::OutputDestination::Plugin);
    missingPlugin.addNote({62, 100, 0, 480});
    seq.addTrack(missingPlugin);
    MidiTrack midiDevice;
    midiDevice.addNote({64, 100, 0, 480});
    seq.addTrack(midiDevice);
    const TrackId loadedPluginTrack = seq.getTrack(0).getId();

    const auto scope = makeExportScope(PlaybackSnapshot::build(seq),
                                       [loadedPluginTrack](TrackId id) { return id == loadedPluginTrack; });

    REQUIRE(scope.rendered.contexts.size() == 1);
    CHECK(scope.rendered.contexts[0].trackId == loadedPluginTrack);
    REQUIRE(scope.rendered.notes.size() == 1);
    CHECK(scope.rendered.notes[0].ctx.trackId == loadedPluginTrack);
    CHECK(scope.midiDeviceTracks == 1);
    CHECK(scope.missingPluginTracks == 1);
}

TEST_CASE("a track routed to another track's plugin is rendered with it", "[export-scope]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();
    const TrackId pluginTrack = seq.getTrack(0).getId();
    const TrackId routedTrack = seq.getTrack(1).getId();
    seq.setTrackOutputDestination(0, MidiTrack::OutputDestination::Plugin);
    seq.setTrackOutputDestination(1, MidiTrack::OutputDestination::Plugin);
    seq.setTrackRouteTarget(1, pluginTrack);
    seq.addNote(1, {60, 100, 0, 480});

    const auto scope =
        makeExportScope(PlaybackSnapshot::build(seq), [pluginTrack](TrackId id) { return id == pluginTrack; });

    REQUIRE(scope.rendered.contexts.size() == 2);
    REQUIRE(scope.rendered.notes.size() == 1);
    CHECK(scope.rendered.notes[0].ctx.trackId == routedTrack);
}

TEST_CASE("empty tracks are not counted as left out", "[export-scope]")
{
    MidiSequence seq;
    seq.addTrack();
    seq.addTrack();

    const auto scope = makeExportScope(PlaybackSnapshot::build(seq), [](TrackId) { return false; });

    CHECK(scope.midiDeviceTracks == 0);
}

TEST_CASE("muted tracks are neither rendered nor counted", "[export-scope]")
{
    MidiSequence seq;
    MidiTrack track;
    track.setMuted(true);
    track.addNote({60, 100, 0, 480});
    seq.addTrack(track);

    const auto scope = makeExportScope(PlaybackSnapshot::build(seq), [](TrackId) { return false; });

    CHECK(scope.rendered.contexts.empty());
    CHECK(scope.rendered.notes.empty());
    CHECK(scope.midiDeviceTracks == 0);
}

TEST_CASE("tracks with no output are neither rendered nor counted", "[export-scope]")
{
    MidiSequence seq;
    MidiTrack track;
    track.setOutputDestination(MidiTrack::OutputDestination::None);
    track.addNote({60, 100, 0, 480});
    seq.addTrack(track);

    const auto scope = makeExportScope(PlaybackSnapshot::build(seq), [](TrackId) { return false; });

    CHECK(scope.rendered.contexts.empty());
    CHECK(scope.rendered.notes.empty());
    CHECK(scope.midiDeviceTracks == 0);
    CHECK(scope.missingPluginTracks == 0);
}

TEST_CASE("the song ends where its last note ends", "[export-scope]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addNote({60, 100, 0, 480});
    track.addNote({62, 100, 960, 960});
    seq.addTrack(track);

    CHECK(songEndTick(PlaybackSnapshot::build(seq)) == 1920);
}

TEST_CASE("a trailing controller event is inside the song", "[export-scope]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addNote({60, 100, 0, 480});
    track.addEvent({.type = MidiEvent::Type::ControlChange, .tick = 960, .data1 = 64, .data2 = 0});
    seq.addTrack(track);

    CHECK(songEndTick(PlaybackSnapshot::build(seq)) == 961);
}

TEST_CASE("a song with nothing to render has no end", "[export-scope]")
{
    const MidiSequence seq;

    CHECK(songEndTick(PlaybackSnapshot::build(seq)) == std::nullopt);
}
