#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "model/track/MidiTrack.h"
#include "ui/arrangement/LaneClipHits.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <optional>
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
