#include "ui/tracklist/TrackRowMetrics.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("track rows end with the add button row", "[ui][tracklist]")
{
    CHECK(TrackRowMetrics::rowsHeight(0) == 44);
    CHECK(TrackRowMetrics::rowsHeight(3) == 3 * 48 + 44);
}
