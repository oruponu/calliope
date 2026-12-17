#include "edit/clip/ClipCreation.h"
#include "model/clip/MidiClip.h"
#include "model/grid/GridDivision.h"
#include "model/grid/TimelineGrid.h"
#include "model/timeline/TimelineMap.h"
#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

namespace
{
std::vector<MidiClip> clipsAt(const std::vector<std::pair<int, int>>& ranges)
{
    std::vector<MidiClip> clips;
    for (const auto& [start, length] : ranges)
        clips.push_back(MidiClip{start, length, 0, {}});
    return clips;
}

bool spans(ClipPlacement::NewClip clip, int start, int length)
{
    return clip.start == start && clip.length == length;
}
} // namespace

TEST_CASE("A double-click in an empty bar spans the whole bar", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart({}, 2000, TimelineMap{}), 1920, 1920));
}

TEST_CASE("A clip ending inside the bar starts the part where it ends", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart(clipsAt({{0, 960}}), 1440, TimelineMap{}), 960, 960));
}

TEST_CASE("A clip starting inside the bar ends the part where it starts", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart(clipsAt({{1440, 960}}), 480, TimelineMap{}), 0, 1440));
}

TEST_CASE("Clips on both sides bound the part", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart(clipsAt({{0, 480}, {1440, 480}}), 960, TimelineMap{}), 480, 960));
}

TEST_CASE("A clip ending exactly at the tick starts the part at the tick", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart(clipsAt({{0, 960}}), 960, TimelineMap{}), 960, 960));
}

TEST_CASE("Clips outside the bar do not bound the part", "[edit][clip]")
{
    CHECK(spans(ClipCreation::freeBarPart(clipsAt({{0, 1920}, {4000, 480}}), 2000, TimelineMap{}), 1920, 1920));
}

TEST_CASE("The time signature decides the bar", "[edit][clip]")
{
    TimelineMap timeline;
    timeline.setTimeSignatureChanges({{0, 3, 4}});
    CHECK(spans(ClipCreation::freeBarPart({}, 1500, timeline), 1440, 1440));
}

TEST_CASE("A drag covers every grid cell it touches", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(100, 1000, TimelineGrid(timeline, GridDivision{4, false})), 0, 1440));
}

TEST_CASE("A leftward drag covers the same cells", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(1000, 100, TimelineGrid(timeline, GridDivision{4, false})), 0, 1440));
}

TEST_CASE("A drag inside one cell makes one cell", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(100, 200, TimelineGrid(timeline, GridDivision{4, false})), 0, 480));
}

TEST_CASE("A pointer on a grid line takes the cell after it", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(0, 960, TimelineGrid(timeline, GridDivision{4, false})), 0, 1440));
}

TEST_CASE("Without snapping the range is the ticks dragged over", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(100, 1000, TimelineGrid::everyTick(timeline)), 100, 901));
}

TEST_CASE("A drag before the timeline start stops at tick 0", "[edit][clip]")
{
    const TimelineMap timeline;
    CHECK(spans(ClipCreation::draggedRange(100, -500, TimelineGrid(timeline, GridDivision{4, false})), 0, 480));
}
