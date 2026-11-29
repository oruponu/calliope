#include "engine/playhead/ToPositionInfo.h"

juce::AudioPlayHead::PositionInfo toPositionInfo(const PlayheadPosition& position)
{
    juce::AudioPlayHead::PositionInfo info;
    info.setTimeInSamples(position.timeInSamples);
    info.setTimeInSeconds(position.seconds);
    info.setBpm(position.bpm);
    info.setTimeSignature(juce::AudioPlayHead::TimeSignature{position.numerator, position.denominator});
    info.setPpqPosition(position.ppq);
    info.setPpqPositionOfLastBarStart(position.barStartPpq);
    info.setIsPlaying(position.playing);
    info.setIsRecording(position.recording);
    info.setIsLooping(position.looping);
    if (position.loopPoints.has_value())
        info.setLoopPoints(juce::AudioPlayHead::LoopPoints{position.loopPoints->startPpq, position.loopPoints->endPpq});
    return info;
}
