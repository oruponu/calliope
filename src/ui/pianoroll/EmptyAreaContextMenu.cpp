#include "ui/pianoroll/EmptyAreaContextMenu.h"
#include "ui/commands/AppCommands.h"
#include "ui/pianoroll/DeleteMenuItem.h"

namespace EmptyAreaContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition, bool canDelete,
          std::function<void()> deleteSelection)
{
    juce::PopupMenu menu;
    menu.addCommandItem(&commandManager, AppCommands::cut);
    menu.addCommandItem(&commandManager, AppCommands::copy);
    menu.addCommandItem(&commandManager, AppCommands::paste);
    menu.addItem(DeleteMenuItem::make(canDelete, std::move(deleteSelection)));
    menu.addSeparator();
    menu.addCommandItem(&commandManager, AppCommands::selectAll);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPosition.x, screenPosition.y, 1, 1}));
}
} // namespace EmptyAreaContextMenu
