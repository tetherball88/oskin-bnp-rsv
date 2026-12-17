#pragma once

#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#include "oskin_rsv/Config.h"
#include "oskin_rsv/OSkinJsonGenerator.h"
#include "oskin_rsv/VfsScanner.h"

namespace oskin_rsv::runtime {

struct RuntimeDiagnostics {
    bool oskinDllLoaded = false;
    std::vector<std::string> conflictingRsvPlugins;
    std::string lastStatusMessage;
    bool lastSaveSucceeded = true;
};

class PluginController {
public:
    static PluginController& GetSingleton();

    // Called at SKSE kPostLoad — runs BEFORE OSkin.dll scans packs/includes at kDataLoaded!
    void OnPostLoad();

    // Called at SKSE kDataLoaded — checks active conflicting RSV ESPs and OSkin.dll presence.
    void OnDataLoaded();

    // Rescans Data/textures.
    void RescanAssets();

    // Saves UserConfig and regenerates OSkin JSON files in-place.
    bool SaveAndApply(const UserConfig& newConfig, std::string* outMessage = nullptr);

    UserConfig GetConfig() const;
    DiscoveredAssets GetAssets() const;
    GenerationStats GetStats() const;
    RuntimeDiagnostics GetDiagnostics() const;

private:
    PluginController() = default;

    std::filesystem::path ResolveDataDir() const;
    std::filesystem::path ConfigPath() const;

    mutable std::mutex mutex_;
    std::filesystem::path dataDir_;
    UserConfig config_ = UserConfig::MakeClassicRsv();
    DiscoveredAssets assets_{};
    GenerationStats stats_{};
    RuntimeDiagnostics diag_{};
};

}  // namespace oskin_rsv::runtime
