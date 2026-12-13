#include "Network/Server/MixPreviewPacket.h"

#include "Network/Server/FixedC1Packet.h"

namespace Network::Packets
{
namespace
{
constexpr std::uint8_t PreviewHeadCode = 0x88;
constexpr std::size_t PreviewSize = 12;
constexpr std::size_t SizeOffset = 1;
constexpr std::size_t MixTypeOffset = 3;
constexpr std::size_t SuccessRateOffset = 4;
constexpr std::size_t PriceOffset = 8;

std::uint32_t ReadLittleEndianU32(std::span<const std::uint8_t> packet, std::size_t offset)
{
    constexpr int ByteBits = 8;
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < sizeof(value); ++i)
        value |= static_cast<std::uint32_t>(packet[offset + i]) << (i * ByteBits);
    return value;
}
} // namespace

std::optional<GameLogic::Items::MixPreviewAnswer> ParseMixPreview(std::span<const std::uint8_t> packet)
{
    if (!IsFixedC1Packet(packet, PreviewHeadCode, PreviewSize) || packet[SizeOffset] > packet.size())
        return std::nullopt;

    return GameLogic::Items::MixPreviewAnswer{
        .mixType = packet[MixTypeOffset],
        .successRate = packet[SuccessRateOffset],
        .price = ReadLittleEndianU32(packet, PriceOffset),
    };
}
} // namespace Network::Packets
