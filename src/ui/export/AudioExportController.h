#pragma once

#include "ui/export/AudioExportDialog.h"
#include <functional>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class AudioExportJob;
class Document;
class PlaybackEngine;
class Recorder;
class VstPluginHost;

class AudioExportController
{
public:
    AudioExportController(Document& documentRef, PlaybackEngine& playbackEngineRef, VstPluginHost& pluginHostRef,
                          const Recorder& recorderRef, juce::AudioDeviceManager& audioDeviceManagerRef,
                          juce::Component& dialogOwnerRef, std::function<void()> stopPlaybackCallback);
    ~AudioExportController();

    // False without an open audio device, or while recording or another export is active.
    bool canExport() const;
    bool isExporting() const;
    void showDialog();
    // Stops an active export and returns the plugins to real-time processing. Call before the audio device closes.
    void shutDown();

private:
    void chooseFile(AudioExportChoice choice);
    void startExport(const juce::File& file, AudioExportChoice choice);
    void finishExport();
    void showWriteError();

    Document& document;
    PlaybackEngine& playbackEngine;
    VstPluginHost& pluginHost;
    const Recorder& recorder;
    juce::AudioDeviceManager& audioDeviceManager;
    juce::Component& dialogOwner;
    std::function<void()> stopPlayback;
    bool exporting = false;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<AudioExportJob> job;
    juce::ScopedMessageBox alertBox;

    JUCE_DECLARE_WEAK_REFERENCEABLE(AudioExportController)
    JUCE_DECLARE_NON_COPYABLE(AudioExportController)
};
