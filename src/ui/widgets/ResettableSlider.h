#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ResettableSlider : public juce::Slider
{
public:
    // Ctrl/Cmd+click sets the slider to value.
    void setResetValue(double value) { setDoubleClickReturnValue(true, value, juce::ModifierKeys::commandModifier); }

    // setDoubleClickReturnValue also turns on resetting by double-click, which this slider ignores.
    void mouseDoubleClick(const juce::MouseEvent&) override {}
};
