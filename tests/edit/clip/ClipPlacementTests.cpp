#include "edit/clip/ClipPlacement.h"
#include "model/MidiSequence.h"
#include "model/clip/MidiClip.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace
{
std::vector<ClipId> clipsOn(MidiSequence& seq, const std::vector<std::pair<int, int>>& ranges)
{
    seq.addTrack(MidiTrack{});
    std::vector<ClipId> ids;
    for (const auto& [start, length] : ranges)
        ids.push_back(seq.addClip(0, MidiClip{start, length, 0, {}}));
    return ids;
}

std::variant<ClipId, ClipPlacement::NewClip> place(const MidiSequence& seq, ClipId active, int startTick, int endTick)
{
    return ClipPlacement::place(seq.getTrack(0).getClips(), active, startTick, endTick, seq.getTimeline());
}

std::variant<ClipId, ClipPlacement::NewClip> placeMoved(const MidiSequence& seq, ClipId source, int startTick,
                                                        int endTick)
{
    return ClipPlacement::placeMoved(seq.getTrack(0).getClips(), source, startTick, endTick, seq.getTimeline());
}

bool isNewClip(const std::variant<ClipId, ClipPlacement::NewClip>& result, int start, int length)
{
    const auto* clip = std::get_if<ClipPlacement::NewClip>(&result);
    return clip != nullptr && clip->start == start && clip->length == length;
}

bool isClip(const std::variant<ClipId, ClipPlacement::NewClip>& result, ClipId id)
{
    const auto* clip = std::get_if<ClipId>(&result);
    return clip != nullptr && *clip == id;
}
} // namespace

TEST_CASE("A note inside the active clip goes there", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 3840}, {1920, 1920}});
    CHECK(isClip(place(seq, ids[1], 2000, 2480), ids[1]));
}

TEST_CASE("A note inside another clip on the track goes there", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}, {3840, 1920}});
    CHECK(isClip(place(seq, ids[0], 4000, 4480), ids[1]));
}

TEST_CASE("A note in the bar right after a clip goes to that clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}});
    CHECK(isClip(place(seq, ClipId{}, 2000, 2480), ids[0]));
}

TEST_CASE("A note in the bar right before a clip goes to that clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{3840, 1920}});
    CHECK(isClip(place(seq, ClipId{}, 2000, 2480), ids[0]));
}

TEST_CASE("Between two neighbours the active one wins, else the earlier one", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}, {3840, 1920}});
    CHECK(isClip(place(seq, ids[1], 2000, 2480), ids[1]));
    CHECK(isClip(place(seq, ClipId{}, 2000, 2480), ids[0]));
}

TEST_CASE("Among overlapping neighbours on one side the active one wins, else the first in clip order",
          "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}, {960, 960}});
    CHECK(isClip(place(seq, ids[1], 2000, 2480), ids[1]));
    CHECK(isClip(place(seq, ClipId{}, 2000, 2480), ids[0]));
}

TEST_CASE("A note a bar or more away makes a clip over its bars", "[edit][clip-placement]")
{
    MidiSequence seq;
    clipsOn(seq, {{0, 1920}});
    CHECK(isNewClip(place(seq, ClipId{}, 4000, 6000), 3840, 3840));
}

TEST_CASE("A track without clips makes a new clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    clipsOn(seq, {});
    CHECK(isNewClip(place(seq, ClipId{}, 2000, 2480), 1920, 1920));
}

TEST_CASE("A point makes a one-bar clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    clipsOn(seq, {});
    CHECK(isNewClip(place(seq, ClipId{}, 3840, 3840), 3840, 1920));
}

TEST_CASE("A moved note far from every clip stays with its clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}});
    CHECK(isClip(placeMoved(seq, ids[0], 7680, 8160), ids[0]));
}

TEST_CASE("A moved note goes to the clip holding its new start", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}, {3840, 1920}});
    CHECK(isClip(placeMoved(seq, ids[0], 4000, 4480), ids[1]));
}

TEST_CASE("The clip every note landed in becomes active", "[edit][clip-placement]")
{
    constexpr ClipId a{1};
    constexpr ClipId b{2};
    constexpr ClipId c{3};
    CHECK(ClipPlacement::activeAfter(a, {b, b}) == b);
    CHECK(ClipPlacement::activeAfter(a, {a, b}) == a);
    CHECK(ClipPlacement::activeAfter(a, {b, c}) == a);
    CHECK(ClipPlacement::activeAfter(a, {}) == a);
    CHECK(ClipPlacement::activeAfter(ClipId{}, {b, c}) == b);
}

TEST_CASE("A clip with another in between is no neighbour", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 480}, {1440, 480}});
    CHECK(isClip(place(seq, ids[0], 2000, 2480), ids[1]));
    CHECK(isClip(place(seq, ids[0], 960, 1440), ids[0]));
}

TEST_CASE("A moved note cut off from its clip makes a new one", "[edit][clip-placement]")
{
    SECTION("behind the next clip")
    {
        MidiSequence seq;
        const auto ids = clipsOn(seq, {{0, 1920}, {3840, 1920}});
        CHECK(isNewClip(placeMoved(seq, ids[0], 9600, 10080), 9600, 1920));
    }
    SECTION("before the previous clip")
    {
        MidiSequence seq;
        const auto ids = clipsOn(seq, {{3840, 1920}, {9600, 1920}});
        CHECK(isNewClip(placeMoved(seq, ids[1], 0, 480), 0, 1920));
    }
}

TEST_CASE("A clip ending inside the bar takes the note instead of a new clip", "[edit][clip-placement]")
{
    MidiSequence seq;
    const auto ids = clipsOn(seq, {{0, 1920}, {3840, 480}});
    CHECK(isClip(place(seq, ids[0], 4800, 5280), ids[1]));
    CHECK(isClip(placeMoved(seq, ids[0], 4800, 5280), ids[1]));
}

TEST_CASE("A new clip ends where the next clip starts", "[edit][clip-placement]")
{
    MidiSequence seq;
    clipsOn(seq, {{9600, 1920}});
    CHECK(isNewClip(place(seq, ClipId{}, 3840, 9700), 3840, 5760));
}
