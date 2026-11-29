#pragma once

#include "engine/playhead/PlayheadPosition.h"
#include <juce_audio_basics/juce_audio_basics.h>

// Sets only the fields PlayheadPosition holds; loop points only when it has them.
juce::AudioPlayHead::PositionInfo toPositionInfo(const PlayheadPosition& position);
