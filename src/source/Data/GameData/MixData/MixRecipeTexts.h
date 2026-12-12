#pragma once

// The game texts a recipe's name, description and advice name by number (m_iMixName, m_iMixDesc, m_iMixAdvice).
namespace SEASON3A
{
// The text of a number; empty for a number the mix window has no text for.
const wchar_t* GetMixRecipeText(int textId);

// Whether the mix window has a text for the number.
bool IsMixRecipeText(int textId);
} // namespace SEASON3A
