#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace EmptyAreaContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition, bool canDelete,
          std::function<void()> deleteSelection);
} // namespace EmptyAreaContextMenu
