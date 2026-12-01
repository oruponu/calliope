#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace DeleteMenuItem
{
// The Delete key has no command, so its shortcut is written out.
inline juce::PopupMenu::Item make(bool enabled, std::function<void()> deleteSelection)
{
    juce::PopupMenu::Item item("Delete");
    item.shortcutKeyDescription = "Del";
    item.isEnabled = enabled;
    item.action = std::move(deleteSelection);
    return item;
}
} // namespace DeleteMenuItem
