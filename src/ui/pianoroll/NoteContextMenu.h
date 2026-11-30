#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace NoteContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition,
          std::function<void()> deleteNotes);
} // namespace NoteContextMenu
