#include "stdafx.h"

#include "GameLogic/Items/MixPreview.h"

#include <algorithm>

namespace GameLogic::Items
{
MixBoxItem DescribeMixBoxItem(const ITEM& item, int slot)
{
    return {
        .slot = slot,
        .type = item.Type,
        .level = item.Level,
        .durability = item.Durability,
        .optionLevel = item.OptionLevel,
        .optionType = item.OptionType,
        .excellentFlags = item.ExcellentFlags,
        .ancientDiscriminator = item.AncientDiscriminator,
        .ancientBonusOption = item.AncientBonusOption,
        .harmonyOption = item.Jewel_Of_Harmony_Option,
        .harmonyOptionLevel = item.Jewel_Of_Harmony_OptionLevel,
        .hasSkill = item.HasSkill,
        .hasLuck = item.HasLuck,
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

void MixPreview::ForgetServer()
{
    m_serverSendsPreviews = false;
    Reset();
}

void MixPreview::Reset()
{
    m_box.clear();
    m_answeredBox.clear();
    m_answer = {};
    // A server that sends previews answers for the empty box it opens with by matching nothing.
    m_state = m_serverSendsPreviews ? MixPreviewState::NoMatch : MixPreviewState::Unsupported;
}

void MixPreview::BoxChanged(std::span<const MixBoxItem> box)
{
    m_reported.assign(box.begin(), box.end());
    std::ranges::sort(m_reported, {}, &MixBoxItem::slot);
    if (m_reported == m_box)
        return;

    m_box.swap(m_reported);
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

    m_serverSendsPreviews = true;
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
    case MixPreviewState::Pending:
        return {.successRate = m_answer.successRate, .price = m_answer.price};
    case MixPreviewState::Matched:
        return {.ready = true, .mixId = m_answer.mixType, .successRate = m_answer.successRate, .price = m_answer.price};
    default:
        return {};
    }
}
} // namespace GameLogic::Items
