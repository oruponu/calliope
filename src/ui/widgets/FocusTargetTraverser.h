#pragma once

#include "ui/widgets/NoTabFocusTraverser.h"

// Clicking a part of the panel that takes no focus moves the focus to the target. Tab leaves the focus where it is.
class FocusTargetTraverser : public NoTabFocusTraverser
{
public:
    explicit FocusTargetTraverser(juce::Component& targetRef) : target(targetRef) {}

    juce::Component* getDefaultComponent(juce::Component*) override { return &target; }

private:
    juce::Component& target;
};
