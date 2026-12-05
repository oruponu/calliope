#include "ui/menu/MainMenuModel.h"
#include "device/MidiDeviceOutput.h"
#include "device/UserDisabledMidiInputs.h"
#include "settings/AppProperties.h"
#include "ui/commands/AppCommands.h"
#include "ui/plugin/PluginCatalogController.h"
#include "ui/plugin/TrackOutputController.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <utility>

MainMenuModel::MainMenuModel(juce::ApplicationCommandManager& commandManagerRef,
                             PluginCatalogController& pluginCatalogRef, TrackOutputController& trackOutputRef,
                             MidiDeviceOutput& midiOutputRef, juce::AudioDeviceManager& audioDeviceManagerRef,
                             UserDisabledMidiInputs& userDisabledMidiInputsRef,
                             std::function<void()> showAudioSettingsCallback)
    : commandManager(commandManagerRef), pluginCatalog(pluginCatalogRef), trackOutput(trackOutputRef),
      midiOutput(midiOutputRef), audioDeviceManager(audioDeviceManagerRef),
      userDisabledMidiInputs(userDisabledMidiInputsRef), showAudioSettings(std::move(showAudioSettingsCallback))
{
    setApplicationCommandManagerToWatch(&commandManager);
}

juce::StringArray MainMenuModel::getMenuBarNames()
{
    return {"File", "Edit", "Event", "View", "Plugins", "Settings"};
}

juce::PopupMenu MainMenuModel::getMenuForIndex(int menuIndex, const juce::String&)
{
    juce::PopupMenu menu;
    if (menuIndex == 0)
    {
        menu.addCommandItem(&commandManager, AppCommands::newFile);
        menu.addCommandItem(&commandManager, AppCommands::openFile);
        menu.addCommandItem(&commandManager, AppCommands::saveFile);
        menu.addCommandItem(&commandManager, AppCommands::saveFileAs);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::importMidi);
        menu.addCommandItem(&commandManager, AppCommands::exportMidi);
        menu.addCommandItem(&commandManager, AppCommands::exportAudio);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::quitApp);
    }
    else if (menuIndex == 1)
    {
        menu.addCommandItem(&commandManager, AppCommands::undo);
        menu.addCommandItem(&commandManager, AppCommands::redo);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::cut);
        menu.addCommandItem(&commandManager, AppCommands::copy);
        menu.addCommandItem(&commandManager, AppCommands::paste);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::selectAll);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::insertSilence);
        menu.addCommandItem(&commandManager, AppCommands::deleteTime);
    }
    else if (menuIndex == 2)
    {
        menu.addCommandItem(&commandManager, AppCommands::quantizeNotes);
        menu.addCommandItem(&commandManager, AppCommands::transposeNotes);
        menu.addCommandItem(&commandManager, AppCommands::changeNoteVelocity);
        menu.addCommandItem(&commandManager, AppCommands::changeNoteLength);
        menu.addCommandItem(&commandManager, AppCommands::legatoNotes);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::toggleInputQuantize);
    }
    else if (menuIndex == 3)
    {
        menu.addCommandItem(&commandManager, AppCommands::zoomInHorizontal);
        menu.addCommandItem(&commandManager, AppCommands::zoomOutHorizontal);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::zoomInVertical);
        menu.addCommandItem(&commandManager, AppCommands::zoomOutVertical);
        menu.addSeparator();
        menu.addCommandItem(&commandManager, AppCommands::zoomReset);
    }
    else if (menuIndex == 4)
    {
        menu = buildPluginMenu();
    }
    else if (menuIndex == 5)
    {
        juce::PopupMenu::Item audioSettingsItem;
        audioSettingsItem.itemID = AppCommands::openAudioSettings;
        audioSettingsItem.text = "Audio Settings...";
        audioSettingsItem.action = [this]() { showAudioSettings(); };
        menu.addItem(audioSettingsItem);

        menu.addSeparator();

        juce::PopupMenu midiInputMenu;
        const auto inputs = juce::MidiInput::getAvailableDevices();

        if (inputs.isEmpty())
        {
            midiInputMenu.addItem(juce::PopupMenu::Item("(No devices available)").setEnabled(false));
        }
        else
        {
            for (const auto& device : inputs)
            {
                midiInputMenu.addItem(juce::PopupMenu::Item(device.name)
                                          .setTicked(audioDeviceManager.isMidiInputDeviceEnabled(device.identifier))
                                          .setAction(
                                              [this, id = device.identifier]()
                                              {
                                                  const bool enable = !audioDeviceManager.isMidiInputDeviceEnabled(id);
                                                  userDisabledMidiInputs.setEnabled(id, enable);
                                              }));
            }
        }

        menu.addSubMenu("MIDI Input", midiInputMenu);

        juce::PopupMenu midiOutputMenu;
        auto devices = juce::MidiOutput::getAvailableDevices();
        auto currentId = midiOutput.getCurrentDeviceIdentifier();

        if (devices.isEmpty())
        {
            midiOutputMenu.addItem(juce::PopupMenu::Item("(No devices available)").setEnabled(false));
        }
        else
        {
            for (const auto& device : devices)
            {
                bool isCurrent = (device.identifier == currentId);
                midiOutputMenu.addItem(juce::PopupMenu::Item(device.name)
                                           .setTicked(isCurrent)
                                           .setAction(
                                               [this, id = device.identifier]()
                                               {
                                                   if (midiOutput.open(id))
                                                       getAppProperties().getUserSettings()->setValue(
                                                           "midiOutputDeviceId", id);
                                               }));
            }
        }

        menu.addSubMenu("MIDI Output", midiOutputMenu);
    }
    return menu;
}

void MainMenuModel::menuItemSelected(int menuItemID, int)
{
    int index = juce::KnownPluginList::getIndexChosenByMenu(pluginMenuSnapshot, menuItemID);
    if (index >= 0)
        trackOutput.attachPluginToFirstTrack(pluginMenuSnapshot.getReference(index));
}

juce::PopupMenu MainMenuModel::buildPluginMenu()
{
    juce::PopupMenu menu;

    juce::PopupMenu::Item loadPluginItemEntry;
    loadPluginItemEntry.itemID = PluginMenuItemID::loadPluginItem;
    loadPluginItemEntry.text = "Load Plugin...";
    loadPluginItemEntry.action = [this]() { trackOutput.attachPluginToFirstTrackViaFileChooser(); };
    menu.addItem(loadPluginItemEntry);

    pluginMenuSnapshot = pluginCatalog.getTypes();
    juce::PopupMenu scannedSubmenu;
    juce::KnownPluginList::addToMenu(scannedSubmenu, pluginMenuSnapshot, juce::KnownPluginList::sortByManufacturer);
    menu.addSubMenu("Load Scanned Plugin", scannedSubmenu, !pluginMenuSnapshot.isEmpty());

    menu.addSeparator();

    juce::PopupMenu::Item manageItem;
    manageItem.itemID = PluginMenuItemID::managePluginsItem;
    manageItem.text = "Manage Plugins...";
    manageItem.action = [this]() { pluginCatalog.showManageDialog(); };
    menu.addItem(manageItem);

    return menu;
}
