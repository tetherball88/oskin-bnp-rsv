#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace oskin_rsv {

struct DiscoveredAssets {
    // Relative paths under Data\textures\ using Windows backslashes (as expected by OSkin)
    std::string femaleRsvRoot;
    std::string maleRsvRoot;
    std::string teethRsvRoot;

    std::string femaleSharedDir;  // <femaleRsvRoot>\Female
    std::string maleSharedDir;    // <maleRsvRoot>\Male
    std::string snowElfFemaleDir;

    bool usedAutoConvertFemale = false;
    bool usedAutoConvertMale = false;
    bool usedAutoConvertTeeth = false;

    // Raw OSkin Auto-Convert mega-packs detected under Data\textures\OSkin\*
    std::vector<std::string> rawAutoConvertPacks;

    // Race folder resolution (keyed by canonical label: Breton, Imperial, Nord, Redguard, Altmer, Dunmer, Bosmer, Orsimer)
    std::map<std::string, std::string> femaleRaceDirs;
    std::map<std::string, std::string> maleRaceDirs;
    std::map<std::string, bool> femaleHasFantasy;
    std::map<std::string, bool> maleHasFantasy;

    // Special race / sub-race folders (keyed by label: Asian, Elder, Dremora, Afflicted, Snow Elf, Vampire Beast, Vampire Body)
    std::map<std::string, std::string> femaleSpecialDirs;
    std::map<std::string, std::string> maleSpecialDirs;

    // Head age normal folders
    std::string femaleHeadYoungDir;
    std::string femaleHeadOldDir;
    std::string maleHeadYoungDir;
    std::string maleHeadOldDir;

    // Teeth folders (keyed by label: Bloody, Heavy Bloody, Crooked, ..., White)
    std::map<std::string, std::string> teethDirs;

    // Normalized "plugin.esm|XXXXXX" keys (lowercase plugin, 6-digit uppercase hex FormID)
    // for tracked named/boss NPCs that actually have custom skin textures in loose FaceGen NIFs,
    // an active SkyPatcher visual-style/skin override, or an active SPID RSVignore rule.
    std::set<std::string> customOverhauledNpcs;

    bool HasAnySkins() const {
        return !femaleRaceDirs.empty() || !maleRaceDirs.empty();
    }
    bool HasTeeth() const {
        return !teethDirs.empty();
    }
};

// Formats a canonical NPC lookup key: "<lowercase plugin>|<6-char uppercase hex FormID>".
std::string MakeNpcKey(std::string_view plugin, std::string_view formIdHex);

// Scans Data\ for tracked named/boss NPCs with actual custom-skin FaceGen NIFs, active
// SkyPatcher visual overrides, or active SPID RSVignore rules.
std::set<std::string> ScanCustomOverhauledNpcs(const std::filesystem::path& dataDir);

// Converts a discovered directory path into a clean OSkin-compatible relative path under Data\textures\
// without calling weakly_canonical / GetFinalPathNameByHandleW (which pierces MO2 USVFS into ..\..\mods\...).
std::string NormalizeTextureRelPath(const std::filesystem::path& texRoot, const std::filesystem::path& fullDir);

// Scans Data\textures\ (supports both standard Nexus RSV paths and any OSkin Auto-Convert folder names)
// and detects per-NPC custom-skin overhauls under Data\.
DiscoveredAssets ScanDataTextures(const std::filesystem::path& dataDir);

}  // namespace oskin_rsv
