#pragma once

#include <array>
#include <filesystem>
#include <string>

namespace oskin_rsv {

enum class SexScope : int {
    Off = 0,
    Both = 1,
    FemalesOnly = 2,
    MalesOnly = 3,
};

enum class HeadNormalsMode : int {
    LoreBoth = 0,
    FemalesYoung_MalesVoice = 1,
    FemalesVoice_MalesYoung = 2,
    AllYoung = 3,
};

struct AkaviriRaceConfig {
    int chancePct = 0;  // 0..100 (5% increments recommended)
    SexScope scope = SexScope::Both;
    bool operator==(const AkaviriRaceConfig&) const = default;
};

struct FantasyMerConfig {
    bool byClass = true;
    int randomChancePct = 10;  // 0..100
    bool allNonVampires = false;
    SexScope scope = SexScope::Both;
    bool operator==(const FantasyMerConfig&) const = default;
};

struct VampireBeastConfig {
    bool bosses = true;
    int randomChancePct = 10;  // 0..100
    bool allVampires = false;
    bool operator==(const VampireBeastConfig&) const = default;
};

struct ClassMuscleConfig {
    bool skinny = true;
    bool smooth = true;
    bool fit = true;
    bool muscular = true;
    bool operator==(const ClassMuscleConfig&) const = default;
};

struct TeethConfig {
    bool white = true;
    bool yellow = true;
    bool heavyYellow = true;
    bool crooked = true;
    bool gap = true;
    bool missing = true;
    bool missingYellow = true;
    bool rotten = true;
    bool toothless = true;
    bool gold = true;
    bool heavyGold = true;
    bool bloody = true;
    bool heavyBloody = true;
    bool sharp = true;
    bool fangs = true;
    bool dremora = true;

    static TeethConfig MakeAllEnabled() { return TeethConfig{}; }
    static TeethConfig MakeNoDecayOrMissing() {
        TeethConfig t;
        t.missing = false;
        t.missingYellow = false;
        t.rotten = false;
        t.toothless = false;
        return t;
    }
    static TeethConfig MakeCleanAndFantasyOnly() {
        TeethConfig t = MakeNoDecayOrMissing();
        t.heavyYellow = false;
        t.crooked = false;
        t.gap = false;
        return t;
    }

    bool operator==(const TeethConfig&) const = default;
};

struct UserConfig {
    SexScope npcSexScope = SexScope::Both;
    bool protectCustomOverhauls = true;  // synced with OSkin_Settings.json ownTexturesGetSkins
    bool playerFollowsRules = false;     // synced with OSkin_Settings.json playerFollowsRules
    bool includeEldersOldVoices = false;  // false = ElderRace only (upstream RSV)

    HeadNormalsMode headNormalsMode = HeadNormalsMode::LoreBoth;
    SexScope teethScope = SexScope::Both;
    TeethConfig teeth{};

    // 0=Breton, 1=Imperial, 2=Nord, 3=Redguard
    std::array<AkaviriRaceConfig, 4> akaviri{};

    // 0=Altmer, 1=Dunmer, 2=Bosmer, 3=Orsimer
    std::array<FantasyMerConfig, 4> fantasyMer{};

    VampireBeastConfig vampireBeastFemale{};
    VampireBeastConfig vampireBeastMale{};

    ClassMuscleConfig classMusclesFemale{};
    ClassMuscleConfig classMusclesMale{};

    static UserConfig MakeClassicRsv();
    static UserConfig MakeLoreFriendly();
    static UserConfig MakeYoungFemales();
    static UserConfig MakeHighFantasy();
    static UserConfig MakePureRacial();

    bool operator==(const UserConfig&) const = default;
};

bool LoadUserConfig(const std::filesystem::path& path, UserConfig& outConfig, std::string* outError = nullptr);
bool SaveUserConfig(const std::filesystem::path& path, const UserConfig& config, std::string* outError = nullptr);

const char* SexScopeName(SexScope scope);
const char* HeadNormalsModeName(HeadNormalsMode mode);

}  // namespace oskin_rsv
