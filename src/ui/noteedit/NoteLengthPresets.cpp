#include "ui/noteedit/NoteLengthPresets.h"
#include <algorithm>

int NoteLengthPresets::ticks(int ticksPerQuarterNote, int denominator)
{
    const long long wholeNoteTicks = static_cast<long long>(ticksPerQuarterNote) * 4;
    return std::max(1, static_cast<int>((wholeNoteTicks + denominator / 2) / denominator));
}
