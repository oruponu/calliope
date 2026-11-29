#include "engine/playhead/TransportPlayHead.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <memory>

namespace
{
constexpr double sampleRate = 48000.0;

struct Fixture
{
    PlayheadFeed feed;
    TransportPlayHead playHead{feed};

    Fixture() { feed.publishSnapshot(std::make_shared<const PlaybackSnapshot>()); }

    void publish(TransportState::Mode mode, double tick, bool recording = false)
    {
        TransportState state;
        state.mode = mode;
        state.recording = recording;
        state.clock.tick = tick;
        feed.publishState(state);
    }

    void publishPlaying(int passStartTick, LoopRange loop = {}, bool passStartedByLoop = false, double tick = 960.0,
                        bool recording = false)
    {
        TransportState state;
        state.mode = TransportState::Mode::Playing;
        state.recording = recording;
        state.clock.timeMs = 1000.0;
        state.clock.tick = tick;
        state.clock.ticksPerMs = 0.96;
        state.clock.passStartTick = passStartTick;
        state.clock.passStartedByLoop = passStartedByLoop;
        state.clock.loop = loop;
        feed.publishState(state);
    }

    double ppq() const { return *playHead.getPosition()->getPpqPosition(); }
};
} // namespace

TEST_CASE("no snapshot gives no position", "[engine][playhead]")
{
    PlayheadFeed feed;
    TransportPlayHead playHead(feed);
    playHead.beginBlock(1000.0, sampleRate);
    CHECK(!playHead.getPosition().hasValue());
}

TEST_CASE("stopped reports the cursor", "[engine][playhead]")
{
    Fixture f;
    f.publish(TransportState::Mode::Stopped, 960.0);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(2.0));
    CHECK(!f.playHead.getPosition()->getIsPlaying());
    CHECK(*f.playHead.getPosition()->getBpm() == Catch::Approx(120.0));
}

TEST_CASE("playing reports the position at the previous callback", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(0);
    f.playHead.beginBlock(1010.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(969.6 / 480.0));
    CHECK(f.playHead.getPosition()->getIsPlaying());
    f.playHead.beginBlock(1020.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(969.6 / 480.0));
}

TEST_CASE("a block from before playback started is at the start", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(960);
    f.playHead.beginBlock(990.0, sampleRate);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(2.0));
    CHECK(f.playHead.getPosition()->getIsPlaying());
}

TEST_CASE("a block from before a seek is at the seek target", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(1920, {}, false, 1920.0);
    f.playHead.beginBlock(990.0, sampleRate);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(4.0));
    CHECK(f.playHead.getPosition()->getIsPlaying());
    f.playHead.beginBlock(1010.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(1920.0 / 480.0));
    f.playHead.beginBlock(1020.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx((1920.0 + 10 * 0.96) / 480.0));
}

TEST_CASE("a block from before a loop wrap is at the loop end", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(960, LoopRange{true, 960, 1920}, true, 965.0);
    f.playHead.beginBlock(990.0, sampleRate);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(1915.4 / 480.0));
    CHECK(f.playHead.getPosition()->getIsLooping());
    CHECK(f.playHead.getPosition()->getLoopPoints()->ppqStart == Catch::Approx(2.0));
    CHECK(f.playHead.getPosition()->getLoopPoints()->ppqEnd == Catch::Approx(4.0));
}

TEST_CASE("the count-in is not playing", "[engine][playhead]")
{
    Fixture f;
    f.publish(TransportState::Mode::CountingIn, 1920.0);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx(4.0));
    CHECK(!f.playHead.getPosition()->getIsPlaying());
}

TEST_CASE("recording is reported only while playing", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(0, {}, false, 960.0, true);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(f.playHead.getPosition()->getIsRecording());

    f.publish(TransportState::Mode::Stopped, 0.0, true);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(!f.playHead.getPosition()->getIsRecording());

    f.publish(TransportState::Mode::CountingIn, 0.0, true);
    f.playHead.beginBlock(1000.0, sampleRate);
    CHECK(!f.playHead.getPosition()->getIsRecording());
}

TEST_CASE("the sample rate of the block converts the time", "[engine][playhead]")
{
    Fixture f;
    f.publish(TransportState::Mode::Stopped, 960.0);
    f.playHead.beginBlock(1000.0, 44100.0);
    CHECK(*f.playHead.getPosition()->getTimeInSamples() == 44100);
}

TEST_CASE("reset forgets the previous callback", "[engine][playhead]")
{
    Fixture f;
    f.publishPlaying(0);
    f.playHead.beginBlock(1010.0, sampleRate);
    f.playHead.reset();
    f.playHead.beginBlock(1020.0, sampleRate);
    CHECK(f.ppq() == Catch::Approx((960.0 + 20.0 * 0.96) / 480.0));
}
