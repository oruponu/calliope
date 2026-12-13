#include "engine/render/MixdownRenderer.h"
#include "support/TrackContentTestHelpers.h"
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

using TrackContentTest::clipOf;

namespace
{
class HoldSource : public RenderSource
{
public:
    HoldSource(int latencySamples, int numChannels, int mixedChannels)
        : latencySamples(latencySamples), numChannels(numChannels), mixedChannels(mixedChannels),
          delayLine(static_cast<std::size_t>(latencySamples))
    {
    }

    int getLatencySamples() const override { return latencySamples; }

    int getNumBufferChannels() const override { return numChannels; }

    int getNumMixedChannels() const override { return mixedChannels; }

    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const PlayheadPosition&) override
    {
        receivedMidi += midi.getNumEvents();
        int rendered = 0;
        for (const auto metadata : midi)
        {
            const int position = std::clamp(metadata.samplePosition, rendered, buffer.getNumSamples());
            render(buffer, rendered, position - rendered);
            const auto message = metadata.getMessage();
            if (message.isNoteOn())
                ++activeNotes;
            else if (message.isNoteOff())
                activeNotes = std::max(0, activeNotes - 1);
            rendered = position;
        }
        render(buffer, rendered, buffer.getNumSamples() - rendered);
    }

    int getReceivedMidi() const { return receivedMidi; }

private:
    void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        for (int sample = startSample; sample < startSample + numSamples; ++sample)
        {
            const float input = activeNotes > 0 ? 0.25f : 0.0f;
            float output = input;
            if (!delayLine.empty())
            {
                output = delayLine[delayPosition];
                delayLine[delayPosition] = input;
                delayPosition = (delayPosition + 1) % delayLine.size();
            }
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                buffer.setSample(channel, sample, output);
        }
    }

    int latencySamples;
    int numChannels;
    int mixedChannels;
    std::vector<float> delayLine;
    std::size_t delayPosition = 0;
    int activeNotes = 0;
    int receivedMidi = 0;
};

class ConstantSource : public RenderSource
{
public:
    int getLatencySamples() const override { return 0; }

    int getNumBufferChannels() const override { return 2; }

    int getNumMixedChannels() const override { return 2; }

    void process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&, const PlayheadPosition&) override
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                buffer.setSample(channel, sample, 0.25f);
    }
};

class PositionSource : public RenderSource
{
public:
    explicit PositionSource(int latencySamples) : latencySamples(latencySamples) {}

    int getLatencySamples() const override { return latencySamples; }

    int getNumBufferChannels() const override { return 2; }

    int getNumMixedChannels() const override { return 2; }

    void process(juce::AudioBuffer<float>&, juce::MidiBuffer&, const PlayheadPosition& position) override
    {
        positions.push_back(position);
    }

    const std::vector<PlayheadPosition>& getPositions() const { return positions; }

private:
    int latencySamples;
    std::vector<PlayheadPosition> positions;
};

struct RenderedAudio
{
    std::vector<float> left;
    std::vector<float> right;
};

RenderedAudio renderAll(MixdownRenderer& renderer, int blockSize)
{
    RenderedAudio audio;
    juce::AudioBuffer<float> block(2, blockSize);
    while (!renderer.isFinished())
    {
        const int numSamples = renderer.renderNextBlock(block);
        audio.left.insert(audio.left.end(), block.getReadPointer(0), block.getReadPointer(0) + numSamples);
        audio.right.insert(audio.right.end(), block.getReadPointer(1), block.getReadPointer(1) + numSamples);
    }
    return audio;
}

std::pair<PlaybackSnapshot, TrackId> makeSingleNoteSnapshot(int startTick, int length)
{
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.setTrackOutputDestination(0, MidiTrack::OutputDestination::Plugin);
    seq.addNote(clipOf(seq, 0), {60, 100, startTick, length});
    const TrackId target = seq.getTrack(0).getId();
    return {PlaybackSnapshot::build(seq), target};
}
} // namespace

TEST_CASE("a note sounds from the sample its tick plays at", "[mixdown]")
{
    constexpr int blockSize = 512;
    const auto [rendered, target] = makeSingleNoteSnapshot(480, 480);
    HoldSource source(0, 2, 2);
    MixdownRenderer renderer(rendered, 0, 960, 48000.0, blockSize, {{target, &source}});

    const auto audio = renderAll(renderer, blockSize);

    REQUIRE(audio.left.size() > 48000);
    CHECK(audio.left[23999] == 0.0f);
    CHECK(audio.right[23999] == 0.0f);
    CHECK(audio.left[24000] == 0.25f);
    CHECK(audio.right[24000] == 0.25f);
    CHECK(audio.left[47999] == 0.25f);
    CHECK(audio.right[47999] == 0.25f);
    CHECK(audio.left[48000] == 0.0f);
    CHECK(audio.right[48000] == 0.0f);
}

TEST_CASE("a mono source is mixed into the left channel only", "[mixdown]")
{
    constexpr int blockSize = 512;
    const auto [rendered, target] = makeSingleNoteSnapshot(0, 480);
    HoldSource source(0, 1, 1);
    MixdownRenderer renderer(rendered, 0, 480, 48000.0, blockSize, {{target, &source}});

    const auto audio = renderAll(renderer, blockSize);

    CHECK(audio.left[0] == 0.25f);
    CHECK(std::all_of(audio.right.begin(), audio.right.end(), [](float sample) { return sample == 0.0f; }));
}

TEST_CASE("the outputs of sources are summed", "[mixdown]")
{
    constexpr int blockSize = 512;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    for (int track = 0; track < 2; ++track)
    {
        seq.setTrackOutputDestination(track, MidiTrack::OutputDestination::Plugin);
        seq.addNote(clipOf(seq, track), {60, 100, 0, 480});
    }
    const auto rendered = PlaybackSnapshot::build(seq);
    const TrackId firstTarget = seq.getTrack(0).getId();
    const TrackId secondTarget = seq.getTrack(1).getId();
    HoldSource first(0, 2, 2);
    HoldSource second(0, 2, 2);
    MixdownRenderer renderer(rendered, 0, 480, 48000.0, blockSize, {{firstTarget, &first}, {secondTarget, &second}});

    const auto audio = renderAll(renderer, blockSize);

    CHECK(audio.left[0] == 0.5f);
    CHECK(audio.right[0] == 0.5f);
}

TEST_CASE("events go only to the source of their route target", "[mixdown]")
{
    constexpr int blockSize = 512;
    const auto [rendered, target] = makeSingleNoteSnapshot(0, 480);
    HoldSource targetSource(0, 2, 2);
    HoldSource otherSource(0, 2, 2);
    MixdownRenderer renderer(rendered, 0, 480, 48000.0, blockSize,
                             {{target, &targetSource}, {TrackId{999}, &otherSource}});

    renderAll(renderer, blockSize);

    CHECK(targetSource.getReceivedMidi() > 0);
    CHECK(otherSource.getReceivedMidi() == 0);
}

TEST_CASE("sources with different latencies are aligned to the timeline", "[mixdown]")
{
    constexpr int blockSize = 512;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    for (int track = 0; track < 2; ++track)
    {
        seq.setTrackOutputDestination(track, MidiTrack::OutputDestination::Plugin);
        seq.addNote(clipOf(seq, track), {60, 100, 480, 480});
    }
    const auto rendered = PlaybackSnapshot::build(seq);
    const TrackId firstTarget = seq.getTrack(0).getId();
    const TrackId secondTarget = seq.getTrack(1).getId();
    HoldSource immediate(0, 2, 2);
    HoldSource delayed(300, 2, 2);
    MixdownRenderer renderer(rendered, 0, 960, 48000.0, blockSize,
                             {{firstTarget, &immediate}, {secondTarget, &delayed}});

    const auto audio = renderAll(renderer, blockSize);

    CHECK(audio.left[23999] == 0.0f);
    CHECK(audio.left[24000] == 0.5f);
    CHECK(audio.right[24000] == 0.5f);
    CHECK(audio.left[47999] == 0.5f);
    CHECK(audio.left[48000] == 0.0f);
}

TEST_CASE("the mix ends half a second after the sound stops", "[mixdown]")
{
    constexpr int blockSize = 512;
    const auto [rendered, target] = makeSingleNoteSnapshot(0, 1920);
    HoldSource source(0, 2, 2);
    MixdownRenderer renderer(rendered, 0, 1920, 48000.0, blockSize, {{target, &source}});

    const auto audio = renderAll(renderer, blockSize);

    CHECK(audio.left.size() >= 96000 + 24000);
    CHECK(audio.left.size() < 96000 + 24000 + blockSize);
}

TEST_CASE("a source that never falls silent stops ten seconds after the end", "[mixdown]")
{
    constexpr int blockSize = 512;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.setTrackOutputDestination(0, MidiTrack::OutputDestination::Plugin);
    const auto rendered = PlaybackSnapshot::build(seq);
    const TrackId target = seq.getTrack(0).getId();
    ConstantSource source;
    MixdownRenderer renderer(rendered, 0, 1920, 48000.0, blockSize, {{target, &source}});

    const auto audio = renderAll(renderer, blockSize);

    CHECK(audio.left.size() >= 96000 + 480000);
    CHECK(audio.left.size() < 96000 + 480000 + blockSize);
}

TEST_CASE("progress reaches one at the end of the range", "[mixdown]")
{
    constexpr int blockSize = 512;
    const auto [rendered, target] = makeSingleNoteSnapshot(0, 960);
    HoldSource source(0, 2, 2);
    MixdownRenderer renderer(rendered, 0, 960, 48000.0, blockSize, {{target, &source}});
    juce::AudioBuffer<float> block(2, blockSize);

    CHECK(renderer.getProgress() == 0.0);
    while (renderer.getProgress() < 1.0)
        renderer.renderNextBlock(block);
    CHECK(renderer.getProgress() == 1.0);
    renderer.renderNextBlock(block);
    CHECK(renderer.getProgress() == 1.0);
}

TEST_CASE("each source hears the position of its own events", "[mixdown]")
{
    constexpr int blockSize = 480;
    MidiSequence seq;
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    seq.addTrack(TrackContentTest::trackWithEmptyClip());
    const TrackId firstTarget = seq.getTrack(0).getId();
    const TrackId secondTarget = seq.getTrack(1).getId();
    const auto rendered = PlaybackSnapshot::build(seq);
    PositionSource immediate(0);
    PositionSource delayed(240);
    MixdownRenderer renderer(rendered, 0, 1920, 48000.0, blockSize,
                             {{firstTarget, &immediate}, {secondTarget, &delayed}});
    juce::AudioBuffer<float> block(2, blockSize);

    renderer.renderNextBlock(block);
    renderer.renderNextBlock(block);

    REQUIRE(immediate.getPositions().size() == 2);
    REQUIRE(delayed.getPositions().size() == 2);
    CHECK(immediate.getPositions()[0].ppq == Catch::Approx(-240.0 / 24000.0));
    CHECK(delayed.getPositions()[0].ppq == Catch::Approx(0.0));
    CHECK(immediate.getPositions()[1].ppq == Catch::Approx(-240.0 / 24000.0 + 0.02));
    CHECK(delayed.getPositions()[1].ppq == Catch::Approx(0.02));
}

TEST_CASE("the tail tells the sources playback has stopped", "[mixdown]")
{
    constexpr int blockSize = 480;
    const auto [rendered, target] = makeSingleNoteSnapshot(0, 480);
    PositionSource source(0);
    MixdownRenderer renderer(rendered, 0, 480, 48000.0, blockSize, {{target, &source}});

    renderAll(renderer, blockSize);

    const auto& positions = source.getPositions();
    REQUIRE(positions.size() > 51);
    CHECK(positions[49].playing);
    for (std::size_t block = 50; block < positions.size(); ++block)
    {
        CHECK(!positions[block].playing);
        CHECK(positions[block].ppq == Catch::Approx(1.0));
    }
}
