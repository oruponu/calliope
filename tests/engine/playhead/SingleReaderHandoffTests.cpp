#include "engine/playhead/SingleReaderHandoff.h"
#include <catch2/catch_test_macros.hpp>
#include <memory>

TEST_CASE("the reader gets the latest published value", "[engine][playhead]")
{
    SingleReaderHandoff<int> handoff;
    handoff.publish(std::make_shared<const int>(1));
    handoff.publish(std::make_shared<const int>(2));
    REQUIRE(handoff.acquire() != nullptr);
    CHECK(*handoff.acquire() == 2);
}

TEST_CASE("the value the reader holds outlives a newer publish", "[engine][playhead]")
{
    SingleReaderHandoff<int> handoff;
    auto first = std::make_shared<const int>(1);
    std::weak_ptr<const int> weak = first;
    handoff.publish(std::move(first));
    handoff.acquire();
    handoff.publish(std::make_shared<const int>(2));
    CHECK(!weak.expired());
    handoff.acquire();
    handoff.publish(std::make_shared<const int>(3));
    CHECK(weak.expired());
}

TEST_CASE("publishing nothing hands over nothing", "[engine][playhead]")
{
    SingleReaderHandoff<int> handoff;
    handoff.publish(std::make_shared<const int>(1));
    handoff.publish(nullptr);
    CHECK(handoff.acquire() == nullptr);
}

TEST_CASE("republishing the same value keeps one reference", "[engine][playhead]")
{
    SingleReaderHandoff<int> handoff;
    auto value = std::make_shared<const int>(1);
    handoff.publish(value);
    handoff.publish(value);
    CHECK(value.use_count() == 2);
}
