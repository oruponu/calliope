#include "ui/pianoroll/NoteContextMenu.h"
#include "ui/commands/AppCommands.h"

namespace NoteContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition,
          std::function<void()> deleteNotes)
{
    juce::PopupMenu menu;
    menu.addCommandItem(&commandManager, AppCommands::cut);
    menu.addCommandItem(&commandManager, AppCommands::copy);

    juce::PopupMenu::Item deleteItem("Delete");
    deleteItem.shortcutKeyDescription = "Del";
    deleteItem.action = std::move(deleteNotes);
    menu.addItem(std::move(deleteItem));

    menu.addSeparator();
    menu.addCommandItem(&commandManager, AppCommands::quantizeNotes);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPosition.x, screenPosition.y, 1, 1}));
}
} // namespace NoteContextMenu
