#include "UI/Core/UiExtension.h"

#include <algorithm>
#include <vector>

namespace mu::ui
{
namespace
{
struct Entry
{
    UiExtension* extension;
    int order;
};

// Function-local so registrars in other files' static initialisers find it constructed.
std::vector<Entry>& Entries()
{
    static std::vector<Entry> entries;
    return entries;
}

std::vector<UiExtension*>& Ordered()
{
    static std::vector<UiExtension*> ordered;
    return ordered;
}

void Reorder()
{
    std::vector<UiExtension*>& ordered = Ordered();
    ordered.clear();
    for (const Entry& entry : Entries())
    {
        ordered.push_back(entry.extension);
    }
}
} // namespace

void RegisterUiExtension(UiExtension* extension, int order)
{
    std::vector<Entry>& entries = Entries();
    if (!extension || std::ranges::any_of(entries, [extension](const Entry& e) { return e.extension == extension; }))
    {
        return;
    }
    const auto after = std::ranges::upper_bound(entries, order, {}, &Entry::order);
    entries.insert(after, {extension, order});
    Reorder();
}

void UnregisterUiExtension(UiExtension* extension)
{
    std::erase_if(Entries(), [extension](const Entry& e) { return e.extension == extension; });
    Reorder();
}

std::span<UiExtension* const> UiExtensions()
{
    return Ordered();
}

PointerCapabilities PointerCapabilitiesFor(std::span<UiExtension* const> extensions)
{
    PointerCapabilities capabilities;
    for (const UiExtension* extension : extensions)
    {
        extension->AdjustPointerCapabilities(capabilities);
    }
    return capabilities;
}

bool ShowsHoverHintsFor(std::span<UiExtension* const> extensions)
{
    return std::ranges::all_of(extensions, [](const UiExtension* e) { return e->ShowsHoverHints(); });
}

const UI::RmlBridge::DocumentPlacement* ExtensionPlacementFor(std::string_view documentName,
                                                              std::span<UiExtension* const> extensions)
{
    for (const UiExtension* extension : extensions)
    {
        for (const UI::RmlBridge::DocumentPlacement& placement : extension->DocumentPlacements())
        {
            if (placement.name == documentName)
            {
                return &placement;
            }
        }
    }
    return nullptr;
}

void NotifyContextReady(Rml::Context& context)
{
    for (UiExtension* extension : UiExtensions())
    {
        extension->OnContextReady(context);
    }
}

void NotifyContextReleasing(Rml::Context& context)
{
    for (UiExtension* extension : UiExtensions())
    {
        extension->OnContextReleasing(context);
    }
}

void NotifyWindowSystemCreated()
{
    for (UiExtension* extension : UiExtensions())
    {
        extension->OnWindowSystemCreated();
    }
}

void NotifyWindowSystemReleased()
{
    for (UiExtension* extension : UiExtensions())
    {
        extension->OnWindowSystemReleased();
    }
}

void NotifyHudVisibility(bool sceneAllowsShow)
{
    for (UiExtension* extension : UiExtensions())
    {
        extension->SyncHudVisibility(sceneAllowsShow);
    }
}
} // namespace mu::ui
