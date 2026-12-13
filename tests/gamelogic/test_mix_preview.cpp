// Tests of the mix preview: reading the server's answer (ItemCraftingPreviewExtended) and which success rate, price
// and mix the mix window shows and confirms while the box changes.

#include <doctest.h>

#include "GameLogic/Items/MixPreview.h"

#include <array>
#include <cstdint>
#include <vector>

using GameLogic::Items::MixOutcome;
using GameLogic::Items::MixPreview;
using GameLogic::Items::MixPreviewAnswer;
using GameLogic::Items::MixPreviewState;
using GameLogic::Items::ParseMixPreviewAnswer;

namespace
{
// C1 header, code 0x88, mix 36, 75 %, three padding bytes, price 0x12345678 little-endian.
constexpr std::array<std::uint8_t, 12> kMatchPacket = {0xC1, 12, 0x88, 36, 75, 0, 0, 0, 0x78, 0x56, 0x34, 0x12};

// What the client's own recipes work out for the box.
constexpr MixOutcome kLocalMatch{.ready = true, .mixId = 1, .successRate = 40, .price = 1000};

// The box as the window reports it: an entry per item fact (key, durability).
const std::vector<std::uint32_t> kEmptyBox;
const std::vector<std::uint32_t> kOneItem = {7, 1};
const std::vector<std::uint32_t> kTwoItems = {7, 1, 9, 255};

MixPreview OpenedPreview()
{
    MixPreview preview;
    preview.Open();
    return preview;
}

void CheckNotReady(const MixOutcome& outcome)
{
    CHECK_FALSE(outcome.ready);
    CHECK(outcome.mixId == 0);
    CHECK(outcome.successRate == 0);
    CHECK(outcome.price == 0);
}
} // namespace

TEST_CASE("a preview packet gives the mix, the success rate and the little-endian price")
{
    const auto answer = ParseMixPreviewAnswer(kMatchPacket);
    REQUIRE(answer.has_value());
    CHECK(answer->mixType == 36);
    CHECK(answer->successRate == 75);
    CHECK(answer->price == 0x12345678u);
}

TEST_CASE("a preview packet that is too short is not read")
{
    CHECK_FALSE(ParseMixPreviewAnswer(std::span(kMatchPacket).first(11)).has_value());
}

TEST_CASE("a preview packet whose header states a shorter length is not read")
{
    auto packet = kMatchPacket;
    packet[1] = 11;
    CHECK_FALSE(ParseMixPreviewAnswer(packet).has_value());
}

TEST_CASE("a packet with another header or code is no preview")
{
    auto otherCode = kMatchPacket;
    otherCode[2] = 0x86;
    CHECK_FALSE(ParseMixPreviewAnswer(otherCode).has_value());

    auto otherHeader = kMatchPacket;
    otherHeader[0] = 0xC2;
    CHECK_FALSE(ParseMixPreviewAnswer(otherHeader).has_value());
}

TEST_CASE("before the server answers, the window uses its own recipes")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);

    CHECK(preview.State() == MixPreviewState::Unsupported);
    CHECK_FALSE(preview.IsFromServer());
    const auto outcome = preview.Resolve(kLocalMatch);
    CHECK(outcome.ready);
    CHECK(outcome.mixId == kLocalMatch.mixId);
    CHECK(outcome.successRate == kLocalMatch.successRate);
    CHECK(outcome.price == kLocalMatch.price);
}

TEST_CASE("a matching answer gives the server's mix, rate and price")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});

    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.IsFromServer());
    const auto outcome = preview.Resolve(kLocalMatch);
    CHECK(outcome.ready);
    CHECK(outcome.mixId == 36);
    CHECK(outcome.successRate == 75);
    CHECK(outcome.price == 2000000u);
}

TEST_CASE("a no-match answer is not ready even when the client's recipes match")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 0, .successRate = 0, .price = 0});

    CHECK(preview.State() == MixPreviewState::NoMatch);
    CheckNotReady(preview.Resolve(kLocalMatch));
}

TEST_CASE("a box change after an answer waits for the next answer without the client's recipes")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    preview.BoxChanged(kTwoItems);

    CHECK(preview.State() == MixPreviewState::Pending);
    CHECK(preview.IsFromServer());
    CheckNotReady(preview.Resolve(kLocalMatch));

    preview.Receive({.mixType = 3, .successRate = 60, .price = 500});
    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.Resolve(kLocalMatch).mixId == 3);
}

TEST_CASE("the same box reported again keeps the answer")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    preview.BoxChanged(kOneItem);

    CHECK(preview.State() == MixPreviewState::Matched);
}

TEST_CASE("a box back at the answered items shows that answer again")
{
    // An item picked up from the box and dropped back where it was: no move reaches the server, so no answer comes.
    auto preview = OpenedPreview();
    preview.BoxChanged(kTwoItems);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    preview.BoxChanged(kOneItem);
    REQUIRE(preview.State() == MixPreviewState::Pending);

    preview.BoxChanged(kTwoItems);
    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.Resolve(kLocalMatch).successRate == 75);
}

TEST_CASE("an answer belongs to the box it arrived with")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 0, .successRate = 0, .price = 0});
    preview.BoxChanged(kTwoItems);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});

    preview.BoxChanged(kOneItem);
    CHECK(preview.State() == MixPreviewState::Pending);
}

TEST_CASE("answers outside an open mix window are ignored")
{
    MixPreview preview;
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    CHECK(preview.State() == MixPreviewState::Unsupported);

    preview.Open();
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    preview.Close();
    CHECK(preview.State() == MixPreviewState::Unsupported);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});
    CHECK(preview.State() == MixPreviewState::Unsupported);
}

TEST_CASE("a new mix window starts without the last window's answer")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive({.mixType = 36, .successRate = 75, .price = 2000000});

    preview.Open();
    preview.BoxChanged(kEmptyBox);
    CHECK(preview.State() == MixPreviewState::Unsupported);
    CHECK_FALSE(preview.IsFromServer());
}
