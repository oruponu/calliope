#pragma once

#include <functional>
#include <juce_core/juce_core.h>
#include <optional>

struct PresetButton
{
    juce::String label;
    std::function<std::optional<int>(int current)> valueFrom;
};
