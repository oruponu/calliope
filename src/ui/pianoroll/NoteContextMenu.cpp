#include "ui/pianoroll/NoteContextMenu.h"
#include "ui/commands/AppCommands.h"
#include "ui/pianoroll/DeleteMenuItem.h"

namespace NoteContextMenu
{
void show(juce::ApplicationCommandManager& commandManager, juce::Point<int> screenPosition, bool canDelete,
          std::function<void()> deleteSelection)
{
    juce::PopupMenu menu;
    menu.addCommandItem(&commandManager, AppCommands::cut);
    menu.addCommandItem(&commandManager, AppCommands::copy);
    menu.addItem(DeleteMenuItem::make(canDelete, std::move(deleteSelection)));

    menu.addSeparator();
    menu.addCommandItem(&commandManager, AppCommands::quantizeNotes);
    menu.addCommandItem(&commandManager, AppCommands::transposeNotes);
    menu.addCommandItem(&commandManager, AppCommands::changeNoteVelocity);
    menu.addCommandItem(&commandManager, AppCommands::changeNoteLength);
    menu.addCommandItem(&commandManager, AppCommands::legatoNotes);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPosition.x, screenPosition.y, 1, 1}));
}
} // namespace NoteContextMenu
