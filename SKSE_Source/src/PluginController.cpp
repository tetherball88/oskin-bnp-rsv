#include "PluginController.h"

#include <Windows.h>
#include <array>
#include <chrono>

namespace oskin_rsv::runtime {

namespace {

std::string PathToUtf8(const std::filesystem::path& p) {
    const auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

}  // namespace

PluginController& PluginController::GetSingleton() {
    static PluginController instance;
    return instance;
}

std::filesystem::path PluginController::ResolveDataDir() const {
    wchar_t exeBuf[4096]{};
    const DWORD len = GetModuleFileNameW(nullptr, exeBuf, static_cast<DWORD>(std::size(exeBuf)));
    if (len > 0 && len < std::size(exeBuf)) {
        std::filesystem::path exePath(exeBuf);
        auto candidate = exePath.parent_path() / "Data";
        std::error_code ec;
        if (std::filesystem::is_directory(candidate, ec)) {
            return candidate;
        }
    }
    std::error_code ec;
    const auto cwd = std::filesystem::current_path(ec);
    return ec ? std::filesystem::path("Data") : (cwd / "Data");
}

std::filesystem::path PluginController::ConfigPath() const {
    return dataDir_ / "SKSE" / "Plugins" / "OSkinBnPRSV" / "config.json";
}

void PluginController::OnPostLoad() {
    const auto t0 = std::chrono::steady_clock::now();
    std::lock_guard lock(mutex_);

    dataDir_ = ResolveDataDir();
    SKSE::log::info("kPostLoad: Scanning Data directory '{}'", PathToUtf8(dataDir_));

    std::string cfgErr;
    const auto cfgPath = ConfigPath();
    if (LoadUserConfig(cfgPath, config_, &cfgErr)) {
        SKSE::log::info("Loaded user config from '{}'", PathToUtf8(cfgPath));
    } else {
        if (!cfgErr.empty()) {
            SKSE::log::warn("Config load warning ({}): using Classic RSV defaults", cfgErr);
        } else {
            SKSE::log::info("No existing config.json found; writing Classic RSV defaults to '{}'", PathToUtf8(cfgPath));
            SaveUserConfig(cfgPath, config_, nullptr);
        }
    }

    // Read current ownTexturesGetSkins & playerFollowsRules from OSkin_Settings.json (read-only)
    // so startup NEVER resets user changes made in OSkin's Settings tab or another mod.
    SyncConfigFromOSkinSettings(dataDir_, config_);

    assets_ = ScanDataTextures(dataDir_);

    SKSE::log::info(
        "Discovered BnP RSV assets: FemaleRsv='{}' ({} races), MaleRsv='{}' ({} races), Teeth='{}' ({} types), DetectedCustomSkinNpcs={}",
        assets_.femaleRsvRoot, assets_.femaleRaceDirs.size(),
        assets_.maleRsvRoot, assets_.maleRaceDirs.size(),
        assets_.teethRsvRoot, assets_.teethDirs.size(),
        assets_.customOverhauledNpcs.size());

    if (!assets_.HasAnySkins()) {
        std::string resetErr;
        WriteOSkinBundleToData(dataDir_, assets_, config_, stats_, &resetErr);
        SKSE::log::warn("No BnP RSV racial texture folders detected under Data\\textures\\. Ensure BnP - RSV Patch is installed.");
        diag_.lastStatusMessage = "No BnP RSV textures detected under Data\\textures\\.";
        diag_.lastSaveSucceeded = false;
        return;
    }

    std::string genErr;
    if (WriteOSkinBundleToData(dataDir_, assets_, config_, stats_, &genErr)) {
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - t0).count();
        SKSE::log::info(
            "Generated OSkin bundle in {} ms: {} packs ({} visible in K menu), {} rules, {} mixes (updated: packs={}, rules={})",
            ms, stats_.packsWritten, stats_.visiblePacks, stats_.rulesWritten, stats_.mixesWritten,
            stats_.packsFileUpdated, stats_.rulesFileUpdated);
        diag_.lastStatusMessage = "Ready (" + std::to_string(stats_.visiblePacks) + " visible packs, " +
                                  std::to_string(stats_.rulesWritten) + " rules).";
        diag_.lastSaveSucceeded = true;
    } else {
        SKSE::log::error("Failed to write OSkin bundle: {}", genErr);
        diag_.lastStatusMessage = "Write failed: " + genErr;
        diag_.lastSaveSucceeded = false;
    }
}

void PluginController::OnDataLoaded() {
    std::lock_guard lock(mutex_);

    diag_.oskinDllLoaded = (GetModuleHandleW(L"OSkin.dll") != nullptr);
    if (!diag_.oskinDllLoaded) {
        SKSE::log::warn("OSkin.dll is NOT loaded! Install OSkin NG for skin distribution to take effect.");
    } else {
        SKSE::log::info("Detected OSkin.dll loaded.");
    }

    diag_.conflictingRsvPlugins.clear();
    if (auto* dh = RE::TESDataHandler::GetSingleton()) {
        constexpr std::array<const char*, 4> kLegacyRsvPlugins = {
            "Racial Skin Variance - SPID.esp",
            "RSV - Add On - Classes.esp",
            "RSV - SoS Patch.esp",
            "RSV - Add On - SnowFemale.esp",
        };
        for (const char* modName : kLegacyRsvPlugins) {
            if (dh->LookupModByName(modName) != nullptr) {
                diag_.conflictingRsvPlugins.emplace_back(modName);
                SKSE::log::warn("CONFLICT: Legacy RSV plugin '{}' is active! Uninstall Racial Skin Variance - SPID completely — OSkinBnPRSV uses BnP - RSV Patch directly.", modName);
            }
        }
    }
}

void PluginController::RescanAssets() {
    std::lock_guard lock(mutex_);
    if (dataDir_.empty()) dataDir_ = ResolveDataDir();
    assets_ = ScanDataTextures(dataDir_);
    diag_.lastStatusMessage = "Rescanned Data\\textures (" +
                              std::to_string(assets_.femaleRaceDirs.size()) + "F + " +
                              std::to_string(assets_.maleRaceDirs.size()) + "M races).";
    diag_.lastSaveSucceeded = true;
}

bool PluginController::SaveAndApply(const UserConfig& newConfig, std::string* outMessage) {
    std::lock_guard lock(mutex_);
    if (dataDir_.empty()) dataDir_ = ResolveDataDir();

    const bool protectChanged = (newConfig.protectCustomOverhauls != config_.protectCustomOverhauls);
    const bool playerChanged = (newConfig.playerFollowsRules != config_.playerFollowsRules);

    config_ = newConfig;
    std::string err;
    if (!SaveUserConfig(ConfigPath(), config_, &err)) {
        diag_.lastStatusMessage = "Failed to save config.json: " + err;
        diag_.lastSaveSucceeded = false;
        if (outMessage) *outMessage = diag_.lastStatusMessage;
        return false;
    }

    if (!WriteOSkinBundleToData(dataDir_, assets_, config_, stats_, &err)) {
        diag_.lastStatusMessage = "Failed to write OSkin JSONs: " + err;
        diag_.lastSaveSucceeded = false;
        if (outMessage) *outMessage = diag_.lastStatusMessage;
        return false;
    }

    if (protectChanged || playerChanged) {
        std::optional<bool> ownTexOpt = protectChanged ? std::optional<bool>(!config_.protectCustomOverhauls) : std::nullopt;
        std::optional<bool> playerOpt = playerChanged ? std::optional<bool>(config_.playerFollowsRules) : std::nullopt;
        if (!PatchOSkinSettingsFile(dataDir_, ownTexOpt, playerOpt, stats_.settingsFileUpdated, &err)) {
            diag_.lastStatusMessage = "Saved rules, but failed to update OSkin_Settings.json: " + err;
            diag_.lastSaveSucceeded = false;
            if (outMessage) *outMessage = diag_.lastStatusMessage;
            return false;
        }
    }

    const bool needsRestart = stats_.packsFileUpdated;
    diag_.lastStatusMessage = needsRestart
        ? "Saved (" + std::to_string(stats_.rulesWritten) + " rules). Packs changed — restart Skyrim to rescan packs."
        : "Saved (" + std::to_string(stats_.rulesWritten) + " rules)! Open OSkin menu -> Reload config to apply live.";
    diag_.lastSaveSucceeded = true;
    SKSE::log::info("User saved config via UI: {}", diag_.lastStatusMessage);
    if (outMessage) *outMessage = diag_.lastStatusMessage;
    return true;
}

UserConfig PluginController::GetConfig() const {
    std::lock_guard lock(mutex_);
    return config_;
}

DiscoveredAssets PluginController::GetAssets() const {
    std::lock_guard lock(mutex_);
    return assets_;
}

GenerationStats PluginController::GetStats() const {
    std::lock_guard lock(mutex_);
    return stats_;
}

RuntimeDiagnostics PluginController::GetDiagnostics() const {
    std::lock_guard lock(mutex_);
    return diag_;
}

}  // namespace oskin_rsv::runtime
