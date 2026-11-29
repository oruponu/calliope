#include "ui/export/AudioExportJob.h"
#include <utility>

namespace
{
std::unordered_map<TrackId, RenderSource*>
renderSources(const std::unordered_map<TrackId, std::unique_ptr<PluginRenderSource>>& sources)
{
    std::unordered_map<TrackId, RenderSource*> result;
    result.reserve(sources.size());
    for (const auto& [trackId, source] : sources)
        result.emplace(trackId, source.get());
    return result;
}
} // namespace

AudioExportJob::AudioExportJob(PlaybackSnapshot snapshotValue,
                               std::unordered_map<TrackId, std::unique_ptr<PluginRenderSource>> sourcesValue,
                               int startTick, int endTick, double sampleRate, int blockSize, LoopRange loop,
                               std::unique_ptr<juce::TemporaryFile> temporaryFileValue,
                               std::unique_ptr<WavFileWriter> writerValue, juce::Component& owner,
                               std::function<void(AudioExportResult)> completedCallback)
    : ThreadWithProgressWindow("Export Audio", true, true, -1, {}, &owner), snapshot(std::move(snapshotValue)),
      sources(std::move(sourcesValue)),
      renderer(snapshot, startTick, endTick, sampleRate, blockSize, renderSources(sources), loop),
      temporaryFile(std::move(temporaryFileValue)), writer(std::move(writerValue)), outputBuffer(2, blockSize),
      completed(std::move(completedCallback))
{
    setStatusMessage("Exporting audio...");
}

void AudioExportJob::run()
{
    while (!renderer.isFinished())
    {
        if (threadShouldExit())
        {
            cancelled = true;
            return;
        }

        const int numSamples = renderer.renderNextBlock(outputBuffer);
        if (threadShouldExit())
        {
            cancelled = true;
            return;
        }
        if (numSamples > 0 && !writer->write(outputBuffer, numSamples))
            return;
        setProgress(renderer.getProgress());
    }

    if (threadShouldExit())
    {
        cancelled = true;
        return;
    }
    finishedWriting = writer->finish();
}

void AudioExportJob::threadComplete(bool userPressedCancel)
{
    writer.reset();

    AudioExportResult result = AudioExportResult::Failed;
    if (userPressedCancel || cancelled)
        result = AudioExportResult::Cancelled;
    else if (finishedWriting && temporaryFile->overwriteTargetFileWithTemporary())
        result = AudioExportResult::Succeeded;

    completed(result);
}
