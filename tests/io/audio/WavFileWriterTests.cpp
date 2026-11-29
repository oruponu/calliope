#include "io/audio/WavFileWriter.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <memory>

using Catch::Matchers::WithinAbs;

namespace
{
std::unique_ptr<juce::AudioFormatReader> readWav(const juce::File& file)
{
    juce::WavAudioFormat format;
    return std::unique_ptr<juce::AudioFormatReader>(format.createReaderFor(new juce::FileInputStream(file), true));
}
} // namespace

TEST_CASE("a 24-bit file is written as stereo PCM at the given rate", "[wav]")
{
    juce::TemporaryFile temp(".wav");
    auto writer = WavFileWriter::create(temp.getFile(), 48000.0, WavBitDepth::Int24);
    REQUIRE(writer != nullptr);

    juce::AudioBuffer<float> buffer(2, 3);
    buffer.setSample(0, 0, -0.75f);
    buffer.setSample(0, 1, 0.25f);
    buffer.setSample(0, 2, 0.5f);
    buffer.setSample(1, 0, 0.125f);
    buffer.setSample(1, 1, -0.5f);
    buffer.setSample(1, 2, 0.75f);
    REQUIRE(writer->write(buffer, buffer.getNumSamples()));
    REQUIRE(writer->finish());

    auto reader = readWav(temp.getFile());
    REQUIRE(reader != nullptr);
    CHECK(reader->sampleRate == 48000.0);
    CHECK(reader->numChannels == 2);
    CHECK(reader->bitsPerSample == 24);
    CHECK_FALSE(reader->usesFloatingPointData);

    juce::AudioBuffer<float> readBuffer(2, 3);
    REQUIRE(reader->read(&readBuffer, 0, readBuffer.getNumSamples(), 0, true, true));
    CHECK_THAT(readBuffer.getSample(0, 0), WithinAbs(-0.75f, 1.0e-5f));
    CHECK_THAT(readBuffer.getSample(0, 1), WithinAbs(0.25f, 1.0e-5f));
    CHECK_THAT(readBuffer.getSample(0, 2), WithinAbs(0.5f, 1.0e-5f));
    CHECK_THAT(readBuffer.getSample(1, 0), WithinAbs(0.125f, 1.0e-5f));
    CHECK_THAT(readBuffer.getSample(1, 1), WithinAbs(-0.5f, 1.0e-5f));
    CHECK_THAT(readBuffer.getSample(1, 2), WithinAbs(0.75f, 1.0e-5f));
}

TEST_CASE("a 16-bit file is written as 16-bit PCM", "[wav]")
{
    juce::TemporaryFile temp(".wav");
    auto writer = WavFileWriter::create(temp.getFile(), 44100.0, WavBitDepth::Int16);
    REQUIRE(writer != nullptr);

    juce::AudioBuffer<float> buffer(2, 1);
    buffer.clear();
    REQUIRE(writer->write(buffer, buffer.getNumSamples()));
    REQUIRE(writer->finish());

    auto reader = readWav(temp.getFile());
    REQUIRE(reader != nullptr);
    CHECK(reader->bitsPerSample == 16);
    CHECK_FALSE(reader->usesFloatingPointData);
}

TEST_CASE("a 32-bit float file is written as IEEE float", "[wav]")
{
    juce::TemporaryFile temp(".wav");
    auto writer = WavFileWriter::create(temp.getFile(), 48000.0, WavBitDepth::Float32);
    REQUIRE(writer != nullptr);

    juce::AudioBuffer<float> buffer(2, 1);
    buffer.setSample(0, 0, 1.5f);
    buffer.setSample(1, 0, -1.25f);
    REQUIRE(writer->write(buffer, buffer.getNumSamples()));
    REQUIRE(writer->finish());

    auto reader = readWav(temp.getFile());
    REQUIRE(reader != nullptr);
    CHECK(reader->bitsPerSample == 32);
    CHECK(reader->usesFloatingPointData);

    juce::AudioBuffer<float> readBuffer(2, 1);
    REQUIRE(reader->read(&readBuffer, 0, 1, 0, true, true));
    CHECK(readBuffer.getSample(0, 0) == 1.5f);
    CHECK(readBuffer.getSample(1, 0) == -1.25f);
}

TEST_CASE("a file in a folder that does not exist cannot be written", "[wav]")
{
    juce::TemporaryFile temp;
    const auto file = temp.getFile().getChildFile("missing").getChildFile("audio.wav");

    CHECK(WavFileWriter::create(file, 48000.0, WavBitDepth::Int24) == nullptr);
}

TEST_CASE("an existing file is overwritten from the start", "[wav]")
{
    juce::TemporaryFile temp(".wav");
    juce::MemoryBlock garbage(1000, true);
    REQUIRE(temp.getFile().appendData(garbage.getData(), garbage.getSize()));

    auto writer = WavFileWriter::create(temp.getFile(), 48000.0, WavBitDepth::Int24);
    REQUIRE(writer != nullptr);

    juce::AudioBuffer<float> buffer(2, 1);
    buffer.clear();
    REQUIRE(writer->write(buffer, 1));
    REQUIRE(writer->finish());

    auto reader = readWav(temp.getFile());
    REQUIRE(reader != nullptr);
    CHECK(reader->lengthInSamples == 1);
    CHECK(temp.getFile().getSize() < 1000);
}

TEST_CASE("a file written in several blocks finishes with every sample", "[wav]")
{
    juce::TemporaryFile temp(".wav");
    auto writer = WavFileWriter::create(temp.getFile(), 48000.0, WavBitDepth::Int24);
    REQUIRE(writer != nullptr);

    juce::AudioBuffer<float> buffer(2, 512);
    for (int block = 0; block < 3; ++block)
    {
        buffer.clear();
        buffer.setSample(0, 511, static_cast<float>(block + 1) * 0.2f);
        buffer.setSample(1, 511, static_cast<float>(block + 1) * -0.2f);
        REQUIRE(writer->write(buffer, buffer.getNumSamples()));
    }
    REQUIRE(writer->finish());

    auto reader = readWav(temp.getFile());
    REQUIRE(reader != nullptr);
    REQUIRE(reader->lengthInSamples == 1536);

    juce::AudioBuffer<float> lastSample(2, 1);
    REQUIRE(reader->read(&lastSample, 0, 1, 1535, true, true));
    CHECK_THAT(lastSample.getSample(0, 0), WithinAbs(0.6f, 1.0e-5f));
    CHECK_THAT(lastSample.getSample(1, 0), WithinAbs(-0.6f, 1.0e-5f));
}
