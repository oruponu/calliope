#include "engine/render/RenderEventScheduler.h"
#include "model/clip/MidiClip.h"
#include "support/TrackContentTestHelpers.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <variant>

using TrackContentTest::clipOf;

namespace
{
std::vector<RenderEvent> takeAll(RenderEventScheduler& scheduler)
{
    return scheduler.takeUntil(scheduler.getEndSample() + 1);
}

const RenderEvent* findFirstNoteOn(const std::vector<RenderEvent>& events)
{
    const auto found = std::find_if(events.begin(), events.end(), [](const RenderEvent& event)
                                    { return std::holds_alternative<RenderNoteOn>(event.message); });
    return found == events.end() ? nullptr : &*found;
}
} // namespace

TEST_CASE("an event is placed at the sample its tick plays at", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 480, 480}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 960, 48000.0);

    const auto events = takeAll(scheduler);
    const auto* noteOn = findFirstNoteOn(events);

    REQUIRE(noteOn != nullptr);
    CHECK(noteOn->sample == 24000);
}

TEST_CASE("tempo changes are followed when placing events", "[render-scheduler]")
{
    MidiSequence seq;
    seq.setTempoChanges({{0, 120.0}, {960, 60.0}});
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 1440, 480}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 1920, 48000.0);

    const auto events = takeAll(scheduler);
    const auto* noteOn = findFirstNoteOn(events);

    REQUIRE(noteOn != nullptr);
    CHECK(noteOn->sample == 96000);
}

TEST_CASE("events before the start are chased at sample zero", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0,
                           0,
                           0,
                           {{},
                            {{.type = MidiEvent::Type::ProgramChange, .tick = 0, .data1 = 40},
                             {.type = MidiEvent::Type::ControlChange, .tick = 480, .data1 = 7, .data2 = 100}}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 960, 1920, 48000.0);

    const auto events = scheduler.takeUntil(1);

    REQUIRE(events.size() == 2);
    REQUIRE(std::holds_alternative<MidiEvent>(events[0].message));
    REQUIRE(std::holds_alternative<MidiEvent>(events[1].message));
    const auto& program = std::get<MidiEvent>(events[0].message);
    const auto& controller = std::get<MidiEvent>(events[1].message);
    CHECK(events[0].sample == 0);
    CHECK(program.type == MidiEvent::Type::ProgramChange);
    CHECK(program.data1 == 40);
    CHECK(events[1].sample == 0);
    CHECK(controller.type == MidiEvent::Type::ControlChange);
    CHECK(controller.data1 == 7);
    CHECK(controller.data2 == 100);
}

TEST_CASE("a note that starts before the start is not played", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 480, 960}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 960, 1920, 48000.0);

    const auto events = takeAll(scheduler);

    CHECK(std::none_of(events.begin(), events.end(),
                       [](const RenderEvent& event) { return std::holds_alternative<RenderNoteOn>(event.message); }));
    CHECK(std::none_of(events.begin(), events.end(),
                       [](const RenderEvent& event) { return std::holds_alternative<RenderNoteOff>(event.message); }));
}

TEST_CASE("a note still sounding at the end is released at the end", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 960, 1920}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 1920, 48000.0);

    const auto events = takeAll(scheduler);
    const auto noteOff = std::find_if(events.begin(), events.end(), [](const RenderEvent& event)
                                      { return std::holds_alternative<RenderNoteOff>(event.message); });

    REQUIRE(noteOff != events.end());
    CHECK(noteOff->sample == scheduler.getEndSample());
    CHECK(scheduler.getEndSample() == 96000);
}

TEST_CASE("sustain and sostenuto are released at the end for each target and channel", "[render-scheduler]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const TrackId target = seq.getTrack(0).getId();
    seq.setTrackOutputDestination(0, MidiTrack::OutputDestination::Plugin);
    seq.setTrackOutputDestination(1, MidiTrack::OutputDestination::Plugin);
    seq.setTrackRouteTarget(1, target);
    seq.setTrackChannel(1, 2);
    seq.addNote(clipOf(seq, 0), {60, 100, 0, 2880});
    seq.addNote(clipOf(seq, 1), {62, 100, 0, 2880});
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 1920, 48000.0);

    const auto events = takeAll(scheduler);
    const auto firstEndEvent = std::find_if(events.begin(), events.end(), [&](const RenderEvent& event)
                                            { return event.sample == scheduler.getEndSample(); });

    REQUIRE(firstEndEvent != events.end());
    REQUIRE(events.end() - firstEndEvent == 6);
    CHECK(std::holds_alternative<RenderNoteOff>(firstEndEvent[0].message));
    CHECK(std::holds_alternative<RenderNoteOff>(firstEndEvent[1].message));
    for (int i = 0; i < 4; ++i)
        REQUIRE(std::holds_alternative<MidiEvent>(firstEndEvent[2 + i].message));
    CHECK(firstEndEvent[2].ctx.routeTarget == target);
    CHECK(firstEndEvent[2].ctx.channel == 1);
    CHECK(std::get<MidiEvent>(firstEndEvent[2].message).data1 == 64);
    CHECK(std::get<MidiEvent>(firstEndEvent[3].message).data1 == 66);
    CHECK(firstEndEvent[4].ctx.routeTarget == target);
    CHECK(firstEndEvent[4].ctx.channel == 2);
    CHECK(std::get<MidiEvent>(firstEndEvent[4].message).data1 == 64);
    CHECK(std::get<MidiEvent>(firstEndEvent[5].message).data1 == 66);
    for (int i = 2; i < 6; ++i)
        CHECK(std::get<MidiEvent>(firstEndEvent[i].message).data2 == 0);
}

TEST_CASE("a note-off comes before a note-on at the same sample", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 0, 480}, {62, 100, 480, 480}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 960, 48000.0);

    const auto events = scheduler.takeUntil(24001);
    const auto atBoundary =
        std::find_if(events.begin(), events.end(), [](const RenderEvent& event) { return event.sample == 24000; });

    REQUIRE(events.end() - atBoundary == 2);
    CHECK(std::holds_alternative<RenderNoteOff>(atBoundary[0].message));
    CHECK(std::holds_alternative<RenderNoteOn>(atBoundary[1].message));
}

TEST_CASE("an event at the boundary is left for the next take", "[render-scheduler]")
{
    MidiSequence seq;
    MidiTrack track;
    track.addClip(MidiClip{0, 0, 0, {{{60, 100, 480, 480}}, {}}});
    seq.addTrack(track);
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 960, 48000.0);

    CHECK(scheduler.takeUntil(24000).empty());
    const auto events = scheduler.takeUntil(24001);
    REQUIRE(events.size() == 1);
    CHECK(std::holds_alternative<RenderNoteOn>(events[0].message));
}

TEST_CASE("the scheduler finishes once the end events are taken", "[render-scheduler]")
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const auto rendered = PlaybackSnapshot::build(seq);
    RenderEventScheduler scheduler(rendered, 0, 960, 48000.0);

    scheduler.takeUntil(scheduler.getEndSample());
    CHECK_FALSE(scheduler.isFinished());
    scheduler.takeUntil(scheduler.getEndSample() + 1);
    CHECK(scheduler.isFinished());
}
