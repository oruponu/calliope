#pragma once

namespace NoteLengthPresets
{
// Rounds the note fraction to the nearest tick, with half values rounded up and a one-tick minimum.
int ticks(int ticksPerQuarterNote, int denominator);
} // namespace NoteLengthPresets
