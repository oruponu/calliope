#include "ui/pianoroll/NoteContextMenu.h"

namespace NoteContextMenu
{
void show(juce::Point<int> screenPosition, std::function<void()> deleteNotes)
{
    juce::PopupMenu menu;

    juce::PopupMenu::Item deleteItem("Delete");
    deleteItem.shortcutKeyDescription = "Del";
    deleteItem.action = std::move(deleteNotes);
    menu.addItem(std::move(deleteItem));

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPosition.x, screenPosition.y, 1, 1}));
}
} // namespace NoteContextMenu
