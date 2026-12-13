#include "ui/tracklist/TrackRowSelection.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("a plain press selects the row alone", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{1}, 1, 1}, 3, false, false) == TrackRowPress{{{3}, 3, 3}, false});
}

TEST_CASE("a plain press on a row of a multiple selection waits for release", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{1, 2, 3}, 1, 1}, 2, false, false) == TrackRowPress{{{1, 2, 3}, 1, 1}, true});
}

TEST_CASE("command adds an unselected row and makes it active", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{1}, 1, 1}, 4, true, false) == TrackRowPress{{{1, 4}, 4, 4}, false});
}

TEST_CASE("command removes a selected row and hands active to the last remaining", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{1, 2, 5}, 2, 2}, 2, true, false) == TrackRowPress{{{1, 5}, 5, 5}, false});
}

TEST_CASE("command keeps the only selected row", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{2}, 2, 2}, 2, true, false) == TrackRowPress{{{2}, 2, 2}, false});
}

TEST_CASE("shift selects from the anchor and keeps the anchor", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{4}, 4, 4}, 1, false, true) == TrackRowPress{{{1, 2, 3, 4}, 1, 4}, false});
}

TEST_CASE("command wins over shift", "[ui][tracklist]")
{
    CHECK(pressTrackRow({{4}, 4, 4}, 1, true, true) == TrackRowPress{{{1, 4}, 1, 1}, false});
}

TEST_CASE("a plain double-click on a row of a multiple selection keeps the selection", "[ui][tracklist]")
{
    CHECK(doubleClickTrackRow({{1, 2, 3}, 1, 1}, 3, false, false) == TrackRowSelection{{1, 2, 3}, 3, 3});
}

TEST_CASE("a plain double-click on an unselected row selects it alone", "[ui][tracklist]")
{
    CHECK(doubleClickTrackRow({{1, 3}, 1, 1}, 2, false, false) == TrackRowSelection{{2}, 2, 2});
}

TEST_CASE("a command double-click that removed the row selects it alone", "[ui][tracklist]")
{
    CHECK(doubleClickTrackRow({{1, 2}, 1, 1}, 2, true, false) == TrackRowSelection{{2}, 2, 2});
}

TEST_CASE("a command double-click that added the row keeps the others", "[ui][tracklist]")
{
    CHECK(doubleClickTrackRow({{1}, 1, 1}, 3, true, false) == TrackRowSelection{{1, 3}, 3, 3});
}

TEST_CASE("a shift double-click keeps the range it selected", "[ui][tracklist]")
{
    CHECK(doubleClickTrackRow({{1}, 1, 1}, 3, false, true) == TrackRowSelection{{1, 2, 3}, 3, 3});
}

TEST_CASE("addTrackRow adds the row and makes it active", "[ui][tracklist]")
{
    CHECK(addTrackRow({{1}, 1, 1}, 3) == TrackRowSelection{{1, 3}, 3, 3});
}

TEST_CASE("addTrackRow on a selected row only moves the active row", "[ui][tracklist]")
{
    CHECK(addTrackRow({{1, 3}, 3, 3}, 1) == TrackRowSelection{{1, 3}, 1, 1});
}

TEST_CASE("A command double-click on a clip adds its row", "[ui][tracklist]")
{
    CHECK(doubleClickClipTrackRow({{1, 3}, 1, 1}, 3, true, false) == TrackRowSelection{{1, 3}, 3, 3});
    CHECK(doubleClickClipTrackRow({{1}, 1, 1}, 3, true, false) == TrackRowSelection{{1, 3}, 3, 3});
}

TEST_CASE("A plain double-click on a clip follows the row rule", "[ui][tracklist]")
{
    CHECK(doubleClickClipTrackRow({{1, 3}, 1, 1}, 3, false, false) == TrackRowSelection{{1, 3}, 3, 3});
    CHECK(doubleClickClipTrackRow({{1}, 1, 1}, 3, false, false) == TrackRowSelection{{3}, 3, 3});
}
