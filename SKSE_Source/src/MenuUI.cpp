#include "MenuUI.h"

#include <array>
#include <string>

#include "PluginController.h"
#include "SKSEMenuFrameworkCompat.h"

namespace oskin_rsv::ui {

namespace {

using namespace ImGuiMCP;
namespace ImGui = ImGuiMCP::ImGui;

bool g_initialized = false;
UserConfig g_draft = UserConfig::MakeClassicRsv();
bool g_dirty = false;
std::string g_feedback;
bool g_feedbackOk = true;

constexpr std::array<const char*, 4> kHumanLabels = {"Bretons", "Imperials", "Nords", "Redguards"};
constexpr std::array<const char*, 4> kMerLabels = {"Altmer", "Dunmer", "Bosmer", "Orsimer"};
constexpr std::array<const char*, 4> kMerClassHints = {
    "Mages, Priests, Sorcerers & Thalmor",
    "Mages, Priests, Necromancers & Sorcerers",
    "Archers, Rangers, Scouts, Thieves & Assassins",
    "Warriors, Barbarians & Stronghold Guards",
};

constexpr const char* kSexItemsNoOff[] = {"Females & Males", "Females Only", "Males Only"};
constexpr const char* kSexItemsWithOff[] = {"Off", "Females & Males", "Females Only", "Males Only"};
constexpr const char* kHeadModeItems[] = {
    "Males & Females - Voice-Based (Default)",
    "Females Young + Males Voice-Based",
    "Females Voice-Based + Males Young",
    "Males & Females - All Young",
};

bool RenderSexComboNoOff(const char* label, SexScope& scope) {
    int idx = 0;
    if (scope == SexScope::FemalesOnly) idx = 1;
    else if (scope == SexScope::MalesOnly) idx = 2;
    if (ImGui::Combo(label, &idx, kSexItemsNoOff, 3)) {
        if (idx == 0) scope = SexScope::Both;
        else if (idx == 1) scope = SexScope::FemalesOnly;
        else scope = SexScope::MalesOnly;
        return true;
    }
    return false;
}

bool RenderSexComboWithOff(const char* label, SexScope& scope) {
    int idx = static_cast<int>(scope);
    if (ImGui::Combo(label, &idx, kSexItemsWithOff, 4)) {
        scope = static_cast<SexScope>(idx);
        return true;
    }
    return false;
}

bool SliderPct5(const char* label, int& pct) {
    int step = (pct + 2) / 5;
    std::string fmt = std::to_string(step * 5) + "%%";
    if (ImGui::SliderInt(label, &step, 0, 20, fmt.c_str())) {
        pct = step * 5;
        return true;
    }
    return false;
}

void RenderConfiguratorBody() {
    auto& ctrl = runtime::PluginController::GetSingleton();
    if (!g_initialized) {
        g_draft = ctrl.GetConfig();
        g_initialized = true;
    }

    const auto diag = ctrl.GetDiagnostics();
    const auto assets = ctrl.GetAssets();
    const auto stats = ctrl.GetStats();

    // --- Conflict & Dependency Warnings ---
    if (!diag.oskinDllLoaded) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
            "WARNING: OSkin.dll is not loaded! Install OSkin NG for skins to apply.");
    }
    if (!diag.conflictingRsvPlugins.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
            "CONFLICT: Legacy Racial Skin Variance - SPID is active! Uninstall it completely (only BnP - RSV Patch is needed):");
        for (const auto& p : diag.conflictingRsvPlugins) {
            ImGui::BulletText("%s", p.c_str());
        }
        ImGui::Separator();
    }

    // --- Live Auto-Discovery Summary ---
    ImGui::TextColored(ImVec4(0.45f, 0.85f, 0.55f, 1.0f),
        "Detected: %zu Female races | %zu Male races | Built-in BnP Weight/Class Muscles | %zu Teeth variants",
        assets.femaleRaceDirs.size(), assets.maleRaceDirs.size(),
        assets.teethDirs.size());
    ImGui::TextDisabled("Active OSkin output: %zu visible packs in K menu, %zu total packs, %zu rules, %zu mixes",
        stats.visiblePacks, stats.packsWritten, stats.rulesWritten, stats.mixesWritten);

    ImGui::Spacing();

    // --- 1-Click Presets (preserve user's OSkin global toggle choices) ---
    auto applyPreset = [&](UserConfig preset) {
        preset.protectCustomOverhauls = g_draft.protectCustomOverhauls;
        preset.playerFollowsRules = g_draft.playerFollowsRules;
        g_draft = std::move(preset);
        g_dirty = true;
    };
    ImGui::Text("Quick Presets:");
    ImGui::SameLine();
    if (ImGui::Button("Classic RSV (Default)")) {
        applyPreset(UserConfig::MakeClassicRsv());
    }
    ImGui::SameLine();
    if (ImGui::Button("Lore-Friendly")) {
        applyPreset(UserConfig::MakeLoreFriendly());
    }
    ImGui::SameLine();
    if (ImGui::Button("Young Females")) {
        applyPreset(UserConfig::MakeYoungFemales());
    }
    ImGui::SameLine();
    if (ImGui::Button("High Fantasy")) {
        applyPreset(UserConfig::MakeHighFantasy());
    }
    ImGui::SameLine();
    if (ImGui::Button("Pure Racial")) {
        applyPreset(UserConfig::MakePureRacial());
    }
    ImGui::SameLine();
    if (ImGui::Button("Rescan Folders")) {
        ctrl.RescanAssets();
        g_feedback = ctrl.GetDiagnostics().lastStatusMessage;
        g_feedbackOk = true;
    }

    ImGui::Separator();

    // --- Section 1: General Settings ---
    if (ImGui::CollapsingHeader("General, Overhaul Protection & Head Normals", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (RenderSexComboNoOff("NPC Sex Scope", g_draft.npcSexScope)) g_dirty = true;

        if (ImGui::Checkbox("Protect Custom-Texture NPC Overhauls (ColdSun / Bijin / Custom-Skin)", &g_draft.protectCustomOverhauls)) {
            g_dirty = true;
        }
        if (ImGui::Checkbox("Player Character Follows RSV Rules Automatically", &g_draft.playerFollowsRules)) {
            g_dirty = true;
        }
        if (ImGui::Checkbox("Also Give Elder Skin to Non-ElderRace Old Voices", &g_draft.includeEldersOldVoices)) {
            g_dirty = true;
        }

        int headIdx = static_cast<int>(g_draft.headNormalsMode);
        if (ImGui::Combo("Young & Old Head Normals", &headIdx, kHeadModeItems, 4)) {
            g_draft.headNormalsMode = static_cast<HeadNormalsMode>(headIdx);
            g_dirty = true;
        }
    }

    // --- Section 2: BnP Teeth Variance ---
    if (ImGui::CollapsingHeader("BnP Teeth Variance")) {
        ImGui::SetNextItemWidth(200.0f);
        if (RenderSexComboWithOff("BnP Teeth Distribution", g_draft.teethScope)) g_dirty = true;

        if (g_draft.teethScope != SexScope::Off) {
            ImGui::Spacing();
            ImGui::Text("Quick Teeth Filters:");
            ImGui::SameLine();
            if (ImGui::Button("All 16 (Default)")) {
                g_draft.teeth = TeethConfig::MakeAllEnabled();
                g_dirty = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("No Rotten / Missing")) {
                g_draft.teeth = TeethConfig::MakeNoDecayOrMissing();
                g_dirty = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Clean & Fantasy Only")) {
                g_draft.teeth = TeethConfig::MakeCleanAndFantasyOnly();
                g_dirty = true;
            }

            ImGui::Spacing();
            auto& t = g_draft.teeth;

            ImGui::TextDisabled("Natural & Stained:");
            if (ImGui::Checkbox("White##th", &t.white)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Yellow##th", &t.yellow)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Heavy Yellow##th", &t.heavyYellow)) g_dirty = true;

            ImGui::TextDisabled("Imperfections:");
            if (ImGui::Checkbox("Crooked##th", &t.crooked)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Gap (Young Eager Voices)##th", &t.gap)) g_dirty = true;

            ImGui::TextDisabled("Decay & Missing:");
            if (ImGui::Checkbox("Missing##th", &t.missing)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Missing Yellow##th", &t.missingYellow)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Rotten##th", &t.rotten)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Toothless (Grumpy Elders)##th", &t.toothless)) g_dirty = true;

            ImGui::TextDisabled("Gold & Vampire:");
            if (ImGui::Checkbox("Gold##th", &t.gold)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Heavy Gold##th", &t.heavyGold)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Bloody##th", &t.bloody)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Heavy Bloody##th", &t.heavyBloody)) g_dirty = true;

            ImGui::TextDisabled("Mer & Daedra:");
            if (ImGui::Checkbox("Sharp (Bosmer)##th", &t.sharp)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Fangs##th", &t.fangs)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Dremora##th", &t.dremora)) g_dirty = true;
        }
    }

    // --- Section 2: Akaviri (Asian) Skin ---
    if (ImGui::CollapsingHeader("Akaviri (RSV Asian) Variance")) {
        ImGui::TextDisabled("RSV authors recommend Imperials only (10%%) so Nords like Farkas keep Nord skin.");
        for (std::size_t i = 0; i < kHumanLabels.size(); ++i) {
            ImGui::PushID(static_cast<int>(100 + i));
            ImGui::Text("%s", kHumanLabels[i]);
            ImGui::SetNextItemWidth(220.0f);
            if (SliderPct5("Chance##ak", g_draft.akaviri[i].chancePct)) g_dirty = true;
            ImGui::SameLine();
            ImGui::SetNextItemWidth(160.0f);
            if (RenderSexComboNoOff("Sex##ak", g_draft.akaviri[i].scope)) g_dirty = true;
            ImGui::PopID();
        }
    }

    // --- Section 3: Fantasy Mer ---
    if (ImGui::CollapsingHeader("Fantasy Mer Skins (Altmer, Dunmer, Bosmer, Orsimer)")) {
        for (std::size_t i = 0; i < kMerLabels.size(); ++i) {
            ImGui::PushID(static_cast<int>(200 + i));
            ImGui::Text("%s (%s)", kMerLabels[i], kMerClassHints[i]);
            if (ImGui::Checkbox("By Class", &g_draft.fantasyMer[i].byClass)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("All (100%)", &g_draft.fantasyMer[i].allNonVampires)) g_dirty = true;
            ImGui::SameLine();
            ImGui::SetNextItemWidth(160.0f);
            if (RenderSexComboNoOff("Sex##fm", g_draft.fantasyMer[i].scope)) g_dirty = true;
            if (!g_draft.fantasyMer[i].allNonVampires) {
                ImGui::SetNextItemWidth(220.0f);
                if (SliderPct5("Random Chance##fm", g_draft.fantasyMer[i].randomChancePct)) g_dirty = true;
            }
            ImGui::PopID();
        }
    }

    // --- Section 4: Vampire Beast ---
    if (ImGui::CollapsingHeader("Vampire Beast Skin")) {
        auto renderVampRow = [&](const char* title, int id, VampireBeastConfig& v) {
            ImGui::PushID(id);
            ImGui::Text("%s", title);
            if (ImGui::Checkbox("Master/Boss Vampires", &v.bosses)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("All Vampires (100%)", &v.allVampires)) g_dirty = true;
            if (!v.allVampires) {
                ImGui::SetNextItemWidth(220.0f);
                if (SliderPct5("Random Chance##vb", v.randomChancePct)) g_dirty = true;
            }
            ImGui::PopID();
        };
        renderVampRow("Female Vampires", 300, g_draft.vampireBeastFemale);
        renderVampRow("Male Vampires", 301, g_draft.vampireBeastMale);
    }

    // --- Section 5: Class Muscularity Tiers ---
    if (ImGui::CollapsingHeader("Classes Body Muscularity Normals")) {
        auto renderMuscRow = [&](const char* title, int id, ClassMuscleConfig& cm) {
            ImGui::PushID(id);
            ImGui::Text("%s:", title);
            ImGui::SameLine();
            if (ImGui::Checkbox("Skinny", &cm.skinny)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Smooth", &cm.smooth)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Fit", &cm.fit)) g_dirty = true;
            ImGui::SameLine();
            if (ImGui::Checkbox("Muscular", &cm.muscular)) g_dirty = true;
            ImGui::PopID();
        };
        renderMuscRow("Females", 400, g_draft.classMusclesFemale);
        renderMuscRow("Males  ", 401, g_draft.classMusclesMale);
    }

    ImGui::Separator();
    ImGui::Spacing();

    // --- Save & Apply Action Bar ---
    const ImVec4 btnCol = g_dirty ? ImVec4(0.20f, 0.68f, 0.30f, 1.0f) : ImVec4(0.32f, 0.42f, 0.55f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, btnCol);
    if (ImGui::Button(g_dirty ? "Save & Update OSkin Rules *" : "Save & Update OSkin Rules")) {
        std::string msg;
        g_feedbackOk = ctrl.SaveAndApply(g_draft, &msg);
        g_feedback = msg;
        if (g_feedbackOk) g_dirty = false;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    if (ImGui::Button("Revert Unsaved")) {
        g_draft = ctrl.GetConfig();
        g_dirty = false;
        g_feedback = "Reverted to saved settings.";
        g_feedbackOk = true;
    }

    if (!g_feedback.empty()) {
        ImGui::Spacing();
        const ImVec4 col = g_feedbackOk ? ImVec4(0.45f, 0.90f, 0.55f, 1.0f) : ImVec4(1.0f, 0.40f, 0.40f, 1.0f);
        ImGui::TextColored(col, "%s", g_feedback.c_str());
    }
}

void __stdcall RenderConfigurator() {
    try {
        RenderConfiguratorBody();
    } catch (const std::exception& ex) {
        SKSE::log::error("Exception in MenuUI::RenderConfigurator: {}", ex.what());
    } catch (...) {
        SKSE::log::error("Unknown exception in MenuUI::RenderConfigurator");
    }
}

}  // namespace

void RegisterMenu() {
    if (!SKSEMenuFramework::IsInstalled()) {
        SKSE::log::info("SKSEMenuFramework not installed; skipping in-game BnP RSV UI registration (auto-config still active).");
        return;
    }

    SKSEMenuFramework::SetSection("OSkin - BnP RSV");
    SKSEMenuFramework::AddSectionItem("Configurator", RenderConfigurator);
    SKSE::log::info("Registered 'OSkin - BnP RSV' menu in SKSEMenuFramework.");
}

}  // namespace oskin_rsv::ui
