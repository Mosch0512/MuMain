#include <doctest.h>

#include "UI/Core/UiExtension.h"
#include "UI/RmlBridge/RmlStackingOrder.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
// Takes away what it is told to and records every notification, prefixed with its name.
class RecordingExtension final : public mu::ui::UiExtension
{
public:
    RecordingExtension(std::string name, std::vector<std::string>& log) : m_name(std::move(name)), m_log(log) {}

    bool hovers = true;
    bool secondaryButton = true;
    bool hints = true;
    std::span<const UI::RmlBridge::DocumentPlacement> placements;

    void AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const override
    {
        capabilities.hovers = capabilities.hovers && hovers;
        capabilities.secondaryButton = capabilities.secondaryButton && secondaryButton;
    }
    [[nodiscard]] bool ShowsHoverHints() const override
    {
        return hints;
    }
    [[nodiscard]] std::span<const UI::RmlBridge::DocumentPlacement> DocumentPlacements() const override
    {
        return placements;
    }
    void OnWindowSystemCreated() override
    {
        m_log.push_back(m_name + ":created");
    }
    void OnWindowSystemReleased() override
    {
        m_log.push_back(m_name + ":released");
    }
    void SyncHudVisibility(bool sceneAllowsShow) override
    {
        m_log.push_back(m_name + (sceneAllowsShow ? ":hud-shown" : ":hud-hidden"));
    }

private:
    std::string m_name;
    std::vector<std::string>& m_log;
};

// Leaves no extension registered for the next test.
struct Unregister
{
    std::vector<mu::ui::UiExtension*> extensions;
    ~Unregister()
    {
        for (mu::ui::UiExtension* extension : extensions)
        {
            mu::ui::UnregisterUiExtension(extension);
        }
    }
};

using UI::RmlBridge::DocumentPlacement;
using UI::RmlBridge::DocumentScene;
} // namespace

TEST_CASE("without UI extensions the UI keeps a mouse's behaviour [ui][ui_extension]")
{
    CHECK(mu::ui::UiExtensions().empty());
    const mu::ui::PointerCapabilities capabilities = mu::ui::PointerCapabilitiesFor(mu::ui::UiExtensions());
    CHECK(capabilities.hovers);
    CHECK(capabilities.secondaryButton);
    CHECK(mu::ui::ShowsHoverHintsFor(mu::ui::UiExtensions()));
    CHECK(mu::ui::ExtensionPlacementFor("main_frame.rml", mu::ui::UiExtensions()) == nullptr);
    mu::ui::NotifyWindowSystemCreated();
    mu::ui::NotifyHudVisibility(true);
    mu::ui::NotifyWindowSystemReleased();
}

TEST_CASE("UI extensions run by order, then registration, and register once [ui][ui_extension]")
{
    std::vector<std::string> log;
    RecordingExtension late("late", log);
    RecordingExtension first("first", log);
    RecordingExtension second("second", log);
    Unregister unregister{{&late, &first, &second}};
    mu::ui::RegisterUiExtension(&late, 5);
    mu::ui::RegisterUiExtension(&first);
    mu::ui::RegisterUiExtension(&second);
    mu::ui::RegisterUiExtension(&first);
    mu::ui::RegisterUiExtension(nullptr);
    REQUIRE(mu::ui::UiExtensions().size() == 3);

    mu::ui::NotifyWindowSystemCreated();
    mu::ui::NotifyHudVisibility(false);
    mu::ui::NotifyWindowSystemReleased();
    CHECK(log == std::vector<std::string>{"first:created", "second:created", "late:created", "first:hud-hidden",
                                          "second:hud-hidden", "late:hud-hidden", "first:released",
                                          "second:released", "late:released"});

    mu::ui::UnregisterUiExtension(&second);
    log.clear();
    mu::ui::NotifyHudVisibility(true);
    CHECK(log == std::vector<std::string>{"first:hud-shown", "late:hud-shown"});
}

TEST_CASE("each UI extension can take pointer capabilities and hover hints away [ui][ui_extension]")
{
    std::vector<std::string> log;
    RecordingExtension noHover("noHover", log);
    RecordingExtension noRightButton("noRightButton", log);
    noHover.hovers = false;
    noRightButton.secondaryButton = false;
    Unregister unregister{{&noHover, &noRightButton}};
    mu::ui::RegisterUiExtension(&noHover);
    mu::ui::PointerCapabilities capabilities = mu::ui::PointerCapabilitiesFor(mu::ui::UiExtensions());
    CHECK_FALSE(capabilities.hovers);
    CHECK(capabilities.secondaryButton);
    mu::ui::RegisterUiExtension(&noRightButton);
    capabilities = mu::ui::PointerCapabilitiesFor(mu::ui::UiExtensions());
    CHECK_FALSE(capabilities.hovers);
    CHECK_FALSE(capabilities.secondaryButton);

    CHECK(mu::ui::ShowsHoverHintsFor(mu::ui::UiExtensions()));
    noRightButton.hints = false;
    CHECK_FALSE(mu::ui::ShowsHoverHintsFor(mu::ui::UiExtensions()));
}

TEST_CASE("a UI extension's documents get its placements, the UI's own keep theirs [ui][ui_extension]")
{
    static constexpr std::array<DocumentPlacement, 2> kPlacements{{
        {"extension_panel.rml", 10.62f, DocumentScene::Main},
        // Already in the UI's table: the extension cannot move it.
        {"main_frame.rml", 1.0f, DocumentScene::Any},
    }};
    const std::optional<float> mainFrameDepth = UI::RmlBridge::StackingDepthForDocument("main_frame.rml");
    REQUIRE(mainFrameDepth.has_value());
    CHECK_FALSE(UI::RmlBridge::StackingDepthForDocument("extension_panel.rml").has_value());

    std::vector<std::string> log;
    RecordingExtension extension("extension", log);
    extension.placements = kPlacements;
    {
        Unregister unregister{{&extension}};
        mu::ui::RegisterUiExtension(&extension);
        CHECK(UI::RmlBridge::StackingDepthForDocument("extension_panel.rml").value_or(0.0f) == doctest::Approx(10.62f));
        CHECK(UI::RmlBridge::SceneForDocument("extension_panel.rml") == DocumentScene::Main);
        CHECK(UI::RmlBridge::StackingDepthForDocument("main_frame.rml") == mainFrameDepth);
    }
    CHECK_FALSE(UI::RmlBridge::StackingDepthForDocument("extension_panel.rml").has_value());
}
