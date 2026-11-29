#pragma once

#include "io/audio/WavBitDepth.h"
#include <cstdint>
#include <juce_audio_formats/juce_audio_formats.h>
#include <memory>

class WavFileWriter
{
public:
    // nullptr when the file cannot be opened for writing.
    static std::unique_ptr<WavFileWriter> create(const juce::File& file, double sampleRate, WavBitDepth depth);

    // Writes the first two channels of the first numSamples samples.
    bool write(const juce::AudioBuffer<float>& buffer, int numSamples);
    // Writes the header, closes the file and checks that everything reached it. Call once, after the last write.
    bool finish();

private:
    WavFileWriter(juce::File file, double sampleRate, std::unique_ptr<juce::AudioFormatWriter> writer,
                  juce::FileOutputStream* outputStream);

    juce::File file;
    double sampleRate;
    std::int64_t samplesWritten = 0;
    std::unique_ptr<juce::AudioFormatWriter> writer;
    juce::FileOutputStream* outputStream;
};
