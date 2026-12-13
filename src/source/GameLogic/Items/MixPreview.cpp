#include "GameLogic/Items/MixPreview.h"

#include <algorithm>

namespace GameLogic::Items
{
namespace
{
// ItemCraftingPreviewExtended's layout.
constexpr std::uint8_t kC1Header = 0xC1;
constexpr std::uint8_t kPreviewCode = 0x88;
constexpr std::size_t kPacketLength = 12;
constexpr std::size_t kLengthOffset = 1;
constexpr std::size_t kCodeOffset = 2;
constexpr std::size_t kMixTypeOffset = 3;
constexpr std::size_t kSuccessRateOffset = 4;
constexpr std::size_t kPriceOffset = 8;

std::uint32_t ReadLittleEndian32(std::span<const std::uint8_t, 4> bytes)
{
    return static_cast<std::uint32_t>(bytes[0]) | static_cast<std::uint32_t>(bytes[1]) << 8 |
           static_cast<std::uint32_t>(bytes[2]) << 16 | static_cast<std::uint32_t>(bytes[3]) << 24;
}
} // namespace

std::optional<MixPreviewAnswer> ParseMixPreviewAnswer(std::span<const std::uint8_t> packet)
{
    if (packet.size() < kPacketLength || packet[0] != kC1Header || packet[kLengthOffset] < kPacketLength ||
        packet[kCodeOffset] != kPreviewCode)
    {
        return std::nullopt;
    }

    return MixPreviewAnswer{
        .mixType = packet[kMixTypeOffset],
        .successRate = packet[kSuccessRateOffset],
        .price = ReadLittleEndian32(packet.subspan<kPriceOffset, 4>()),
    };
}

void MixPreview::Open()
{
    Reset();
    m_open = true;
}

void MixPreview::Close()
{
    Reset();
    m_open = false;
}

void MixPreview::Reset()
{
    m_state = MixPreviewState::Unsupported;
    m_box.clear();
    m_answeredBox.clear();
}

void MixPreview::BoxChanged(std::span<const std::uint32_t> box)
{
    if (std::ranges::equal(box, m_box))
        return;

    m_box.assign(box.begin(), box.end());
    if (m_state == MixPreviewState::Unsupported)
        return;

    if (m_box != m_answeredBox)
    {
        m_state = MixPreviewState::Pending;
        return;
    }
    m_state = AnsweredState();
}

void MixPreview::Receive(const MixPreviewAnswer& answer)
{
    if (!m_open)
        return;

    m_answer = answer;
    m_answeredBox = m_box;
    m_state = AnsweredState();
}

MixPreviewState MixPreview::AnsweredState() const
{
    return m_answer.mixType == 0 ? MixPreviewState::NoMatch : MixPreviewState::Matched;
}

MixOutcome MixPreview::Resolve(const MixOutcome& local) const
{
    switch (m_state)
    {
    case MixPreviewState::Unsupported:
        return local;
    case MixPreviewState::Matched:
        return {.ready = true, .mixId = m_answer.mixType, .successRate = m_answer.successRate, .price = m_answer.price};
    default:
        return {};
    }
}
} // namespace GameLogic::Items
