#include "ui/pianoroll/EmptyAreaContextMenu.h"
#include "ui/commands/AppCommands.h"

namespace EmptyAreaContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition)
{
    juce::PopupMenu menu;
    menu.addCommandItem(&commandManager, AppCommands::cut);
    menu.addCommandItem(&commandManager, AppCommands::copy);
    menu.addCommandItem(&commandManager, AppCommands::paste);
    menu.addSeparator();
    menu.addCommandItem(&commandManager, AppCommands::selectAll);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPosition.x, screenPosition.y, 1, 1}));
}
} // namespace EmptyAreaContextMenu
