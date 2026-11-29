#include "io/audio/WavFileWriter.h"
#include <utility>

std::unique_ptr<WavFileWriter> WavFileWriter::create(const juce::File& file, double sampleRate, WavBitDepth depth)
{
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);
    if (!fileStream->openedOk())
        return nullptr;
    if (!fileStream->setPosition(0) || !fileStream->truncate().wasOk())
        return nullptr;

    auto* outputStream = fileStream.get();
    std::unique_ptr<juce::OutputStream> stream = std::move(fileStream);
    const int bitsPerSample = depth == WavBitDepth::Int16 ? 16 : depth == WavBitDepth::Int24 ? 24 : 32;
    const auto sampleFormat = depth == WavBitDepth::Float32
                                  ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                  : juce::AudioFormatWriterOptions::SampleFormat::integral;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate(sampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(bitsPerSample)
                             .withSampleFormat(sampleFormat);

    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(stream, options);
    if (writer == nullptr)
        return nullptr;

    return std::unique_ptr<WavFileWriter>(new WavFileWriter(file, sampleRate, std::move(writer), outputStream));
}

WavFileWriter::WavFileWriter(juce::File file, double sampleRate, std::unique_ptr<juce::AudioFormatWriter> writer,
                             juce::FileOutputStream* outputStream)
    : file(std::move(file)), sampleRate(sampleRate), writer(std::move(writer)), outputStream(outputStream)
{
}

bool WavFileWriter::write(const juce::AudioBuffer<float>& buffer, int numSamples)
{
    if (writer == nullptr || buffer.getNumChannels() == 0 || numSamples < 0 || numSamples > buffer.getNumSamples())
        return false;

    if (!writer->writeFromAudioSampleBuffer(buffer, 0, numSamples))
        return false;

    samplesWritten += numSamples;
    return true;
}

bool WavFileWriter::finish()
{
    if (writer == nullptr || outputStream == nullptr)
        return false;

    const bool flushed = writer->flush();
    if (flushed)
        outputStream->flush();
    const bool streamOk = outputStream->getStatus().wasOk();
    const auto expectedSize = outputStream->getPosition();
    writer.reset();
    outputStream = nullptr;

    if (!flushed || !streamOk || file.getSize() != expectedSize)
        return false;

    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(new juce::FileInputStream(file), true));
    return reader != nullptr && reader->numChannels == 2 && reader->sampleRate == sampleRate &&
           reader->lengthInSamples == samplesWritten;
}
