#include "ui/export/AudioExportController.h"
#include "document/Document.h"
#include "engine/PlaybackEngine.h"
#include "engine/playback/PlaybackSnapshot.h"
#include "engine/render/ExportScope.h"
#include "plugin/PluginRenderSource.h"
#include "plugin/VstPluginHost.h"
#include "session/Recorder.h"
#include "settings/AppProperties.h"
#include "ui/export/AudioExportJob.h"
#include <unordered_map>
#include <utility>

namespace
{
constexpr auto bitDepthSetting = "audioExportBitDepth";

WavBitDepth loadBitDepth()
{
    const int value = getAppProperties().getUserSettings()->getIntValue(bitDepthSetting, 24);
    if (value == 16)
        return WavBitDepth::Int16;
    if (value == 32)
        return WavBitDepth::Float32;
    return WavBitDepth::Int24;
}

int bitDepthValue(WavBitDepth bitDepth)
{
    switch (bitDepth)
    {
    case WavBitDepth::Int16:
        return 16;
    case WavBitDepth::Float32:
        return 32;
    case WavBitDepth::Int24:
    default:
        return 24;
    }
}
} // namespace

AudioExportController::AudioExportController(Document& documentRef, PlaybackEngine& playbackEngineRef,
                                             VstPluginHost& pluginHostRef, const Recorder& recorderRef,
                                             juce::AudioDeviceManager& audioDeviceManagerRef,
                                             juce::Component& dialogOwnerRef,
                                             std::function<void()> stopPlaybackCallback)
    : document(documentRef), playbackEngine(playbackEngineRef), pluginHost(pluginHostRef), recorder(recorderRef),
      audioDeviceManager(audioDeviceManagerRef), dialogOwner(dialogOwnerRef),
      stopPlayback(std::move(stopPlaybackCallback))
{
}

AudioExportController::~AudioExportController()
{
    shutDown();
}

bool AudioExportController::canExport() const
{
    auto* device = audioDeviceManager.getCurrentAudioDevice();
    return !recorder.isRecording() && device != nullptr && device->isOpen() && !exporting;
}

bool AudioExportController::isExporting() const
{
    return exporting;
}

void AudioExportController::showDialog()
{
    if (!canExport())
        return;

    const auto audible = PlaybackSnapshot::build(document.getSequence());
    const auto scope =
        makeExportScope(audible, [this](TrackId trackId) { return pluginHost.getPluginProcessor(trackId) != nullptr; });
    const auto endTick = songEndTick(scope.rendered);
    const AudioExportSummary summary{endTick.has_value(),
                                     playbackEngine.getLoopEndTick() > playbackEngine.getLoopStartTick(),
                                     scope.midiDeviceTracks, scope.missingPluginTracks, pluginHost.getSampleRate()};

    AudioExportDialog::launch(
        summary, loadBitDepth(),
        [safeThis = juce::WeakReference<AudioExportController>(this)](AudioExportChoice choice)
        {
            if (safeThis != nullptr)
                safeThis->chooseFile(choice);
        },
        dialogOwner);
}

void AudioExportController::chooseFile(AudioExportChoice choice)
{
    getAppProperties().getUserSettings()->setValue(bitDepthSetting, bitDepthValue(choice.bitDepth));

    const auto initialFile =
        document.getFile() == juce::File{} ? juce::File{} : document.getFile().withFileExtension(".wav");
    fileChooser = std::make_unique<juce::FileChooser>("Export Audio File", initialFile, "*.wav");
    fileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
            juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis = juce::WeakReference<AudioExportController>(this), choice](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;
            const auto file = chooser.getResult();
            if (file != juce::File{})
                safeThis->startExport(file, choice);
        });
}

void AudioExportController::startExport(const juce::File& file, AudioExportChoice choice)
{
    if (!canExport())
        return;

    stopPlayback();
    auto scope = makeExportScope(PlaybackSnapshot::build(document.getSequence()),
                                 [this](TrackId trackId) { return pluginHost.getPluginProcessor(trackId) != nullptr; });
    const auto wholeSongEnd = songEndTick(scope.rendered);
    const int startTick = choice.range == AudioExportRange::Loop ? playbackEngine.getLoopStartTick() : 0;
    const int endTick =
        choice.range == AudioExportRange::Loop ? playbackEngine.getLoopEndTick() : wholeSongEnd.value_or(startTick);
    const double sampleRate = pluginHost.getSampleRate();
    const int blockSize = pluginHost.getBlockSize();
    if (endTick <= startTick || sampleRate <= 0.0 || blockSize <= 0)
    {
        showWriteError();
        return;
    }

    exporting = true;
    const auto processors = pluginHost.beginOfflineRender();
    std::unordered_map<TrackId, std::unique_ptr<PluginRenderSource>> sources;
    bool missingSource = false;
    for (const auto& context : scope.rendered.contexts)
    {
        if (sources.contains(context.routeTarget))
            continue;
        const auto processor = processors.find(context.routeTarget);
        if (processor == processors.end() || processor->second == nullptr)
        {
            missingSource = true;
            break;
        }
        sources.emplace(context.routeTarget, std::make_unique<PluginRenderSource>(*processor->second));
    }

    auto temporaryFile = std::make_unique<juce::TemporaryFile>(file);
    auto writer =
        missingSource ? nullptr : WavFileWriter::create(temporaryFile->getFile(), sampleRate, choice.bitDepth);
    if (writer == nullptr)
    {
        sources.clear();
        pluginHost.endOfflineRender();
        exporting = false;
        showWriteError();
        return;
    }

    job = std::make_unique<AudioExportJob>(
        std::move(scope.rendered), std::move(sources), startTick, endTick, sampleRate, blockSize,
        LoopRange{playbackEngine.isLoopEnabled(), playbackEngine.getLoopStartTick(), playbackEngine.getLoopEndTick()},
        std::move(temporaryFile), std::move(writer), dialogOwner,
        [safeThis = juce::WeakReference<AudioExportController>(this)](AudioExportResult result)
        {
            juce::MessageManager::callAsync(
                [safeThis, result]
                {
                    if (safeThis == nullptr)
                        return;
                    safeThis->finishExport();
                    if (result == AudioExportResult::Failed)
                        safeThis->showWriteError();
                });
        });
    job->launchThread();
}

void AudioExportController::shutDown()
{
    if (job != nullptr)
        job->stopThread(-1);
    finishExport();
}

void AudioExportController::finishExport()
{
    if (job == nullptr)
        return;
    job.reset();
    pluginHost.endOfflineRender();
    exporting = false;
}

void AudioExportController::showWriteError()
{
    alertBox = juce::AlertWindow::showScopedAsync(juce::MessageBoxOptions()
                                                      .withIconType(juce::MessageBoxIconType::WarningIcon)
                                                      .withTitle("Export Audio")
                                                      .withMessage("The audio file could not be written.")
                                                      .withButton("OK", 0),
                                                  nullptr);
}
