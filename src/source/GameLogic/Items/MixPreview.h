#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace GameLogic::Items
{
// The mix the server finds for the items in the mix box, with its success rate (the character's bonuses included)
// and its price (the chaos machine's tax not included). Mix type 0: the items match no mix. Several of the server's
// mixes may share one number, so the number names what the client sends to mix, not a single recipe.
struct MixPreviewAnswer
{
    std::uint8_t mixType = 0;
    std::uint8_t successRate = 0;
    std::uint32_t price = 0;
};

// Reads ItemCraftingPreviewExtended (C1, code 0x88); nullopt for any other or a truncated packet.
std::optional<MixPreviewAnswer> ParseMixPreviewAnswer(std::span<const std::uint8_t> packet);

// What the mix window shows and what it confirms and sends.
struct MixOutcome
{
    bool ready = false;
    int mixId = 0;
    int successRate = 0;
    std::uint32_t price = 0;
};

enum class MixPreviewState
{
    Unsupported, // no answer yet in this mix window: the server may not send any
    Pending,     // the box changed after an answer; the next one is on its way
    NoMatch,
    Matched,
};

// The server's answers for one open mix window. The packet has no revision, so an answer is taken as the answer for
// the box the window shows when it arrives: the server sends it after the move or mix result that changed the box,
// on the same ordered connection, so the window has applied that change by then (the caller reports the box first).
class MixPreview
{
public:
    void Open();
    void Close();
    // The box's contents as a list of item facts; the same list again changes nothing.
    void BoxChanged(std::span<const std::uint32_t> box);
    void Receive(const MixPreviewAnswer& answer);

    MixPreviewState State() const
    {
        return m_state;
    }
    // The server's rate already includes the character's bonuses, so the window adds none of its own.
    bool IsFromServer() const
    {
        return m_state != MixPreviewState::Unsupported;
    }
    // Only without any answer does the window fall back to its own recipes.
    MixOutcome Resolve(const MixOutcome& local) const;

private:
    void Reset();
    MixPreviewState AnsweredState() const;

    bool m_open = false;
    MixPreviewState m_state = MixPreviewState::Unsupported;
    std::vector<std::uint32_t> m_box;
    std::vector<std::uint32_t> m_answeredBox;
    MixPreviewAnswer m_answer;
};
} // namespace GameLogic::Items
