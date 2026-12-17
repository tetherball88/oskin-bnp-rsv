#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "oskin_rsv/Config.h"
#include "oskin_rsv/VfsScanner.h"

namespace oskin_rsv {

struct GenerationStats {
    std::size_t packsWritten = 0;
    std::size_t visiblePacks = 0;
    std::size_t rulesWritten = 0;
    std::size_t mixesWritten = 0;
    std::size_t hiddenSkins = 0;
    bool packsFileUpdated = false;
    bool rulesFileUpdated = false;
    bool settingsFileUpdated = false;
};

struct GeneratedBundle {
    std::string packsJson;
    std::string rulesJson;
    GenerationStats stats{};
};

// Reads ownTexturesGetSkins & playerFollowsRules from Data\SKSE\Plugins\OSkin\OSkin_Settings.json
// into config (read-only) so startup never resets user edits made in OSkin's Settings tab.
void SyncConfigFromOSkinSettings(const std::filesystem::path& dataDir, UserConfig& config);

// Patches ONLY the specified keys in Data\SKSE\Plugins\OSkin\OSkin_Settings.json in-place,
// preserving every other key (menuHotkey, disableSkinDistribution, blacklistedSkinsShowInMenu, etc.).
bool PatchOSkinSettingsFile(
    const std::filesystem::path& dataDir,
    std::optional<bool> ownTexturesGetSkins,
    std::optional<bool> playerFollowsRules,
    bool& outChanged,
    std::string* outError = nullptr);

// Generates OSkin pack/rule JSON strings in memory (pure, deterministic, testable).
GeneratedBundle GenerateOSkinBundle(
    const DiscoveredAssets& assets,
    const UserConfig& config);

// Writes generated pack/rule JSONs into Data\SKSE\Plugins\OSkin\ (in-place truncation, only if changed).
// Never writes or resets OSkin_Settings.json on load.
bool WriteOSkinBundleToData(
    const std::filesystem::path& dataDir,
    const DiscoveredAssets& assets,
    const UserConfig& config,
    GenerationStats& outStats,
    std::string* outError = nullptr);

}  // namespace oskin_rsv
