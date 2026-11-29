#pragma once

#include "engine/playback/PlaybackSnapshot.h"
#include "engine/render/MixdownRenderer.h"
#include "engine/transport/LoopRange.h"
#include "io/audio/WavFileWriter.h"
#include "plugin/PluginRenderSource.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <unordered_map>

enum class AudioExportResult
{
    Succeeded,
    Cancelled,
    Failed
};

class AudioExportJob : public juce::ThreadWithProgressWindow
{
public:
    AudioExportJob(PlaybackSnapshot snapshotValue,
                   std::unordered_map<TrackId, std::unique_ptr<PluginRenderSource>> sourcesValue, int startTick,
                   int endTick, double sampleRate, int blockSize, LoopRange loop,
                   std::unique_ptr<juce::TemporaryFile> temporaryFileValue, std::unique_ptr<WavFileWriter> writerValue,
                   juce::Component& owner, std::function<void(AudioExportResult)> completedCallback);

    void run() override;
    void threadComplete(bool userPressedCancel) override;

private:
    // Declaration order makes the renderer outlive none of its inputs and closes the writer before deleting the
    // temporary file.
    PlaybackSnapshot snapshot;
    std::unordered_map<TrackId, std::unique_ptr<PluginRenderSource>> sources;
    MixdownRenderer renderer;
    std::unique_ptr<juce::TemporaryFile> temporaryFile;
    std::unique_ptr<WavFileWriter> writer;
    juce::AudioBuffer<float> outputBuffer;
    std::function<void(AudioExportResult)> completed;
    bool cancelled = false;
    bool finishedWriting = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioExportJob)
};
