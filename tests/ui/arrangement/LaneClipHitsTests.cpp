#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include "ui/arrangement/LaneClipHits.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace
{
void addTrackWith(MidiSequence& sequence, const std::vector<MidiClip>& clips)
{
    MidiTrack track;
    for (const auto& clip : clips)
        track.addClip(clip);
    sequence.addTrack(std::move(track));
}

ClipId idOf(const MidiSequence& sequence, int track, int clip)
{
    return sequence.getTrack(track).getClips()[static_cast<size_t>(clip)].getId();
}
} // namespace

TEST_CASE("clipAt finds the clip whose range holds the tick", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}, MidiClip{3840, 1920, 0, {}}});
    const auto& track = sequence.getTrack(0);
    CHECK(clipAt(track, 100) == idOf(sequence, 0, 0));
    CHECK(clipAt(track, 4000) == idOf(sequence, 0, 1));
    CHECK(clipAt(track, 2000) == std::nullopt);
}

TEST_CASE("clipAt does not count a clip's end tick", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    CHECK(clipAt(sequence.getTrack(0), 1920) == std::nullopt);
    CHECK(clipAt(sequence.getTrack(0), 1919) == idOf(sequence, 0, 0));
}

TEST_CASE("Where clips overlap, clipAt picks the one drawn on top", "[ui][arrangement]")
{
    MidiSequence overlapping;
    addTrackWith(overlapping, {MidiClip{0, 3840, 0, {}}, MidiClip{1920, 1920, 0, {}}});
    CHECK(clipAt(overlapping.getTrack(0), 2000) == idOf(overlapping, 0, 1));

    MidiSequence sameStart;
    addTrackWith(sameStart, {MidiClip{0, 1920, 0, {}}, MidiClip{0, 1920, 0, {}}});
    const auto first = idOf(sameStart, 0, 0);
    const auto second = idOf(sameStart, 0, 1);
    CHECK(clipAt(sameStart.getTrack(0), 100) == std::max(first, second));
}

TEST_CASE("clipsInArea picks the clips on the rows that meet the ticks", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    addTrackWith(sequence, {MidiClip{1920, 1920, 0, {}}});
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    CHECK(clipsInArea(sequence, 0, 1, 1000, 2000) == std::set{idOf(sequence, 0, 0), idOf(sequence, 1, 0)});
}

TEST_CASE("A band of no width picks the clip under it", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    addTrackWith(sequence, {MidiClip{1920, 1920, 0, {}}});
    CHECK(clipsInArea(sequence, 1, 1, 2000, 2000) == std::set{idOf(sequence, 1, 0)});
}

TEST_CASE("A band of no width picks every clip overlapping there", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 3840, 0, {}}, MidiClip{1920, 1920, 0, {}}});
    CHECK(clipsInArea(sequence, 0, 0, 2000, 2000) == std::set{idOf(sequence, 0, 0), idOf(sequence, 0, 1)});
}

TEST_CASE("A band touching only a clip's end tick misses it", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    CHECK(clipsInArea(sequence, 0, 0, 1920, 2500).empty());
}

TEST_CASE("Rows past the last track are ignored", "[ui][arrangement]")
{
    MidiSequence sequence;
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    addTrackWith(sequence, {MidiClip{1920, 1920, 0, {}}});
    addTrackWith(sequence, {MidiClip{0, 1920, 0, {}}});
    CHECK(clipsInArea(sequence, 2, 10, 0, 5000) == std::set{idOf(sequence, 2, 0)});
}
