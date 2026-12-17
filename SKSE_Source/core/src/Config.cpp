#include "oskin_rsv/Config.h"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace oskin_rsv {

namespace {

int ClampPct(int value) {
    return std::clamp(value, 0, 100);
}

SexScope ParseSexScope(const nlohmann::json& j, SexScope fallback) {
    if (j.is_string()) {
        const auto s = j.get<std::string>();
        if (s == "off") return SexScope::Off;
        if (s == "both") return SexScope::Both;
        if (s == "female") return SexScope::FemalesOnly;
        if (s == "male") return SexScope::MalesOnly;
    } else if (j.is_number_integer()) {
        const int v = j.get<int>();
        if (v >= 0 && v <= 3) return static_cast<SexScope>(v);
    }
    return fallback;
}

std::string SexScopeToJson(SexScope s) {
    switch (s) {
        case SexScope::Off: return "off";
        case SexScope::Both: return "both";
        case SexScope::FemalesOnly: return "female";
        case SexScope::MalesOnly: return "male";
    }
    return "both";
}

HeadNormalsMode ParseHeadMode(const nlohmann::json& j, HeadNormalsMode fallback) {
    if (j.is_string()) {
        const auto s = j.get<std::string>();
        if (s == "lore_both" || s == "voices_both") return HeadNormalsMode::LoreBoth;
        if (s == "females_young_males_voice" || s == "all_females_young_male_age") {
            return HeadNormalsMode::FemalesYoung_MalesVoice;
        }
        if (s == "females_voice_males_young") return HeadNormalsMode::FemalesVoice_MalesYoung;
        if (s == "all_young") return HeadNormalsMode::AllYoung;
    } else if (j.is_number_integer()) {
        const int v = j.get<int>();
        if (v >= 0 && v <= 3) return static_cast<HeadNormalsMode>(v);
    }
    return fallback;
}

std::string HeadModeToJson(HeadNormalsMode m) {
    switch (m) {
        case HeadNormalsMode::LoreBoth: return "lore_both";
        case HeadNormalsMode::FemalesYoung_MalesVoice: return "females_young_males_voice";
        case HeadNormalsMode::FemalesVoice_MalesYoung: return "females_voice_males_young";
        case HeadNormalsMode::AllYoung: return "all_young";
    }
    return "lore_both";
}

constexpr std::array<const char*, 4> kHumanKeys = {"breton", "imperial", "nord", "redguard"};
constexpr std::array<const char*, 4> kMerKeys = {"altmer", "dunmer", "bosmer", "orsimer"};

}  // namespace

UserConfig UserConfig::MakeClassicRsv() {
    UserConfig cfg;
    cfg.npcSexScope = SexScope::Both;
    cfg.protectCustomOverhauls = true;
    cfg.playerFollowsRules = false;
    cfg.includeEldersOldVoices = false;
    cfg.headNormalsMode = HeadNormalsMode::LoreBoth;
    cfg.teethScope = SexScope::Both;

    // Classic upstream RSV: 10% Akaviri across all 4 human races
    for (auto& ak : cfg.akaviri) {
        ak = {10, SexScope::Both};
    }
    for (auto& fm : cfg.fantasyMer) {
        fm = {true, 10, false, SexScope::Both};
    }

    cfg.vampireBeastFemale = {true, 10, false};
    cfg.vampireBeastMale = {true, 10, false};
    cfg.classMusclesFemale = {true, true, true, true};
    cfg.classMusclesMale = {true, true, true, true};
    return cfg;
}

UserConfig UserConfig::MakeLoreFriendly() {
    UserConfig cfg = MakeClassicRsv();
    // Imperials-only 10% Akaviri (keeps Nords like Farkas Nord)
    cfg.akaviri[0] = {0, SexScope::Both};
    cfg.akaviri[1] = {10, SexScope::Both};
    cfg.akaviri[2] = {0, SexScope::Both};
    cfg.akaviri[3] = {0, SexScope::Both};
    // Class-targeted Fantasy Mer only (0% random) & Boss-only Vampire Beasts (0% random)
    for (auto& fm : cfg.fantasyMer) {
        fm = {true, 0, false, SexScope::Both};
    }
    cfg.vampireBeastFemale = {true, 0, false};
    cfg.vampireBeastMale = {true, 0, false};
    return cfg;
}

UserConfig UserConfig::MakeYoungFemales() {
    UserConfig cfg = MakeClassicRsv();
    cfg.headNormalsMode = HeadNormalsMode::FemalesYoung_MalesVoice;
    cfg.akaviri[0] = {0, SexScope::Both};
    cfg.akaviri[1] = {10, SexScope::Both};
    cfg.akaviri[2] = {0, SexScope::Both};
    cfg.akaviri[3] = {0, SexScope::Both};
    return cfg;
}

UserConfig UserConfig::MakeHighFantasy() {
    UserConfig cfg = MakeClassicRsv();
    cfg.akaviri[0] = {0, SexScope::Both};
    cfg.akaviri[1] = {10, SexScope::Both};
    cfg.akaviri[2] = {0, SexScope::Both};
    cfg.akaviri[3] = {0, SexScope::Both};
    for (auto& fm : cfg.fantasyMer) {
        fm = {true, 100, true, SexScope::Both};
    }
    cfg.vampireBeastFemale = {true, 25, false};
    cfg.vampireBeastMale = {true, 25, false};
    return cfg;
}

UserConfig UserConfig::MakePureRacial() {
    UserConfig cfg = MakeClassicRsv();
    for (auto& ak : cfg.akaviri) {
        ak = {0, SexScope::Both};
    }
    for (auto& fm : cfg.fantasyMer) {
        fm = {false, 0, false, SexScope::Both};
    }
    cfg.vampireBeastFemale = {false, 0, false};
    cfg.vampireBeastMale = {false, 0, false};
    cfg.classMusclesFemale = {false, false, false, false};
    cfg.classMusclesMale = {false, false, false, false};
    return cfg;
}

bool LoadUserConfig(const std::filesystem::path& path, UserConfig& outConfig, std::string* outError) {
    outConfig = UserConfig::MakeClassicRsv();
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return false;
    }

    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        if (outError) *outError = "Failed to open config file for reading";
        return false;
    }

    try {
        nlohmann::json j = nlohmann::json::parse(ifs);
        if (!j.is_object()) {
            if (outError) *outError = "Config root is not a JSON object";
            return false;
        }

        if (j.contains("npcSexScope")) {
            outConfig.npcSexScope = ParseSexScope(j["npcSexScope"], outConfig.npcSexScope);
            if (outConfig.npcSexScope == SexScope::Off) outConfig.npcSexScope = SexScope::Both;
        }
        if (j.contains("protectCustomOverhauls") && j["protectCustomOverhauls"].is_boolean()) {
            outConfig.protectCustomOverhauls = j["protectCustomOverhauls"].get<bool>();
        }
        if (j.contains("playerFollowsRules") && j["playerFollowsRules"].is_boolean()) {
            outConfig.playerFollowsRules = j["playerFollowsRules"].get<bool>();
        }
        if (j.contains("includeEldersOldVoices") && j["includeEldersOldVoices"].is_boolean()) {
            outConfig.includeEldersOldVoices = j["includeEldersOldVoices"].get<bool>();
        }
        if (j.contains("headNormalsMode")) {
            outConfig.headNormalsMode = ParseHeadMode(j["headNormalsMode"], outConfig.headNormalsMode);
        }
        if (j.contains("teethScope")) {
            outConfig.teethScope = ParseSexScope(j["teethScope"], outConfig.teethScope);
        }
        if (j.contains("teeth") && j["teeth"].is_object()) {
            const auto& t = j["teeth"];
            auto rdBool = [&](const char* k, bool& dst) {
                if (t.contains(k) && t[k].is_boolean()) dst = t[k].get<bool>();
            };
            rdBool("white", outConfig.teeth.white);
            rdBool("yellow", outConfig.teeth.yellow);
            rdBool("heavyYellow", outConfig.teeth.heavyYellow);
            rdBool("crooked", outConfig.teeth.crooked);
            rdBool("gap", outConfig.teeth.gap);
            rdBool("missing", outConfig.teeth.missing);
            rdBool("missingYellow", outConfig.teeth.missingYellow);
            rdBool("rotten", outConfig.teeth.rotten);
            rdBool("toothless", outConfig.teeth.toothless);
            rdBool("gold", outConfig.teeth.gold);
            rdBool("heavyGold", outConfig.teeth.heavyGold);
            rdBool("bloody", outConfig.teeth.bloody);
            rdBool("heavyBloody", outConfig.teeth.heavyBloody);
            rdBool("sharp", outConfig.teeth.sharp);
            rdBool("fangs", outConfig.teeth.fangs);
            rdBool("dremora", outConfig.teeth.dremora);
        }

        if (j.contains("akaviri") && j["akaviri"].is_object()) {
            const auto& akObj = j["akaviri"];
            for (std::size_t i = 0; i < kHumanKeys.size(); ++i) {
                if (akObj.contains(kHumanKeys[i]) && akObj[kHumanKeys[i]].is_object()) {
                    const auto& item = akObj[kHumanKeys[i]];
                    if (item.contains("chancePct") && item["chancePct"].is_number_integer()) {
                        outConfig.akaviri[i].chancePct = ClampPct(item["chancePct"].get<int>());
                    }
                    if (item.contains("scope")) {
                        outConfig.akaviri[i].scope = ParseSexScope(item["scope"], outConfig.akaviri[i].scope);
                    }
                }
            }
        }

        if (j.contains("fantasyMer") && j["fantasyMer"].is_object()) {
            const auto& fmObj = j["fantasyMer"];
            for (std::size_t i = 0; i < kMerKeys.size(); ++i) {
                if (fmObj.contains(kMerKeys[i]) && fmObj[kMerKeys[i]].is_object()) {
                    const auto& item = fmObj[kMerKeys[i]];
                    if (item.contains("byClass") && item["byClass"].is_boolean()) {
                        outConfig.fantasyMer[i].byClass = item["byClass"].get<bool>();
                    }
                    if (item.contains("randomChancePct") && item["randomChancePct"].is_number_integer()) {
                        outConfig.fantasyMer[i].randomChancePct = ClampPct(item["randomChancePct"].get<int>());
                    }
                    if (item.contains("allNonVampires") && item["allNonVampires"].is_boolean()) {
                        outConfig.fantasyMer[i].allNonVampires = item["allNonVampires"].get<bool>();
                    }
                    if (item.contains("scope")) {
                        outConfig.fantasyMer[i].scope = ParseSexScope(item["scope"], outConfig.fantasyMer[i].scope);
                    }
                }
            }
        }

        auto loadVamp = [](const nlohmann::json& parent, const char* key, VampireBeastConfig& dst) {
            if (parent.contains(key) && parent[key].is_object()) {
                const auto& v = parent[key];
                if (v.contains("bosses") && v["bosses"].is_boolean()) dst.bosses = v["bosses"].get<bool>();
                if (v.contains("randomChancePct") && v["randomChancePct"].is_number_integer()) {
                    dst.randomChancePct = ClampPct(v["randomChancePct"].get<int>());
                }
                if (v.contains("allVampires") && v["allVampires"].is_boolean()) {
                    dst.allVampires = v["allVampires"].get<bool>();
                }
            }
        };
        if (j.contains("vampireBeast") && j["vampireBeast"].is_object()) {
            loadVamp(j["vampireBeast"], "female", outConfig.vampireBeastFemale);
            loadVamp(j["vampireBeast"], "male", outConfig.vampireBeastMale);
        }

        auto loadMusc = [](const nlohmann::json& parent, const char* key, ClassMuscleConfig& dst) {
            if (parent.contains(key) && parent[key].is_object()) {
                const auto& m = parent[key];
                if (m.contains("skinny") && m["skinny"].is_boolean()) dst.skinny = m["skinny"].get<bool>();
                if (m.contains("smooth") && m["smooth"].is_boolean()) dst.smooth = m["smooth"].get<bool>();
                if (m.contains("fit") && m["fit"].is_boolean()) dst.fit = m["fit"].get<bool>();
                if (m.contains("muscular") && m["muscular"].is_boolean()) dst.muscular = m["muscular"].get<bool>();
            }
        };
        if (j.contains("classMuscles") && j["classMuscles"].is_object()) {
            loadMusc(j["classMuscles"], "female", outConfig.classMusclesFemale);
            loadMusc(j["classMuscles"], "male", outConfig.classMusclesMale);
        }

        return true;
    } catch (const std::exception& ex) {
        if (outError) *outError = ex.what();
        return false;
    }
}

bool SaveUserConfig(const std::filesystem::path& path, const UserConfig& config, std::string* outError) {
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }

    nlohmann::ordered_json j;
    j["npcSexScope"] = SexScopeToJson(config.npcSexScope);
    j["protectCustomOverhauls"] = config.protectCustomOverhauls;
    j["playerFollowsRules"] = config.playerFollowsRules;
    j["includeEldersOldVoices"] = config.includeEldersOldVoices;
    j["headNormalsMode"] = HeadModeToJson(config.headNormalsMode);
    j["teethScope"] = SexScopeToJson(config.teethScope);
    j["teeth"] = nlohmann::ordered_json{
        {"white", config.teeth.white},
        {"yellow", config.teeth.yellow},
        {"heavyYellow", config.teeth.heavyYellow},
        {"crooked", config.teeth.crooked},
        {"gap", config.teeth.gap},
        {"missing", config.teeth.missing},
        {"missingYellow", config.teeth.missingYellow},
        {"rotten", config.teeth.rotten},
        {"toothless", config.teeth.toothless},
        {"gold", config.teeth.gold},
        {"heavyGold", config.teeth.heavyGold},
        {"bloody", config.teeth.bloody},
        {"heavyBloody", config.teeth.heavyBloody},
        {"sharp", config.teeth.sharp},
        {"fangs", config.teeth.fangs},
        {"dremora", config.teeth.dremora},
    };

    nlohmann::ordered_json akObj;
    for (std::size_t i = 0; i < kHumanKeys.size(); ++i) {
        akObj[kHumanKeys[i]] = nlohmann::ordered_json{
            {"chancePct", ClampPct(config.akaviri[i].chancePct)},
            {"scope", SexScopeToJson(config.akaviri[i].scope)},
        };
    }
    j["akaviri"] = std::move(akObj);

    nlohmann::ordered_json fmObj;
    for (std::size_t i = 0; i < kMerKeys.size(); ++i) {
        fmObj[kMerKeys[i]] = nlohmann::ordered_json{
            {"byClass", config.fantasyMer[i].byClass},
            {"randomChancePct", ClampPct(config.fantasyMer[i].randomChancePct)},
            {"allNonVampires", config.fantasyMer[i].allNonVampires},
            {"scope", SexScopeToJson(config.fantasyMer[i].scope)},
        };
    }
    j["fantasyMer"] = std::move(fmObj);

    j["vampireBeast"] = nlohmann::ordered_json{
        {"female", nlohmann::ordered_json{
            {"bosses", config.vampireBeastFemale.bosses},
            {"randomChancePct", ClampPct(config.vampireBeastFemale.randomChancePct)},
            {"allVampires", config.vampireBeastFemale.allVampires},
        }},
        {"male", nlohmann::ordered_json{
            {"bosses", config.vampireBeastMale.bosses},
            {"randomChancePct", ClampPct(config.vampireBeastMale.randomChancePct)},
            {"allVampires", config.vampireBeastMale.allVampires},
        }},
    };

    j["classMuscles"] = nlohmann::ordered_json{
        {"female", nlohmann::ordered_json{
            {"skinny", config.classMusclesFemale.skinny},
            {"smooth", config.classMusclesFemale.smooth},
            {"fit", config.classMusclesFemale.fit},
            {"muscular", config.classMusclesFemale.muscular},
        }},
        {"male", nlohmann::ordered_json{
            {"skinny", config.classMusclesMale.skinny},
            {"smooth", config.classMusclesMale.smooth},
            {"fit", config.classMusclesMale.fit},
            {"muscular", config.classMusclesMale.muscular},
        }},
    };

    const std::string serialized = j.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        if (outError) *outError = "Failed to open config file for writing";
        return false;
    }
    ofs.write(serialized.data(), static_cast<std::streamsize>(serialized.size()));
    return ofs.good();
}

const char* SexScopeName(SexScope scope) {
    switch (scope) {
        case SexScope::Off: return "Off";
        case SexScope::Both: return "Females & Males";
        case SexScope::FemalesOnly: return "Females Only";
        case SexScope::MalesOnly: return "Males Only";
    }
    return "Females & Males";
}

const char* HeadNormalsModeName(HeadNormalsMode mode) {
    switch (mode) {
        case HeadNormalsMode::LoreBoth: return "Males & Females - Voice-Based";
        case HeadNormalsMode::FemalesYoung_MalesVoice: return "Females Young + Males Voice-Based";
        case HeadNormalsMode::FemalesVoice_MalesYoung: return "Females Voice-Based + Males Young";
        case HeadNormalsMode::AllYoung: return "Males & Females - All Young";
    }
    return "Males & Females - Voice-Based";
}

}  // namespace oskin_rsv
