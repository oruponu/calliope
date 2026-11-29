#include "engine/playback/MidiMessages.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("a note becomes a note-on and a note-off on its channel", "[midi-messages]")
{
    const MidiNote note{60, 100, 0, 480};

    const auto on = MidiMessages::noteOn(3, note);
    CHECK(on.isNoteOn());
    CHECK(on.getChannel() == 3);
    CHECK(on.getNoteNumber() == 60);
    CHECK(on.getVelocity() == 100);

    const auto off = MidiMessages::noteOff(3, note);
    CHECK(off.isNoteOff());
    CHECK(off.getChannel() == 3);
    CHECK(off.getNoteNumber() == 60);
}

TEST_CASE("each kind of event becomes its channel message", "[midi-messages]")
{
    const auto controlChange =
        MidiMessages::event(2, {.type = MidiEvent::Type::ControlChange, .data1 = 7, .data2 = 90});
    CHECK(controlChange.isController());
    CHECK(controlChange.getChannel() == 2);
    CHECK(controlChange.getControllerNumber() == 7);
    CHECK(controlChange.getControllerValue() == 90);

    const auto programChange = MidiMessages::event(2, {.type = MidiEvent::Type::ProgramChange, .data1 = 40});
    CHECK(programChange.isProgramChange());
    CHECK(programChange.getChannel() == 2);
    CHECK(programChange.getProgramChangeNumber() == 40);

    const auto pitchBend = MidiMessages::event(2, {.type = MidiEvent::Type::PitchBend, .data1 = 12000});
    CHECK(pitchBend.isPitchWheel());
    CHECK(pitchBend.getChannel() == 2);
    CHECK(pitchBend.getPitchWheelValue() == 12000);

    const auto channelPressure = MidiMessages::event(2, {.type = MidiEvent::Type::ChannelPressure, .data1 = 64});
    CHECK(channelPressure.isChannelPressure());
    CHECK(channelPressure.getChannel() == 2);
    CHECK(channelPressure.getChannelPressureValue() == 64);

    const auto keyPressure = MidiMessages::event(2, {.type = MidiEvent::Type::KeyPressure, .data1 = 60, .data2 = 30});
    CHECK(keyPressure.isAftertouch());
    CHECK(keyPressure.getChannel() == 2);
    CHECK(keyPressure.getNoteNumber() == 60);
    CHECK(keyPressure.getAfterTouchValue() == 30);
}

TEST_CASE("a SysEx event becomes a SysEx message of its bytes", "[midi-messages]")
{
    const auto message = MidiMessages::sysEx({0, {0x41, 0x10, 0x42}});

    REQUIRE(message.isSysEx());
    REQUIRE(message.getSysExDataSize() == 3);
    CHECK(message.getSysExData()[0] == 0x41);
    CHECK(message.getSysExData()[1] == 0x10);
    CHECK(message.getSysExData()[2] == 0x42);
}

TEST_CASE("a message stamped now carries the current time in seconds", "[midi-messages]")
{
    const double before = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const auto message = MidiMessages::stampedNow(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)));
    const double after = juce::Time::getMillisecondCounterHiRes() * 0.001;

    CHECK(message.isNoteOn());
    CHECK(message.getNoteNumber() == 60);
    CHECK(message.getTimeStamp() >= before);
    CHECK(message.getTimeStamp() <= after);
}
