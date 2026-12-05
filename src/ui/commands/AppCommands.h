#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

struct AppCommands
{
    enum ID
    {
        newFile = 1,
        openFile,
        saveFile,
        quitApp,
        togglePlay,
        returnToStart,
        prevBar,
        nextBar,
        switchToEditTool,
        switchToSelectTool,
        toggleSnap,
        undo,
        redo,
        cut,
        copy,
        paste,
        selectAll,
        moveNotesUp,
        moveNotesDown,
        moveSelectionPrev,
        moveSelectionNext,
        scrollViewUp,
        scrollViewDown,
        scrollViewLeft,
        scrollViewRight,
        zoomInHorizontal,
        zoomOutHorizontal,
        zoomInVertical,
        zoomOutVertical,
        zoomReset,
        toggleLoop,
        openAudioSettings,
        saveFileAs,
        importMidi,
        exportMidi,
        exportAudio,
        toggleMetronome,
        toggleRecord,
        quantizeNotes,
        toggleInputQuantize,
        toggleCountIn,
        showMetronomeSettings,
        insertSilence,
        deleteTime,
        transposeNotes,
        changeNoteVelocity,
        changeNoteLength,
        legatoNotes
    };

    static void getAllCommands(juce::Array<juce::CommandID>& commands);
    static void getCommandInfo(juce::CommandID commandID, juce::ApplicationCommandInfo& result);
};
