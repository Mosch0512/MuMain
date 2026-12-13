#pragma once

#include <cstdint>
#include <span>
#include <vector>

typedef struct tagITEM ITEM;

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

// An item in the mix box by facts the server also has. The client's item key is left out: picking an item up
// copies it under a new key, and putting it back keeps the copy.
struct MixBoxItem
{
    int slot = 0;
    short type = 0;
    int level = 0;
    std::uint8_t durability = 0;
    std::uint8_t optionLevel = 0;
    std::uint8_t optionType = 0;
    std::uint8_t excellentFlags = 0;
    std::uint8_t ancientDiscriminator = 0;
    std::uint8_t ancientBonusOption = 0;
    std::uint16_t harmonyOption = 0;
    std::uint16_t harmonyOptionLevel = 0;
    bool hasSkill = false;
    bool hasLuck = false;

    bool operator==(const MixBoxItem&) const = default;
};

MixBoxItem DescribeMixBoxItem(const ITEM& item, int slot);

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
    Unsupported, // the server has sent no preview since the client connected: it may not send any
    Pending,     // the box changed after an answer; the next one is on its way
    NoMatch,
    Matched,
};

// The server's answers for the open mix window. The packet has no revision, so an answer is taken as the answer for
// the box the window shows when it arrives: the server sends it after the move or mix result that changed the box,
// on the same ordered connection, so the window has applied that change by then (the caller reports the box first).
class MixPreview
{
public:
    void Open();
    void Close();
    // The connection to the server ended: the next server may not send previews.
    void ForgetServer();
    // The box's items in any order; the same items again change nothing.
    void BoxChanged(std::span<const MixBoxItem> box);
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
    // Only a server that sends no previews leaves the window to its own recipes. While the next answer is on its way
    // the last answer's rate and price stay, but nothing is ready.
    MixOutcome Resolve(const MixOutcome& local) const;

private:
    void Reset();
    MixPreviewState AnsweredState() const;

    bool m_open = false;
    bool m_serverSendsPreviews = false;
    MixPreviewState m_state = MixPreviewState::Unsupported;
    std::vector<MixBoxItem> m_box;
    std::vector<MixBoxItem> m_reported;
    std::vector<MixBoxItem> m_answeredBox;
    MixPreviewAnswer m_answer;
};
} // namespace GameLogic::Items
