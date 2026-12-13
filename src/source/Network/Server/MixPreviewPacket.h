#pragma once

#include "GameLogic/Items/MixPreview.h"

#include <cstdint>
#include <optional>
#include <span>

namespace Network::Packets
{
// Reads ItemCraftingPreviewExtended (C1 0x88, 12 bytes: mix at 3, success rate at 4, little-endian price at 8).
// nullopt for another packet, or one shorter than 12 bytes or than the length its header states.
[[nodiscard]] std::optional<GameLogic::Items::MixPreviewAnswer> ParseMixPreview(std::span<const std::uint8_t> packet);
} // namespace Network::Packets
