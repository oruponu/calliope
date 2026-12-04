#pragma once

#include "ui/widgets/ResettableSlider.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

// Reports the wheel instead of moving by a proportion of the range, when onWheel is set.
class WheelSlider : public ResettableSlider
{
public:
    // direction is +1 (up) or -1 (down)
    std::function<void(int direction)> onWheel;

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (onWheel && wheel.deltaY != 0.0f)
            onWheel(wheel.deltaY > 0.0f ? 1 : -1);
        else
            ResettableSlider::mouseWheelMove(e, wheel);
    }
};
