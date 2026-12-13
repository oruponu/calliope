#pragma once

struct ClipRange
{
    int start = 0;
    int length = 0;
    int contentOffset = 0;
    // Added to every content tick so that contentOffset stays at or above 0.
    int contentShift = 0;

    bool operator==(const ClipRange&) const = default;
};
