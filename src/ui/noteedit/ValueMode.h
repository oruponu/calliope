#pragma once

#include <juce_core/juce_core.h>

struct ValueMode
{
    juce::String name;
    juce::String valueLabel;
    int minimum;
    int maximum;
    int defaultValue;
    juce::String suffix;
    bool showsSign = false;
    bool presetsEnabled = false;
};
