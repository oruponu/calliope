#include "model/clip/ClipFlattening.h"
#include "model/controller/ControllerRamps.h"
#include "support/MidiEventTestHelpers.h"
#include "support/MidiNoteTestHelpers.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <vector>

namespace
{
MidiEvent cc(int tick, int value, bool ramp = false)
{
    return {.type = MidiEvent::Type::ControlChange, .tick = tick, .data1 = 7, .data2 = value, .ramp = ramp};
}
} // namespace

TEST_CASE("playedNotes keeps notes that start in the window and moves them to song ticks", "[model][clip]")
{
    const MidiClip clip{960, 960, 480, {.notes = {{60, 100, 480, 240}, {62, 100, 1200, 120}}}};
    CHECK(ClipFlattening::playedNotes({clip}) == std::vector<MidiNote>{{60, 100, 960, 240}, {62, 100, 1680, 120}});
}

TEST_CASE("playedNotes drops a note that starts before the window even if it sounds into it", "[model][clip]")
{
    const MidiClip clip{0, 960, 480, {.notes = {{60, 100, 0, 960}}}};
    CHECK(ClipFlattening::playedNotes({clip}).empty());
}

TEST_CASE("playedNotes cuts a note at the window's end and drops one that starts there", "[model][clip]")
{
    const MidiClip clip{0, 960, 0, {.notes = {{60, 100, 480, 960}, {62, 100, 960, 120}}}};
    CHECK(ClipFlattening::playedNotes({clip}) == std::vector<MidiNote>{{60, 100, 480, 480}});
}

TEST_CASE("playedNotes plays both clips where they overlap, the earlier clip first at the same tick", "[model][clip]")
{
    const MidiClip a{0, 1920, 0, {.notes = {{60, 100, 960, 120}}}};
    const MidiClip b{960, 960, 0, {.notes = {{64, 100, 0, 120}}}};
    CHECK(ClipFlattening::playedNotes({a, b}) == std::vector<MidiNote>{{60, 100, 960, 120}, {64, 100, 960, 120}});
}

TEST_CASE("playedEvents does not carry a controller value hidden before the window", "[model][clip]")
{
    const MidiClip clip{
        0, 960, 480, {.events = {{.type = MidiEvent::Type::ControlChange, .tick = 0, .data1 = 64, .data2 = 127}}}};
    CHECK(ClipFlattening::playedEvents({clip}).empty());
}

TEST_CASE("playedEvents starts a ramp that crosses the window's start at the line's value there", "[model][clip]")
{
    const MidiClip clip{0, 960, 480, {.events = {cc(0, 0), cc(960, 96, true)}}};
    const auto played = ClipFlattening::playedEvents({clip});
    REQUIRE_FALSE(played.empty());
    CHECK(played.front().tick == 0);
    CHECK(played.front().data2 == rampValueAt(0, 0, 960, 96, 480));
}

TEST_CASE("playedEvents adds no second point when a ramp already steps at the window's start", "[model][clip]")
{
    const MidiClip clip{0, 960, 475, {.events = {cc(0, 0), cc(960, 96, true)}}};
    const auto played = ClipFlattening::playedEvents({clip});
    CHECK(std::ranges::count(played, 0, &MidiEvent::tick) == 1);
}

TEST_CASE("playedEvents keeps a ramp's own end point at the window's start as it is", "[model][clip]")
{
    const MidiClip clip{0, 960, 960, {.events = {cc(0, 0), cc(960, 96, true)}}};
    const auto played = ClipFlattening::playedEvents({clip});
    REQUIRE(played.size() == 1);
    CHECK(played[0].tick == 0);
    CHECK(played[0].data2 == 96);
}

TEST_CASE("playedEvents follows a ramp up to the window's end and sends nothing after it", "[model][clip]")
{
    const MidiClip clip{0, 480, 0, {.events = {cc(0, 0), cc(960, 96, true)}}};
    const auto played = ClipFlattening::playedEvents({clip});
    REQUIRE_FALSE(played.empty());
    CHECK(played.back().tick < 480);
    CHECK(played.back().data2 == rampValueAt(0, 0, 960, 96, 479));
}

TEST_CASE("playedEvents never ramps from another clip's point", "[model][clip]")
{
    const MidiClip a{0, 960, 0, {.events = {cc(0, 0)}}};
    const MidiClip b{960, 960, 0, {.events = {cc(0, 100, true)}}};
    const auto played = ClipFlattening::playedEvents({a, b});
    CHECK(played.size() == 2);
    CHECK(played[1].tick == 960);
    CHECK(played[1].data2 == 100);
}

TEST_CASE("playedEvents expands each overlapping clip's ramp on its own", "[model][clip]")
{
    const std::vector<MidiEvent> rampA{cc(0, 0), cc(960, 100, true)};
    const MidiClip a{0, 1920, 0, {.events = rampA}};
    const MidiClip b{0, 1920, 0, {.events = {cc(480, 127)}}};
    auto played = ClipFlattening::playedEvents({a, b});
    std::erase_if(played, [](const MidiEvent& e) { return e.tick == 480 && e.data2 == 127; });
    CHECK(played == expandControllerRamps(rampA));
}

TEST_CASE("playedEvents returns no ramps", "[model][clip]")
{
    const MidiClip clip{0,
                        1920,
                        0,
                        {.events = {{.type = MidiEvent::Type::PitchBend, .tick = 0, .data1 = 8192},
                                    {.type = MidiEvent::Type::PitchBend, .tick = 960, .data1 = 16383, .ramp = true}}}};
    for (const auto& e : ClipFlattening::playedEvents({clip}))
        CHECK_FALSE(e.ramp);
}
