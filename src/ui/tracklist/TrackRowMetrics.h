#pragma once

namespace TrackRowMetrics
{
inline constexpr int trackRowHeight = 48;
inline constexpr int addButtonRowHeight = 44;

constexpr int rowsHeight(int numTracks)
{
    return numTracks * trackRowHeight + addButtonRowHeight;
}
} // namespace TrackRowMetrics
