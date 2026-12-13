// Tests of the mix preview: reading the server's answer (ItemCraftingPreviewExtended) and which success rate, price
// and mix the mix window shows and confirms while the box changes.

#include "App/stdafx.h"
#include <doctest.h>

#include "GameLogic/Items/MixPreview.h"
#include "Network/Server/MixPreviewPacket.h"

#include <array>
#include <cstdint>
#include <vector>

using GameLogic::Items::DescribeMixBoxItem;
using GameLogic::Items::MixBoxItem;
using GameLogic::Items::MixOutcome;
using GameLogic::Items::MixPreview;
using GameLogic::Items::MixPreviewAnswer;
using GameLogic::Items::MixPreviewState;
using Network::Packets::ParseMixPreview;

namespace
{
// C1 header, code 0x88, mix 36, 75 %, three padding bytes, price 0x12345678 little-endian.
constexpr std::array<std::uint8_t, 12> kMatchPacket = {0xC1, 12, 0x88, 36, 75, 0, 0, 0, 0x78, 0x56, 0x34, 0x12};

// What the client's own recipes work out for the box.
constexpr MixOutcome kLocalMatch{.ready = true, .mixId = 1, .successRate = 40, .price = 1000};

constexpr MixPreviewAnswer kMatch{.mixType = 36, .successRate = 75, .price = 2000000};
constexpr MixPreviewAnswer kNoMatch{};

// A Jewel of Chaos in slot 0 and a +9 sword in slot 5.
constexpr MixBoxItem kJewel{.slot = 0, .type = 6159, .durability = 1};
constexpr MixBoxItem kSword{.slot = 5, .type = 3, .level = 9, .durability = 255, .hasLuck = true};
const std::vector<MixBoxItem> kEmptyBox;
const std::vector<MixBoxItem> kOneItem = {kJewel};
const std::vector<MixBoxItem> kTwoItems = {kJewel, kSword};

MixPreview OpenedPreview()
{
    MixPreview preview;
    preview.Open();
    return preview;
}

// A preview whose server has answered once in an earlier window.
MixPreview PreviewOfAnsweringServer()
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive(kMatch);
    preview.BoxChanged(kEmptyBox);
    preview.Close();
    preview.Open();
    return preview;
}

void CheckNothingToShow(const MixOutcome& outcome)
{
    CHECK_FALSE(outcome.ready);
    CHECK(outcome.mixId == 0);
    CHECK(outcome.successRate == 0);
    CHECK(outcome.price == 0);
}

ITEM SwordItem()
{
    ITEM item{};
    item.Type = 3;
    item.Level = 9;
    item.Durability = 255;
    item.OptionLevel = 2;
    item.ExcellentFlags = 1;
    item.HasLuck = true;
    item.Key = 100;
    return item;
}
} // namespace

TEST_CASE("a preview packet gives the mix, the success rate and the little-endian price")
{
    const auto answer = ParseMixPreview(kMatchPacket);
    REQUIRE(answer.has_value());
    CHECK(answer->mixType == 36);
    CHECK(answer->successRate == 75);
    CHECK(answer->price == 0x12345678u);
}

TEST_CASE("a preview packet longer than 12 bytes is read from its first 12")
{
    std::array<std::uint8_t, 14> packet{};
    std::ranges::copy(kMatchPacket, packet.begin());
    packet[1] = 14;
    const auto answer = ParseMixPreview(packet);
    REQUIRE(answer.has_value());
    CHECK(answer->price == 0x12345678u);
}

TEST_CASE("a preview packet that is too short is not read")
{
    CHECK_FALSE(ParseMixPreview(std::span(kMatchPacket).first(11)).has_value());
}

TEST_CASE("a preview packet whose header states a shorter length is not read")
{
    auto packet = kMatchPacket;
    packet[1] = 11;
    CHECK_FALSE(ParseMixPreview(packet).has_value());
}

TEST_CASE("a preview packet whose header states more bytes than arrived is not read")
{
    auto packet = kMatchPacket;
    packet[1] = 13;
    CHECK_FALSE(ParseMixPreview(packet).has_value());
}

TEST_CASE("a packet with another header or code is no preview")
{
    auto otherCode = kMatchPacket;
    otherCode[2] = 0x86;
    CHECK_FALSE(ParseMixPreview(otherCode).has_value());

    auto otherHeader = kMatchPacket;
    otherHeader[0] = 0xC2;
    CHECK_FALSE(ParseMixPreview(otherHeader).has_value());
}

TEST_CASE("a box item is the same item under a new client key")
{
    const ITEM held = SwordItem();
    ITEM putBack = held;
    putBack.Key = 101;
    CHECK(DescribeMixBoxItem(held, 5) == DescribeMixBoxItem(putBack, 5));
}

TEST_CASE("a box item differs by slot, level, durability and options")
{
    const ITEM sword = SwordItem();
    const MixBoxItem described = DescribeMixBoxItem(sword, 5);
    CHECK(described.type == 3);
    CHECK(described != DescribeMixBoxItem(sword, 6));

    ITEM higher = sword;
    higher.Level = 10;
    CHECK(described != DescribeMixBoxItem(higher, 5));

    ITEM worn = sword;
    worn.Durability = 200;
    CHECK(described != DescribeMixBoxItem(worn, 5));

    ITEM otherOption = sword;
    otherOption.OptionLevel = 3;
    CHECK(described != DescribeMixBoxItem(otherOption, 5));
}

TEST_CASE("before the server ever answers, the window uses its own recipes")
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
    preview.Receive(kMatch);

    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.IsFromServer());
    const auto outcome = preview.Resolve(kLocalMatch);
    CHECK(outcome.ready);
    CHECK(outcome.mixId == 36);
    CHECK(outcome.successRate == 75);
    CHECK(outcome.price == 2000000u);
}

TEST_CASE("a no-match answer shows nothing even when the client's recipes match")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive(kNoMatch);

    CHECK(preview.State() == MixPreviewState::NoMatch);
    CheckNothingToShow(preview.Resolve(kLocalMatch));
}

TEST_CASE("while the next answer is on its way, the last rate and price show and nothing is ready")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive(kMatch);
    preview.BoxChanged(kTwoItems);

    CHECK(preview.State() == MixPreviewState::Pending);
    CHECK(preview.IsFromServer());
    const auto outcome = preview.Resolve(kLocalMatch);
    CHECK_FALSE(outcome.ready);
    CHECK(outcome.mixId == 0);
    CHECK(outcome.successRate == 75);
    CHECK(outcome.price == 2000000u);

    preview.Receive({.mixType = 3, .successRate = 60, .price = 500});
    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.Resolve(kLocalMatch).mixId == 3);
}

TEST_CASE("the same box reported again keeps the answer")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive(kMatch);
    preview.BoxChanged(kOneItem);

    CHECK(preview.State() == MixPreviewState::Matched);
}

TEST_CASE("the box's items count in slot order, not in the order they are reported")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kTwoItems);
    preview.Receive(kMatch);

    const std::vector<MixBoxItem> reordered = {kSword, kJewel};
    preview.BoxChanged(reordered);
    CHECK(preview.State() == MixPreviewState::Matched);
}

TEST_CASE("a box back at the answered items shows that answer again")
{
    // An item moved out of the box that the server refused, put back where it was: no answer comes for it.
    auto preview = OpenedPreview();
    preview.BoxChanged(kTwoItems);
    preview.Receive(kMatch);
    preview.BoxChanged(kOneItem);
    REQUIRE(preview.State() == MixPreviewState::Pending);

    preview.BoxChanged(kTwoItems);
    CHECK(preview.State() == MixPreviewState::Matched);
    CHECK(preview.Resolve(kLocalMatch).ready);
}

TEST_CASE("a box rebuilt from new item copies with the same facts keeps the answer")
{
    ITEM sword = SwordItem();
    auto preview = OpenedPreview();
    const std::vector<MixBoxItem> before = {DescribeMixBoxItem(sword, 5)};
    preview.BoxChanged(before);
    preview.Receive(kMatch);

    sword.Key = 200;
    const std::vector<MixBoxItem> after = {DescribeMixBoxItem(sword, 5)};
    preview.BoxChanged(after);
    CHECK(preview.State() == MixPreviewState::Matched);
}

TEST_CASE("an answer belongs to the box it arrived with")
{
    auto preview = OpenedPreview();
    preview.BoxChanged(kOneItem);
    preview.Receive(kNoMatch);
    preview.BoxChanged(kTwoItems);
    preview.Receive(kMatch);

    preview.BoxChanged(kOneItem);
    CHECK(preview.State() == MixPreviewState::Pending);
}

TEST_CASE("answers outside an open mix window are ignored")
{
    MixPreview preview;
    preview.Receive(kMatch);
    CHECK(preview.State() == MixPreviewState::Unsupported);

    preview.Open();
    preview.Close();
    preview.Receive(kMatch);
    preview.Open();
    CHECK(preview.State() == MixPreviewState::Unsupported);
}

TEST_CASE("a new mix window of a server that answered before waits for that server")
{
    auto preview = PreviewOfAnsweringServer();
    preview.BoxChanged(kEmptyBox);
    CHECK(preview.IsFromServer());
    CHECK(preview.State() == MixPreviewState::NoMatch);

    preview.BoxChanged(kOneItem);
    CHECK(preview.State() == MixPreviewState::Pending);
    const auto outcome = preview.Resolve(kLocalMatch);
    CHECK_FALSE(outcome.ready);
    CHECK(outcome.successRate == 0);
}

TEST_CASE("after the connection ends, the next server starts without previews")
{
    auto preview = PreviewOfAnsweringServer();
    preview.ForgetServer();
    preview.Open();
    preview.BoxChanged(kOneItem);

    CHECK(preview.State() == MixPreviewState::Unsupported);
    CHECK(preview.Resolve(kLocalMatch).ready);
}
