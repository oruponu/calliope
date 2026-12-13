#pragma once

#include "app/ActiveClipLinks.h"
#include "app/AudioMidiHost.h"
#include "app/PlayheadLinks.h"
#include "app/SelectionLinks.h"
#include "document/Document.h"
#include "engine/PlaybackEngine.h"
#include "session/MidiThruSync.h"
#include "session/PlaybackSync.h"
#include "session/Recorder.h"
#include "ui/arrangement/ArrangementPanel.h"
#include "ui/eventlist/EventListComponent.h"
#include "ui/export/AudioExportController.h"
#include "ui/file/FileOperations.h"
#include "ui/file/RecoveryController.h"
#include "ui/menu/MainMenuModel.h"
#include "ui/noteedit/NoteEditLauncher.h"
#include "ui/pianoroll/PianoRollPanel.h"
#include "ui/plugin/PluginCatalogController.h"
#include "ui/plugin/PluginEditorController.h"
#include "ui/plugin/TrackOutputController.h"
#include "ui/time/TimeEditLauncher.h"
#include "ui/tracklist/TrackListActions.h"
#include "ui/transport/MetronomeSettingsController.h"
#include "ui/transport/TransportBarComponent.h"
#include "ui/widgets/Divider.h"
#include "ui/widgets/PanelFrame.h"
#include "ui/window/AudioSettingsDialog.h"
#include <functional>
#include <juce_gui_extra/juce_gui_extra.h>
#include <optional>

class MainComponent : public juce::Component,
                      public juce::ApplicationCommandTarget,
                      public juce::FileDragAndDropTarget,
                      public juce::ChangeListener,
                      public juce::FocusChangeListener
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;
    std::unique_ptr<juce::ComponentTraverser> createKeyboardFocusTraverser() override;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    void globalFocusChanged(juce::Component* focusedComponent) override;

    juce::ApplicationCommandTarget* getNextCommandTarget() override;
    void getAllCommands(juce::Array<juce::CommandID>& commands) override;
    void getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo& result) override;
    bool perform(const InvocationInfo& info) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    // next runs with the file operation still in progress and is meant to quit the app.
    void saveIfNeededThen(std::function<void()> next);
    void stopAutoSaveAndDiscardRecovery();

    // Leaves both the arrangement and the piano roll panel their minimum heights.
    int getMinimumHeight() const;

private:
    void toggleInputQuantize();
    void updateInputQuantize();
    void updateFocusBorder();
    // Keeps both the arrangement's frame and the piano roll panel's frame at least their minimum heights.
    int limitArrangementHeight(int height, int columnHeight) const;
    void stopPlayback();
    void toggleRecording();
    void onSequenceLoaded();
    void updateTitleBar();
    PlaybackTrackContext makeTrackContext(int trackIndex) const;

    Document document;
    AudioMidiHost audio{[this](const juce::String& id) { recorder.releaseSource(id); }};
    PlaybackSync playbackSync{audio.getPlaybackEngine(), document.getSequence()};
    PluginCatalogController pluginCatalog{audio.getPluginHost().getFormatManager()};
    TrackOutputController trackOutput{audio.getPluginHost(), document, audio.getPlaybackEngine(), pluginCatalog,
                                      [this](TrackId trackId) { editorController.showEditor(trackId); }};
    PluginEditorController editorController{audio.getPluginHost(), *this, commandManager, *this};

    TransportBarComponent transportBar{document, audio.getPlaybackEngine()};

    EditClipboard clipboard;
    DisplayedTimeline displayedTimeline;
    PianoRollPanel pianoRollPanel{document.getHistory(), clipboard, displayedTimeline, commandManager};
    NoteEditLauncher noteEditLauncher{pianoRollPanel, document, *this};
    ArrangementPanel arrangementPanel{document.getHistory(), clipboard, displayedTimeline};
    TrackListActions trackListActions{arrangementPanel.getTrackList(), document, audio.getPlaybackEngine()};
    MidiThruSync midiThruSync{document.getSequence(), audio.getMidiThru(),
                              [this] { return arrangementPanel.getTrackList().getActiveTrackIndex(); }};
    Recorder recorder{document.getSequence(), document.getHistory(), audio.getPlaybackEngine(),
                      audio.getRecordingInbox(),
                      [this] { return arrangementPanel.getTrackList().getActiveTrackIndex(); }};

    TimeEditLauncher timeEdits{document, audio.getPlaybackEngine(), recorder, *this, [this]
                               {
                                   pianoRollPanel.clearSelections();
                                   arrangementPanel.clearStripSelection();
                               }};

    Divider arrangementDivider{Divider::Horizontal, Divider::Gutter};
    Divider eventListDivider{Divider::Vertical, Divider::Gutter};
    // Unset until the divider is dragged, and until then the arrangement takes 40% of the left column.
    std::optional<int> arrangementHeight;
    int arrangementHeightOnDragStart = 0;
    int eventListWidth = 280;
    int eventListWidthOnDragStart = 280;

    EventListComponent eventList{document.getHistory()};
    PlayheadLinks playheadLinks{arrangementPanel,          pianoRollPanel, eventList, transportBar,
                                audio.getPlaybackEngine(), *this};
    ActiveClipLinks activeClipLinks{document.getSequence(),
                                    pianoRollPanel,
                                    eventList,
                                    arrangementPanel,
                                    [this] { return arrangementPanel.getTrackList().getActiveTrackIndex(); },
                                    [this] { return static_cast<int>(audio.getPlaybackEngine().getCurrentTick()); }};
    SelectionLinks selectionLinks{pianoRollPanel, eventList, arrangementPanel, [this]
                                  {
                                      activeClipLinks.activeTrackChanged();
                                      midiThruSync.activeTrackChanged();
                                      recorder.activeTrackChanged();
                                  }};

    enum class FocusPanel
    {
        Arrangement,
        PianoRoll,
        EventList
    };
    FocusPanel focusedPanel = FocusPanel::PianoRoll;
    PanelFrame arrangementFrame;
    PanelFrame pianoRollFrame;
    PanelFrame eventListFrame;

    juce::ApplicationCommandManager commandManager;

    MainMenuModel mainMenuModel{commandManager,
                                pluginCatalog,
                                trackOutput,
                                audio.getMidiOutput(),
                                audio.getAudioDeviceManager(),
                                audio.getUserDisabledMidiInputs(),
                                [this]
                                {
                                    showAudioSettingsDialog(
                                        audio.getAudioDeviceManager(),
                                        getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
                                }};

    juce::MenuBarComponent menuBar;

    bool inputQuantizeEnabled = false;
    MetronomeSettingsController metronomeSettings{
        transportBar, audio.getPlaybackEngine(), audio.getMetronome(), commandManager, *this, *this};

    bool fileDragOver = false;
    FileOperations fileOperations{document, recorder, audio.getPluginHost(), [this]
                                  {
                                      onSequenceLoaded();
                                      updateTitleBar();
                                  }};
    AudioExportController audioExport{
        document, audio.getPlaybackEngine(), audio.getPluginHost(), recorder, audio.getAudioDeviceManager(),
        *this,    [this] { stopPlayback(); }};
    RecoveryController recovery{document, audio.getPlaybackEngine(), recorder, fileOperations, audioExport};

    static constexpr int menuBarHeight = 30;
    static constexpr int transportBarHeight = 64;
    static constexpr int panelGap = 6;
    static constexpr int panelPadding = 4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
