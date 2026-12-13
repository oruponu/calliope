#include "model/MidiSequence.h"
#include "model/clip/ClipId.h"
#include "model/clip/MidiClip.h"
#include "ui/arrangement/ClipSelection.h"
#include <catch2/catch_test_macros.hpp>
#include <set>

namespace
{
constexpr ClipId a{1};
constexpr ClipId b{2};
} // namespace

TEST_CASE("A plain press selects the clip alone and activates it", "[ui][arrangement]")
{
    CHECK(pressClip({a}, b, false) == ClipPress{{b}, false, true});
}

TEST_CASE("A plain press on a clip of a multiple selection keeps the selection until release", "[ui][arrangement]")
{
    CHECK(pressClip({a, b}, a, false) == ClipPress{{a, b}, true, true});
}

TEST_CASE("A plain press on the only selected clip keeps it selected alone", "[ui][arrangement]")
{
    CHECK(pressClip({a}, a, false) == ClipPress{{a}, false, true});
}

TEST_CASE("A command press adds an unselected clip and activates it", "[ui][arrangement]")
{
    CHECK(pressClip({a}, b, true) == ClipPress{{a, b}, false, true});
}

TEST_CASE("A command press removes a selected clip without activating it", "[ui][arrangement]")
{
    CHECK(pressClip({a, b}, b, true) == ClipPress{{a}, false, false});
    CHECK(pressClip({a}, a, true) == ClipPress{{}, false, false});
}

TEST_CASE("existingClips drops the clips the sequence no longer has", "[ui][arrangement]")
{
    MidiSequence sequence;
    sequence.addTrack();
    const auto kept = sequence.addClip(0, MidiClip{0, 1920, 0, {}});
    const auto removed = sequence.addClip(0, MidiClip{3840, 1920, 0, {}});
    sequence.removeClip(removed);
    CHECK(existingClips(sequence, {kept, removed}) == std::set<ClipId>{kept});
}

TEST_CASE("A plain double-click on a clip of the earlier selection keeps that selection", "[ui][arrangement]")
{
    CHECK(doubleClickClip({a, b}, a, false, false) == std::set{a, b});
}

TEST_CASE("A plain double-click on another clip selects it alone", "[ui][arrangement]")
{
    CHECK(doubleClickClip({a}, b, false, false) == std::set{b});
}

TEST_CASE("A command double-click keeps the clip selected", "[ui][arrangement]")
{
    CHECK(doubleClickClip({a, b}, b, true, false) == std::set{a, b});
    CHECK(doubleClickClip({a}, b, true, false) == std::set{a, b});
}

TEST_CASE("A shift double-click adds the clip", "[ui][arrangement]")
{
    CHECK(doubleClickClip({a}, b, false, true) == std::set{a, b});
}
