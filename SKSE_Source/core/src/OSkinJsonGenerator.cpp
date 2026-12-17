#include "oskin_rsv/OSkinJsonGenerator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <numeric>
#include <set>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

namespace oskin_rsv {

namespace {

using ojson = nlohmann::ordered_json;

std::string PathToUtf8(const std::filesystem::path& p) {
    const auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

// ---------------------------------------------------------------------------
// Verified Upstream RSV 3.4.3 Classes, Voices & TESNPC Base FormIDs
// ---------------------------------------------------------------------------

const std::vector<std::string> kClassesMuscular = {
    "EncClassAlikrMelee", "EncClassBanditMelee", "CombatBarbarian",
    "TrainerHeavyArmorExpert", "TrainerHeavyArmorMaster", "GuardOrc1H", "GuardOrc2H",
    "CombatWarrior1H", "CombatWarrior2H", "TrainerOneHandedExpert",
    "TrainerTwoHandedMaster", "TrainerTwoHandedExpert", "TrainerOneHandedMaster",
    "TrainerOneHandedJourneyman",
};

const std::vector<std::string> kClassesFit = {
    "CombatAssassin", "TrainerLightArmorMaster", "EncClassAlikrMissile",
    "EncClassBanditMissile", "VendorFletcher", "CombatRanger", "CombatRogue",
    "CombatScout", "TrainerSneakExpert", "CombatThief", "TrainerMarksmanExpert",
    "TrainerPickpocketExpert", "TrainerPickpocketMaster", "TrainerSneakMaster",
    "TrainerSpeechcraftMaster", "TrainerLockpickMaster", "TrainerMarksmanMaster",
    "TrainerMarksmanJourneyman", "TrainerLockpickExpert", "TrainerSneakJourneyman",
    "CombatNightingale",
};

const std::vector<std::string> kClassesSmooth = {
    "Bard", "BYOHHousecarlHjaalmarchClass", "Citizen", "EncClassAlikrWizard",
    "EncClassBanditWizard", "CombatMageConjurer", "CombatMageNecro",
    "TrainerConjurationMaster", "TrainerConjurationExpert", "CombatMageDestruction",
    "TrainerDestructionExpert", "CombatMageElemental", "TrainerAlterationExpert",
    "Priest", "TrainerRestorationJourneyman", "TrainerConjurationJourneyman",
    "TrainerRestorationMaster", "TrainerEnchantingMaster", "CombatSorcerer",
    "TrainerAlchemyJourneyman", "TrainerAlchemyMaster", "TrainerAlchemyExpert",
    "TrainerIllusionMaster", "TrainerIllusionExpert", "TrainerDestructionJourneyman",
    "TrainerDestructionMaster", "VendorSpells", "TrainerAlterationMaster",
    "TrainerEnchantingExpert", "CombatSpellsword", "EncClassThalmorWizard",
    "VendorApothecary", "VendorFood", "VendorPawnbroker", "VendorTailor",
};

const std::vector<std::string> kClassesFantasyMage = {
    "EncClassBanditWizard", "CombatMageConjurer", "CombatMageNecro",
    "TrainerConjurationMaster", "TrainerConjurationExpert", "CombatMageDestruction",
    "TrainerDestructionExpert", "CombatMageElemental", "TrainerAlterationExpert",
    "Priest", "TrainerRestorationJourneyman", "TrainerConjurationJourneyman",
    "TrainerRestorationMaster", "TrainerEnchantingMaster", "CombatSorcerer",
    "TrainerIllusionMaster", "TrainerIllusionExpert", "TrainerDestructionJourneyman",
    "TrainerDestructionMaster", "VendorSpells", "TrainerAlterationMaster",
    "TrainerEnchantingExpert", "CombatSpellsword", "EncClassThalmorWizard",
};

const std::vector<std::string> kClassesFantasyBosmer = {
    "CombatAssassin", "TrainerAlchemyMaster", "TrainerLightArmorMaster",
    "EncClassBanditMissile", "VendorFletcher", "CombatRanger", "CombatRogue",
    "CombatScout", "TrainerSneakExpert", "CombatThief", "TrainerMarksmanExpert",
    "TrainerPickpocketExpert", "TrainerPickpocketMaster", "TrainerSneakMaster",
    "TrainerSpeechcraftMaster", "TrainerLockpickMaster", "TrainerMarksmanMaster",
    "TrainerMarksmanJourneyman", "TrainerLockpickExpert", "TrainerSneakJourneyman",
    "CombatNightingale",
};

const std::vector<std::string> kClassesFantasyOrc = {
    "EncClassBanditMelee", "CombatBarbarian", "TrainerHeavyArmorMaster",
    "GuardOrc1H", "GuardOrc2H", "CombatWarrior1H", "CombatWarrior2H",
    "TrainerOneHandedExpert", "TrainerTwoHandedMaster", "TrainerTwoHandedExpert",
    "TrainerOneHandedMaster", "TrainerOneHandedJourneyman",
};

const std::vector<std::string> kVoicesElderGrumpy = {"FemaleOldGrumpy", "MaleOldGrumpy"};
const std::vector<std::string> kVoicesElderKindly = {"FemaleOldKindly", "MaleOldKindly"};
const std::vector<std::string> kVoicesElderAll = {"FemaleOldGrumpy", "MaleOldGrumpy", "FemaleOldKindly", "MaleOldKindly"};
const std::vector<std::string> kVoicesYoungEager = {"FemaleYoungEager", "MaleYoungEager"};
const std::vector<std::string> kVoicesCleanTeeth = {
    "FemaleCommander", "FemaleElfHaughty", "FemaleEvenToned", "FemaleSultry",
    "MaleCommander", "MaleElfHaughty", "MaleEvenToned",
};
const std::vector<std::string> kVoicesMaleYoung = {
    "MaleYoungEager", "MaleEvenToned",
    "MaleUniqueHadvar", "MaleUniqueDBSpectralLachance",
};
const std::vector<std::string> kVoicesMaleMature = {
    "MaleBandit", "MaleBrute", "MaleCommander", "MaleCommoner", "MaleCommonerAccented",
    "MaleCondescending", "MaleCoward", "MaleDarkElf", "MaleDrunk", "MaleElfHaughty",
    "MaleEvenTonedAccented", "MaleGuard", "MaleNord", "MaleNordCommander", "MaleOrc",
    "MaleSlyCynical", "MaleSoldier", "MaleUniqueGhost", "MaleWarlock",
    // Unique-voiced mature men (active even when Protect Custom Overhauls is ON)
    "MaleUniqueAmaundMotierre", "MaleUniqueAncano", "MaleUniqueBrynjolf", "MaleUniqueCicero",
    "MaleUniqueDelvinMallory", "MaleUniqueEmperor", "SPECIALMaleUniqueFelldir", "MaleUniqueGallus",
    "MaleUniqueGalmar", "MaleUniqueTullius", "MaleUniqueKodlakWhitemane", "MaleUniqueMercerFrey",
    "MaleUniqueNazir", "MaleUniqueSheogorath", "MaleUniqueGhostSvaknir", "SPECIALMaleUniqueTsun",
    "MaleUniqueUlfric", "DLC1MaleUniqueDexion", "DLC1MaleUniqueFlorentius", "DLC1MaleUniqueGaran",
    "DLC1MaleUniqueGunmar", "DLC1MaleUniqueIsran", "DLC1MaleUniqueJiub", "DLC1MaleUniqueHarkon",
    "DLC2MaleUniqueAdril", "DLC2MaleUniqueModyn", "DLC2MaleUniqueLleril", "DLC2MaleUniqueNeloth",
};
const std::vector<std::string> kVoicesFemaleYoung = {
    "FemaleYoungEager", "FemaleSultry",
    "FemaleUniqueNocturnal", "FemaleUniqueVex", "DLC2FemaleUniqueFrea",
};
const std::vector<std::string> kVoicesFemaleMature = {
    "FemaleCommander", "FemaleCommoner", "FemaleCondescending", "FemaleCoward",
    "FemaleDarkElf", "FemaleElfHaughty", "FemaleEvenToned", "FemaleNord",
    "FemaleOrc", "FemaleShrill",
    // Unique-voiced mature women (active even when Protect Custom Overhauls is ON)
    "FemaleUniqueAstrid", "FemaleUniqueDelphine", "FemaleUniqueElenwen",
    "SPECIALFemaleUniqueGormlaith", "FemaleUniqueKarliah", "FemaleUniqueMaven",
    "FemaleUniqueMirabelleErvine", "DLC1LD_FemaleNordUniqueKatria",
};

ojson MakeNpcRichGoldTeeth() {
    // Maven Black-Briar is matched via FemaleUniqueMaven voiceType in Rule 24a.
    return ojson{{"Skyrim.esm", {"013BBF"}}};  // Nazeem
}

// Non-unique-voiced hidden mortal-race vampires (Serana, Valerica, and Harkon are
// matched natively via voiceType + DLC1VampireFaction so OSkin's ownTexturesGetSkins
// protects them automatically if custom-skinned while still applying RSV if vanilla).
ojson MakeNpcHiddenMortalVampires() {
    return ojson{
        {"Skyrim.esm", {"0135E6", "01367B", "01367C", "0132AA", "0274A0"}},
    };
}

ojson MakeNpcNamedVampiresForRace(const std::string& label, bool female) {
    if (label == "Nord") {
        if (female) {
            return ojson{{"Skyrim.esm", {"0135E6", "01367C"}}};  // Alva, Hert
        }
        return ojson{{"Skyrim.esm", {"01367B"}}};  // Hern
    }
    if (label == "Breton" && female) {
        return ojson{{"Skyrim.esm", {"0132AA"}}};  // Sybille Stentor
    }
    if (label == "Redguard" && female) {
        return ojson{{"Skyrim.esm", {"0274A0"}}};  // Laelette
    }
    return ojson{};
}

ojson MakeNpcVampireBossesM() {
    // Generic Master Vampires + named dungeon bosses with generic voice types (Vighar, Movarth).
    // Harkon's 4 forms are matched via DLC1MaleUniqueHarkon voiceType in Rule 15c.
    return ojson{
        {"Skyrim.esm", {
            "03383E", "03383F", "033851", "033852", "046283",
            "05B830",  // Vighar (dunBloodletThroneVampireBoss)
            "08BB91",  // Movarth Piquine (dunMovarthVampireBoss)
        }},
        {"Dawnguard.esm", {
            "00282A", "00282B", "002831", "002832", "002833", "002834", "002835",
            "006343", "00996C", "00F4FF", "014C7C",
        }},
    };
}

ojson MakeNpcVampireBossesF() {
    return ojson{
        {"Skyrim.esm", {
            "033883", "033884", "033885", "033886", "033887",
            "033888", "033929", "03392D", "03392E", "03392F",
        }},
        {"Dawnguard.esm", {
            "00282C", "00282D", "00282E", "00282F", "002830",
            "017F8A", "017F8B", "017F8C", "017F8D", "017F8E",
            "017F8F", "017F90", "017F91", "017F92",
        }},
    };
}

// Non-unique-voiced female head-age overrides (unique-voiced women such as Nocturnal, Vex,
// Frea, Astrid, Delphine, Elenwen, Gormlaith, Karliah, Maven, Mirabelle, and Katria are
// matched via voiceType in Rules 60c/60d).
ojson MakeNpcHeadFemaleYoung() {
    return ojson{
        {"Skyrim.esm", {
            "019959", "048C2F", "037E04", "013297", "047CAD",
            "01A6D7", "01361F", "013476", "0132AB", "0133BC", "01327A",
        }},
        {"Dawnguard.esm", {"003363"}},
        {"Dragonborn.esm", {"018FA9"}},
    };
}

ojson MakeNpcHeadFemaleOld() {
    return ojson{
        {"Skyrim.esm", {"01335F", "013267"}},
        {"Dragonborn.esm", {"018FBD"}},
    };
}

// Removes ONLY specific NPCs detected as having actual custom-skin overhauls / active
// SkyPatcher visual overrides / SPID RSVignore when protectCustomOverhauls is enabled.
ojson FilterNpcFormMap(
    const ojson& rawMap,
    const std::set<std::string>& customOverhauledNpcs,
    bool protectEnabled) {
    if (!protectEnabled || customOverhauledNpcs.empty()) {
        return rawMap;
    }
    ojson filtered = ojson::object();
    for (const auto& [plugin, idList] : rawMap.items()) {
        ojson kept = ojson::array();
        for (const auto& idVal : idList) {
            if (!idVal.is_string()) continue;
            const std::string fid = idVal.get<std::string>();
            if (!customOverhauledNpcs.contains(MakeNpcKey(plugin, fid))) {
                kept.push_back(fid);
            }
        }
        if (!kept.empty()) {
            filtered[plugin] = std::move(kept);
        }
    }
    return filtered;
}

struct RaceDef {
    const char* label;
    const char* mortalRace;
    const char* vampRace;
    bool isMer;
    int subIndex;  // 0..3 into akaviri[] or fantasyMer[]
};

constexpr std::array<RaceDef, 8> kRaceDefs = {{
    {"Breton",   "BretonRace",   "BretonRaceVampire",   false, 0},
    {"Imperial", "ImperialRace", "ImperialRaceVampire", false, 1},
    {"Nord",     "NordRace",     "NordRaceVampire",     false, 2},
    {"Redguard", "RedguardRace", "RedguardRaceVampire", false, 3},
    {"Altmer",   "HighElfRace",  "HighElfRaceVampire",  true,  0},
    {"Dunmer",   "DarkElfRace",  "DarkElfRaceVampire",  true,  1},
    {"Bosmer",   "WoodElfRace",  "WoodElfRaceVampire",  true,  2},
    {"Orsimer",  "OrcRace",      "OrcRaceVampire",      true,  3},
}};

constexpr std::array<const char*, 9> kFantasyHiddenF = {
    "femalebodyfantasy_1.dds", "femalebodyfantasy_1_msn.dds", "femalebodyfantasy_1_s.dds",
    "femalehandsfantasy_1.dds", "femalehandsfantasy_1_msn.dds", "femalehandsfantasy_1_s.dds",
    "femaleheadfantasy.dds", "femaleheadfantasy_msn.dds", "femaleheadfantasy_s.dds",
};
constexpr std::array<const char*, 9> kFantasyPlainF = {
    "femalebody_1.dds", "femalebody_1_msn.dds", "femalebody_1_s.dds",
    "femalehands_1.dds", "femalehands_1_msn.dds", "femalehands_1_s.dds",
    "femalehead.dds", "femalehead_msn.dds", "femalehead_s.dds",
};
constexpr std::array<const char*, 9> kFantasyHiddenM = {
    "malebodyfantasy_1.dds", "malebodyfantasy_1_msn.dds", "malebodyfantasy_1_s.dds",
    "malehandsfantasy_1.dds", "malehandsfantasy_1_msn.dds", "malehandsfantasy_1_s.dds",
    "maleheadfantasy.dds", "maleheadfantasy_msn.dds", "maleheadfantasy_s.dds",
};
constexpr std::array<const char*, 9> kFantasyPlainM = {
    "malebody_1.dds", "malebody_1_msn.dds", "malebody_1_s.dds",
    "malehands_1.dds", "malehands_1_msn.dds", "malehands_1_s.dds",
    "malehead.dds", "malehead_msn.dds", "malehead_s.dds",
};

// Non-body/hands-normal files hidden on BnP-derived muscle normal packs so they
// strictly provide femalebody_1_msn.dds + femalehands_1_msn.dds (or male equivalents)
// without ever leaking racial head normals, diffuse, or specular maps.
constexpr std::array<const char*, 11> kMuscleBaseHiddenF = {
    "femalebody_1.dds", "femalebody_1_s.dds",
    "femalehands_1.dds", "femalehands_1_s.dds",
    "femalehead.dds", "femalehead_msn.dds", "femalehead_s.dds",
    "femaleheaddetail_age40.dds", "femaleheaddetail_age50.dds",
    "femaleheaddetail_frekles.dds", "femaleheaddetail_rough.dds",
};
constexpr std::array<const char*, 3> kMuscleVampHeadHiddenF = {
    "femaleheadvampire.dds", "femaleheadvampire_msn.dds", "femaleheadvampire_s.dds",
};
constexpr std::array<const char*, 12> kMuscleBaseHiddenM = {
    "malebody_1.dds", "malebody_1_s.dds",
    "malehands_1.dds", "malehands_1_s.dds",
    "malehead.dds", "malehead_msn.dds", "malehead_s.dds",
    "maleheaddetail_age40.dds", "maleheaddetail_age40rough.dds",
    "maleheaddetail_age50.dds", "maleheaddetail_rough01.dds", "maleheaddetail_rough02.dds",
};
constexpr std::array<const char*, 3> kMuscleVampHeadHiddenM = {
    "maleheadvampire.dds", "maleheadvampire_msn.dds", "maleheadvampire_s.dds",
};

ojson MakeBodyNormalOnlyKeys(bool female, bool isMer, bool isOrc, bool hasVampHead) {
    ojson keys = ojson::object();
    if (female) {
        for (const char* fn : kMuscleBaseHiddenF) keys[fn] = "";
        if (hasVampHead) {
            for (const char* fn : kMuscleVampHeadHiddenF) keys[fn] = "";
        }
        if (isMer) {
            for (const char* fn : kFantasyHiddenF) keys[fn] = "";
        }
        if (isOrc) keys["femaleheadorc_msn.dds"] = "";
    } else {
        for (const char* fn : kMuscleBaseHiddenM) keys[fn] = "";
        if (hasVampHead) {
            for (const char* fn : kMuscleVampHeadHiddenM) keys[fn] = "";
        }
        if (isMer) {
            for (const char* fn : kFantasyHiddenM) keys[fn] = "";
        }
        if (isOrc) keys["maleheadorc_msn.dds"] = "";
    }
    return keys;
}

std::pair<int, int> WeightBandBounds(std::size_t idx, std::size_t count) {
    const int lo = static_cast<int>((idx * 100) / count);
    const int hi = (idx + 1 == count) ? 100 : static_cast<int>(((idx + 1) * 100) / count);
    return {lo, hi};
}

bool AllowSex(SexScope scope, bool female) {
    if (scope == SexScope::Off) return false;
    if (scope == SexScope::Both) return true;
    return female ? (scope == SexScope::FemalesOnly) : (scope == SexScope::MalesOnly);
}

// Computes exact reduced integer weights (100 - p) : p via gcd.
// In-game sliders step by 5% (<= 20 tickets); hand-edited config.json supports exact 1% steps.
std::pair<int, int> QuantizePair(int pct) {
    const int p = std::clamp(pct, 0, 100);
    if (p == 0) return {1, 0};
    if (p == 100) return {0, 1};
    const int g = std::gcd(100 - p, p);
    return {(100 - p) / g, p / g};
}

std::vector<std::string> BuildWeightedPool(
    ojson& mixes,
    std::set<std::string>& hidden,
    const std::string& tag,
    const std::vector<std::pair<std::vector<std::string>, int>>& entries) {
    std::vector<std::pair<std::vector<std::string>, int>> active;
    for (const auto& [skins, w] : entries) {
        if (!skins.empty() && w > 0) active.push_back({skins, w});
    }
    if (active.empty()) return {};
    if (active.size() == 1) return active[0].first;

    int g = active[0].second;
    for (std::size_t i = 1; i < active.size(); ++i) {
        g = std::gcd(g, active[i].second);
    }
    if (g < 1) g = 1;

    std::vector<std::string> pool;
    for (const auto& [skins, w] : active) {
        const int tickets = w / g;
        for (const auto& s : skins) {
            pool.push_back(s);
            for (int idx = 2; idx <= tickets; ++idx) {
                const std::string alias = "~w_" + tag + "_" + s + "_" + std::to_string(idx);
                if (mixes.contains(s)) {
                    mixes[alias] = mixes[s];
                } else {
                    mixes[alias] = ojson{{"base", s}};
                }
                hidden.insert(alias);
                pool.push_back(alias);
            }
        }
    }
    return pool;
}

bool WriteIfChanged(const std::filesystem::path& path, const std::string& content, bool& outChanged, std::string* outError) {
    outChanged = false;
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }

    if (std::filesystem::exists(path, ec)) {
        std::ifstream ifs(path, std::ios::binary);
        if (ifs.is_open()) {
            std::string existing((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
            if (existing == content) {
                return true;
            }
        }
    }

    // Direct truncation overwrite keeps edits in-place inside the mod folder under MO2 USVFS.
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        if (outError) *outError = "Failed to open file for writing: " + PathToUtf8(path);
        return false;
    }
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!ofs.good()) {
        if (outError) *outError = "Write error on: " + PathToUtf8(path);
        return false;
    }
    outChanged = true;
    return true;
}

}  // namespace

GeneratedBundle GenerateOSkinBundle(
    const DiscoveredAssets& assets,
    const UserConfig& config) {
    GeneratedBundle bundle;
    ojson packs = ojson::object();
    ojson mixes = ojson::object();
    ojson rules = ojson::object();
    std::set<std::string> hidden;
    std::set<std::string> registeredPacks;

    // Hide raw auto-converted mega-packs (never hides non-BnP user packs!)
    for (const auto& rawPack : assets.rawAutoConvertPacks) {
        hidden.insert(rawPack);
    }

    const bool useF = AllowSex(config.npcSexScope, true);
    const bool useM = AllowSex(config.npcSexScope, false);

    auto registerPack = [&](const std::string& name,
                            const std::vector<std::string>& folders,
                            const std::string& keyFolder,
                            const std::string& variant,
                            const ojson& keys,
                            bool hideInMenu) -> bool {
        std::vector<std::string> valid;
        for (const auto& f : folders) {
            if (!f.empty()) valid.push_back(f);
        }
        if (valid.empty()) return false;

        ojson entry = ojson::object();
        if (valid.size() == 1) {
            entry["folder"] = valid[0];
        } else {
            entry["folder"] = valid;
        }
        if (!keyFolder.empty()) entry["keyFolder"] = keyFolder;
        if (!variant.empty()) entry["variant"] = variant;
        if (!keys.empty()) entry["keys"] = keys;

        packs[name] = std::move(entry);
        registeredPacks.insert(name);
        if (hideInMenu) {
            hidden.insert(name);
        } else {
            ++bundle.stats.visiblePacks;
        }
        return true;
    };

    auto hasPack = [&](const std::string& name) -> bool {
        return registeredPacks.contains(name);
    };

    // -----------------------------------------------------------------------
    // 1. Register Racial Base & Fantasy Mer Packs
    // -----------------------------------------------------------------------
    for (const auto& r : kRaceDefs) {
        const std::string label = r.label;
        if (useF) {
            if (auto it = assets.femaleRaceDirs.find(label); it != assets.femaleRaceDirs.end()) {
                ojson fk = ojson::object();
                if (r.isMer) {
                    for (const char* fn : kFantasyHiddenF) fk[fn] = "";
                }
                if (label == "Orsimer") {
                    fk["femaleheadorc_msn.dds"] = "femaleorc\\femaleheadorc_msn.dds";
                }
                std::vector<std::string> folders{it->second, assets.femaleSharedDir};
                registerPack("RSV " + label + " (F)", folders, "female", "", fk, false);

                if (r.isMer && assets.femaleHasFantasy.contains(label)) {
                    ojson ffk = ojson::object();
                    for (const char* fn : kFantasyPlainF) ffk[fn] = "";
                    if (label == "Orsimer") {
                        ffk["femaleheadorc_msn.dds"] = "";
                        ffk["femaleheadfantasy_msn.dds"] = "femaleorc\\femaleheadorc_msn.dds";
                    }
                    registerPack("RSV " + label + " Fantasy (F)", {it->second, assets.femaleSharedDir}, "female", "fantasy", ffk, false);
                }
            }
        }
        if (useM) {
            if (auto it = assets.maleRaceDirs.find(label); it != assets.maleRaceDirs.end()) {
                ojson mk = ojson::object();
                if (r.isMer) {
                    for (const char* fn : kFantasyHiddenM) mk[fn] = "";
                }
                if (label == "Orsimer") {
                    mk["maleheadorc_msn.dds"] = "orcmale\\maleheadorc_msn.dds";
                }
                std::vector<std::string> folders{it->second, assets.maleSharedDir};
                registerPack("RSV " + label + " (M)", folders, "male", "", mk, false);

                if (r.isMer && assets.maleHasFantasy.contains(label)) {
                    ojson fmk = ojson::object();
                    for (const char* fn : kFantasyPlainM) fmk[fn] = "";
                    if (label == "Orsimer") {
                        fmk["maleheadorc_msn.dds"] = "";
                        fmk["maleheadfantasy_msn.dds"] = "orcmale\\maleheadorc_msn.dds";
                    }
                    registerPack("RSV " + label + " Fantasy (M)", {it->second, assets.maleSharedDir}, "male", "fantasy", fmk, false);
                }
            }
        }
    }

    // -----------------------------------------------------------------------
    // 2. Register Special Humanoid Packs & Optional Snow Elf Female
    // -----------------------------------------------------------------------
    if (useF) {
        for (const auto& [spLabel, dir] : assets.femaleSpecialDirs) {
            const bool hide = (spLabel == "Vampire Body");
            ojson spKeys = ojson::object();
            if (spLabel == "Vampire Beast") {
                // VampireBeastFemale only ships FemaleHeadVampire*.dds; map to standard femalehead*.dds
                // so mortal-mesh heads (e.g. Serana/overhauls/player) AND vampire heads both match with zero neck seam.
                spKeys["femaleheadvampire.dds"] = "female\\femalehead.dds";
                spKeys["femaleheadvampire_msn.dds"] = "female\\femalehead_msn.dds";
                spKeys["femaleheadvampire_s.dds"] = "female\\femalehead_s.dds";
            } else if (spLabel == "Afflicted") {
                spKeys["femalebodyafflicted.dds"] = "female\\femalebody_1.dds";
                spKeys["femalebodyafflicted_msn.dds"] = "female\\femalebody_1_msn.dds";
                spKeys["femalebodyafflicted_s.dds"] = "female\\femalebody_1_s.dds";
                spKeys["femalehandsafflicted.dds"] = "female\\femalehands_1.dds";
                spKeys["femalehandsafflicted_msn.dds"] = "female\\femalehands_1_msn.dds";
                spKeys["femalehandsafflicted_s.dds"] = "female\\femalehands_1_s.dds";
                spKeys["femaleheadafflicted.dds"] = "female\\femalehead.dds";
                spKeys["femaleheadafflicted_msn.dds"] = "female\\femalehead_msn.dds";
                spKeys["femaleheadafflicted_s.dds"] = "female\\femalehead_s.dds";
            }
            registerPack("RSV " + spLabel + " (F)", {dir, assets.femaleSharedDir}, "female", "", spKeys, hide);
        }
        if (!assets.snowElfFemaleDir.empty()) {
            registerPack("RSV Snow Elf (F)", {assets.snowElfFemaleDir, assets.femaleSharedDir}, "female", "", ojson::object(), false);
        }
    }
    if (useM) {
        for (const auto& [spLabel, dir] : assets.maleSpecialDirs) {
            const bool hide = (spLabel == "Vampire Body");
            ojson spKeys = ojson::object();
            if (spLabel == "Vampire Beast") {
                // VampireBeastMale only ships maleheadvampire*.dds; map to standard malehead*.dds
                // so Lord Harkon (MaleHeadNord), mortal-mesh vampires, and vampire heads all match cleanly.
                spKeys["maleheadvampire.dds"] = "male\\malehead.dds";
                spKeys["maleheadvampire_msn.dds"] = "male\\malehead_msn.dds";
                spKeys["maleheadvampire_s.dds"] = "male\\malehead_s.dds";
            } else if (spLabel == "Afflicted") {
                spKeys["malebodyafflicted.dds"] = "male\\malebody_1.dds";
                spKeys["malebodyafflicted_msn.dds"] = "male\\malebody_1_msn.dds";
                spKeys["malebodyafflicted_s.dds"] = "male\\malebody_1_s.dds";
                spKeys["malehandsafflicted.dds"] = "male\\malehands_1.dds";
                spKeys["malehandsafflicted_msn.dds"] = "male\\malehands_1_msn.dds";
                spKeys["malehandsafflicted_s.dds"] = "male\\malehands_1_s.dds";
                spKeys["maleheadafflicted.dds"] = "male\\malehead.dds";
                spKeys["maleheadafflicted_msn.dds"] = "male\\malehead_msn.dds";
                spKeys["maleheadafflicted_s.dds"] = "male\\malehead_s.dds";
            }
            registerPack("RSV " + spLabel + " (M)", {dir, assets.maleSharedDir}, "male", "", spKeys, hide);
        }
    }

    // -----------------------------------------------------------------------
    // 3. Register Built-In BnP Body-Normal-Only Muscle Packs (Hidden)
    // Derived directly from BnP - RSV Patch's installed race folders (exact
    // official BnP muscle progression — zero legacy RSV mod required).
    // -----------------------------------------------------------------------
    std::unordered_map<std::string, std::string> musclePackSourceLabel;
    auto registerBnpMuscle = [&](const std::string& packName,
                                 bool female,
                                 const std::string& dir,
                                 const std::string& sourceLabel,
                                 bool isMer,
                                 bool isOrc,
                                 bool hasVampHead = true) {
        if (dir.empty()) return;
        const std::string keyFolder = female ? "female" : "male";
        if (registerPack(packName, {dir}, keyFolder, "", MakeBodyNormalOnlyKeys(female, isMer, isOrc, hasVampHead), true)) {
            musclePackSourceLabel[packName] = sourceLabel;
        }
    };

    auto findDir = [](const std::map<std::string, std::string>& m, const std::string& key) -> std::string {
        if (auto it = m.find(key); it != m.end()) return it->second;
        return {};
    };

    if (useF) {
        registerBnpMuscle("RSV Muscle - Skinny (F)", true, findDir(assets.femaleRaceDirs, "Bosmer"), "Bosmer", true, false);
        if (auto asian = findDir(assets.femaleSpecialDirs, "Asian"); !asian.empty()) {
            registerBnpMuscle("RSV Muscle - Smooth (F)", true, asian, "Asian", false, false);
        } else if (auto breton = findDir(assets.femaleRaceDirs, "Breton"); !breton.empty()) {
            registerBnpMuscle("RSV Muscle - Smooth (F)", true, breton, "Breton", false, false);
        }
        registerBnpMuscle("RSV Muscle - Soft (F)", true, findDir(assets.femaleRaceDirs, "Breton"), "Breton", false, false);
        registerBnpMuscle("RSV Muscle - Fit 1 (F)", true, findDir(assets.femaleRaceDirs, "Dunmer"), "Dunmer", true, false);
        registerBnpMuscle("RSV Muscle - Fit 2 (F)", true, findDir(assets.femaleRaceDirs, "Altmer"), "Altmer", true, false);
        registerBnpMuscle("RSV Muscle - Fit 3 (F)", true, findDir(assets.femaleRaceDirs, "Imperial"), "Imperial", false, false);
        registerBnpMuscle("RSV Muscle - Full 1 (F)", true, findDir(assets.femaleRaceDirs, "Redguard"), "Redguard", false, false);
        registerBnpMuscle("RSV Muscle - Full 2 (F)", true, findDir(assets.femaleRaceDirs, "Nord"), "Nord", false, false);
        registerBnpMuscle("RSV Muscle - Full 3 (F)", true, findDir(assets.femaleRaceDirs, "Orsimer"), "Orsimer", true, true);
    }
    if (useM) {
        if (auto asian = findDir(assets.maleSpecialDirs, "Asian"); !asian.empty()) {
            registerBnpMuscle("RSV Muscle - Smooth (M)", false, asian, "Asian", false, false);
        } else if (auto bosmer = findDir(assets.maleRaceDirs, "Bosmer"); !bosmer.empty()) {
            registerBnpMuscle("RSV Muscle - Smooth (M)", false, bosmer, "Bosmer", true, false);
        }
        registerBnpMuscle("RSV Muscle - Fit 1 (M)", false, findDir(assets.maleRaceDirs, "Dunmer"), "Dunmer", true, false);
        registerBnpMuscle("RSV Muscle - Fit 2 (M)", false, findDir(assets.maleRaceDirs, "Breton"), "Breton", false, false);
        registerBnpMuscle("RSV Muscle - Fit 3 (M)", false, findDir(assets.maleRaceDirs, "Imperial"), "Imperial", false, false);
        registerBnpMuscle("RSV Muscle - Fit 4 (M)", false, findDir(assets.maleSpecialDirs, "Snow Elf"), "Snow Elf", false, false, false);
        registerBnpMuscle("RSV Muscle - Full 1 (M)", false, findDir(assets.maleRaceDirs, "Redguard"), "Redguard", false, false);
        registerBnpMuscle("RSV Muscle - Full 2 (M)", false, findDir(assets.maleRaceDirs, "Nord"), "Nord", false, false);
        registerBnpMuscle("RSV Muscle - Full 3 (M)", false, findDir(assets.maleRaceDirs, "Orsimer"), "Orsimer", true, true);
    }

    // -----------------------------------------------------------------------
    // 4. Register Per-Sex Head Age Normal Packs (Hidden)
    // -----------------------------------------------------------------------
    if (useF) {
        ojson fkAge = ojson::object();
        fkAge["nordfemale\\femalehead_msn.dds"] = "female\\femalehead_msn.dds";
        fkAge["nordfemale\\femaleheadvampire_msn.dds"] = "female\\femaleheadvampire_msn.dds";
        fkAge["femaleorc\\femalehead_msn.dds"] = "femaleorc\\femaleheadorc_msn.dds";
        for (const char* sub : {"darkelffemale", "femaleorc", "highelffemale", "woodelffemale"}) {
            fkAge[std::string(sub) + "\\femaleheadfantasy_msn.dds"] = "";
        }
        if (!assets.femaleHeadYoungDir.empty()) {
            registerPack("RSV Head Age - Young (F)", {assets.femaleHeadYoungDir}, "", "", fkAge, true);
        }
        if (!assets.femaleHeadOldDir.empty()) {
            registerPack("RSV Head Age - Old (F)", {assets.femaleHeadOldDir}, "", "", fkAge, true);
        }
    }
    if (useM) {
        ojson mkAge = ojson::object();
        mkAge["nordmale\\malehead_msn.dds"] = "male\\malehead_msn.dds";
        mkAge["nordmale\\maleheadvampire_msn.dds"] = "male\\maleheadvampire_msn.dds";
        for (const char* sub : {"darkelfmale", "highelfmale", "orcmale", "woodelfmale"}) {
            mkAge[std::string(sub) + "\\maleheadfantasy_msn.dds"] = "";
        }
        if (!assets.maleHeadYoungDir.empty()) {
            registerPack("RSV Head Age - Young (M)", {assets.maleHeadYoungDir}, "", "", mkAge, true);
        }
        if (!assets.maleHeadOldDir.empty()) {
            registerPack("RSV Head Age - Old (M)", {assets.maleHeadOldDir}, "", "", mkAge, true);
        }
    }

    // -----------------------------------------------------------------------
    // 5. Register Teeth Packs (Hidden)
    // Registered whenever present on disk so toggling teethScope or individual
    // teeth checkboxes in-game hot-reloads live via OSkin's "Reload config"
    // without needing a game restart.
    // -----------------------------------------------------------------------
    for (const auto& [label, dir] : assets.teethDirs) {
        registerPack("RSV Teeth - " + label, {dir}, "mouth", "", ojson::object(), true);
    }

    // Helper: pick existing female/male pack names for a sex filter
    auto collectExisting = [&](const std::string& fName, const std::string& mName, bool allowF, bool allowM) {
        std::vector<std::string> res;
        if (allowF && hasPack(fName)) res.push_back(fName);
        if (allowM && hasPack(mName)) res.push_back(mName);
        return res;
    };

    // -----------------------------------------------------------------------
    // SECTION 0: Excluded Races — Children & Babette (05)
    // Replicates RSVMainRaces_DISTR.ini (BretonRaceChildVampire -> RSVignore)
    // and RSVBnPteeth_DISTR.ini (-C exclude children) across ALL skin parts.
    // Skipped if zero BnP RSV / Teeth packs exist on disk so uninstalled setups reset cleanly to {}.
    // -----------------------------------------------------------------------
    if (!registeredPacks.empty()) {
        rules["05 Excluded Races - Children & Babette"] = ojson{
            {"race", {
                "BretonRaceChildVampire",
                "BretonRaceChild",
                "ImperialRaceChild",
                "NordRaceChild",
                "RedguardRaceChild",
            }},
            {"gameSkin", true},
        };
    }

    // -----------------------------------------------------------------------
    // SECTION A: Special Full-Skin Races (10..15)
    // Unique-voiced NPCs (Gelebor, Vyrthur, Harkon) use voiceType so OSkin's
    // native ownTexturesGetSkins check auto-protects ONLY custom-skinned ones.
    // Non-unique-voiced npcFormID lists are filtered per-NPC against detected
    // custom-skin FaceGen NIFs / SkyPatcher / RSVignore (zero blanket dropping).
    // -----------------------------------------------------------------------
    auto filterNpcs = [&](const ojson& rawMap) -> ojson {
        return FilterNpcFormMap(rawMap, assets.customOverhauledNpcs, config.protectCustomOverhauls);
    };

    if (auto elders = collectExisting("RSV Elder (F)", "RSV Elder (M)", useF, useM); !elders.empty()) {
        ojson r = ojson::object();
        if (useF && !useM) r["sex"] = "female";
        else if (useM && !useF) r["sex"] = "male";
        r["race"] = {"ElderRace", "ElderRaceVampire"};
        r["skins"] = elders;
        rules["10a Elders (ElderRace)"] = std::move(r);

        if (config.includeEldersOldVoices) {
            ojson r2 = ojson::object();
            if (useF && !useM) r2["sex"] = "female";
            else if (useM && !useF) r2["sex"] = "male";
            r2["voiceType"] = kVoicesElderAll;
            r2["skins"] = elders;
            rules["10b Elders (Old Voice Types)"] = std::move(r2);
        }
    }

    if (useM && hasPack("RSV Snow Elf (M)")) {
        rules["11a Snow Elves (Male Race)"] = ojson{
            {"sex", "male"},
            {"race", {"SnowElfRace"}},
            {"skins", {"RSV Snow Elf (M)"}},
        };
        // Vyrthur is NordRaceVampire in Dawnguard.esm; matching unique voiceType applies
        // Snow Elf skin when un-overhauled while honoring ownTexturesGetSkins automatically.
        rules["11b Snow Elves (Gelebor & Vyrthur Voices)"] = ojson{
            {"sex", "male"},
            {"voiceType", {"DLC1MaleUniqueGelebor", "DLC1MaleUniqueVyrthur"}},
            {"skins", {"RSV Snow Elf (M)"}},
        };
    }
    if (useF && hasPack("RSV Snow Elf (F)")) {
        rules["11d Snow Elves (Female Add-On)"] = ojson{
            {"sex", "female"},
            {"race", {"SnowElfRace"}},
            {"skins", {"RSV Snow Elf (F)"}},
        };
    }

    if (auto dremora = collectExisting("RSV Dremora (F)", "RSV Dremora (M)", useF, useM); !dremora.empty()) {
        ojson r = ojson::object();
        if (useF && !useM) r["sex"] = "female";
        else if (useM && !useF) r["sex"] = "male";
        r["race"] = {"DremoraRace", "DLC2DremoraRace"};
        r["skins"] = dremora;
        rules["12 Dremora"] = std::move(r);
    }

    if (auto afflicted = collectExisting("RSV Afflicted (F)", "RSV Afflicted (M)", useF, useM); !afflicted.empty()) {
        ojson r = ojson::object();
        if (useF && !useM) r["sex"] = "female";
        else if (useM && !useF) r["sex"] = "male";
        r["race"] = {"DA13AfflictedRace"};
        r["skins"] = afflicted;
        rules["13 Afflicted (Peryite)"] = std::move(r);
    }

    // Replicates RSVMainRaces_DISTR.ini line 11 (RSVwerebear): locks Solstheim
    // Tribal Werebears to base Nord skin before Fantasy/Class Muscles/Akaviri.
    if (auto werebears = collectExisting("RSV Nord (F)", "RSV Nord (M)", useF, useM); !werebears.empty()) {
        ojson r = ojson::object();
        if (useF && !useM) r["sex"] = "female";
        else if (useM && !useF) r["sex"] = "male";
        r["faction"] = {"DLC2TribalWerebearFaction"};
        r["skins"] = werebears;
        rules["14 Tribal Werebears (Solstheim)"] = std::move(r);
    }

    if (useF && config.vampireBeastFemale.bosses && hasPack("RSV Vampire Beast (F)")) {
        if (auto bossesF = filterNpcs(MakeNpcVampireBossesF()); !bossesF.empty()) {
            rules["15a Vampire Bosses & Master Vampires (F)"] = ojson{
                {"sex", "female"},
                {"npcFormID", std::move(bossesF)},
                {"skins", {"RSV Vampire Beast (F)"}},
            };
        }
    }
    if (useM && config.vampireBeastMale.bosses && hasPack("RSV Vampire Beast (M)")) {
        if (auto bossesM = filterNpcs(MakeNpcVampireBossesM()); !bossesM.empty()) {
            rules["15b Vampire Bosses & Master Vampires (M)"] = ojson{
                {"sex", "male"},
                {"npcFormID", std::move(bossesM)},
                {"skins", {"RSV Vampire Beast (M)"}},
            };
        }
        // Harkon uses his unique voiceType so vanilla Harkon gets Vampire Beast while
        // custom-skin Harkon overhauls stay protected natively by OSkin.
        rules["15c Vampire Bosses (Harkon Voice)"] = ojson{
            {"sex", "male"},
            {"voiceType", {"DLC1MaleUniqueHarkon"}},
            {"skins", {"RSV Vampire Beast (M)"}},
        };
    }

    // -----------------------------------------------------------------------
    // SECTION B: Teeth Variance Rules (20..29)
    // -----------------------------------------------------------------------
    const bool teethF = useF && AllowSex(config.teethScope, true);
    const bool teethM = useM && AllowSex(config.teethScope, false);
    if ((teethF || teethM) && !assets.teethDirs.empty()) {
        auto addTeethRule = [&](const std::string& rname, ojson rule) {
            if (teethF && !teethM) rule["sex"] = "female";
            else if (teethM && !teethF) rule["sex"] = "male";
            rules[rname] = std::move(rule);
        };

        auto isTeethLabelEnabled = [&](std::string_view label) -> bool {
            const auto& t = config.teeth;
            if (label == "White") return t.white;
            if (label == "Yellow") return t.yellow;
            if (label == "Heavy Yellow") return t.heavyYellow;
            if (label == "Crooked") return t.crooked;
            if (label == "Gap") return t.gap;
            if (label == "Missing") return t.missing;
            if (label == "Missing Yellow") return t.missingYellow;
            if (label == "Rotten") return t.rotten;
            if (label == "Toothless") return t.toothless;
            if (label == "Gold") return t.gold;
            if (label == "Heavy Gold") return t.heavyGold;
            if (label == "Bloody") return t.bloody;
            if (label == "Heavy Bloody") return t.heavyBloody;
            if (label == "Sharp") return t.sharp;
            if (label == "Fangs") return t.fangs;
            if (label == "Dremora") return t.dremora;
            return true;
        };

        auto teethPackIfActive = [&](const std::string& label) -> std::string {
            const std::string packName = "RSV Teeth - " + label;
            if (isTeethLabelEnabled(label) && hasPack(packName)) return packName;
            return {};
        };

        auto buildTeethPool = [&](const std::string& tag,
                                  const std::vector<std::pair<const char*, int>>& candidates) -> std::vector<std::string> {
            std::vector<std::pair<std::vector<std::string>, int>> entries;
            for (const auto& [label, weight] : candidates) {
                if (auto p = teethPackIfActive(label); !p.empty() && weight > 0) {
                    entries.push_back({{std::move(p)}, weight});
                }
            }
            return BuildWeightedPool(mixes, hidden, tag, entries);
        };

        addTeethRule("20 Teeth - Orcs & Beast Races Keep Default", ojson{
            {"parts", {"teeth"}},
            {"race", {"OrcRace", "OrcRaceVampire", "ArgonianRace", "ArgonianRaceVampire", "KhajiitRace", "KhajiitRaceVampire"}},
            {"gameSkin", true},
        });

        if (auto dremoraTeeth = buildTeethPool("teeth_dremora", {{"Dremora", 50}, {"Fangs", 50}}); !dremoraTeeth.empty()) {
            addTeethRule("21 Teeth - Dremora", ojson{
                {"parts", {"teeth"}},
                {"race", {"DremoraRace", "DLC2DremoraRace"}},
                {"skins", dremoraTeeth},
            });
        }
        if (auto sharp = teethPackIfActive("Sharp"); !sharp.empty()) {
            addTeethRule("22 Teeth - Bosmer Sharp", ojson{
                {"parts", {"teeth"}},
                {"race", {"WoodElfRace", "WoodElfRaceVampire"}},
                {"skins", {sharp}},
            });
        }
        auto vampTeeth = buildTeethPool("teeth_vamp", {
            {"Heavy Bloody", 20},
            {"Bloody", 35},
            {"White", 45},
        });
        if (vampTeeth.empty()) {
            vampTeeth = buildTeethPool("teeth_vamp_fb", {{"Fangs", 50}, {"Yellow", 50}});
        }
        if (!vampTeeth.empty()) {
            addTeethRule("23a Teeth - Vampires (Keyword)", ojson{{"parts", {"teeth"}}, {"vampire", true}, {"skins", vampTeeth}});
            addTeethRule("23b Teeth - Vampires (Volkihar Faction)", ojson{{"parts", {"teeth"}}, {"faction", {"DLC1VampireFaction"}}, {"skins", vampTeeth}});
            addTeethRule("23c Teeth - Vampires (Named Volkihar Voices)", ojson{
                {"parts", {"teeth"}},
                {"voiceType", {"DLC1SeranaVoice", "DLC1FemaleUniqueValerica", "DLC1MaleUniqueHarkon"}},
                {"skins", vampTeeth},
            });
            if (auto hiddenVamps = filterNpcs(MakeNpcHiddenMortalVampires()); !hiddenVamps.empty()) {
                addTeethRule("23d Teeth - Named Human-Race Vampires", ojson{
                    {"parts", {"teeth"}},
                    {"npcFormID", std::move(hiddenVamps)},
                    {"skins", vampTeeth},
                });
            }
        }
        std::string richGold = teethPackIfActive("Heavy Gold");
        if (richGold.empty()) richGold = teethPackIfActive("Gold");
        if (!richGold.empty()) {
            addTeethRule("24a Teeth - Maven Black-Briar Gold (Voice)", ojson{
                {"parts", {"teeth"}},
                {"voiceType", {"FemaleUniqueMaven"}},
                {"skins", {richGold}},
            });
            if (auto nazeemGold = filterNpcs(MakeNpcRichGoldTeeth()); !nazeemGold.empty()) {
                addTeethRule("24b Teeth - Nazeem Gold", ojson{
                    {"parts", {"teeth"}},
                    {"npcFormID", std::move(nazeemGold)},
                    {"skins", {richGold}},
                });
            }
        }
        if (auto toothless = teethPackIfActive("Toothless"); !toothless.empty()) {
            addTeethRule("25a Teeth - Elderly Grumpy (Toothless)", ojson{{"parts", {"teeth"}}, {"voiceType", kVoicesElderGrumpy}, {"skins", {toothless}}});
        }
        auto decayTeeth = buildTeethPool("teeth_decay", {{"Missing Yellow", 50}, {"Rotten", 50}});
        if (!decayTeeth.empty()) {
            addTeethRule("25b Teeth - Elderly Kindly", ojson{{"parts", {"teeth"}}, {"voiceType", kVoicesElderKindly}, {"skins", decayTeeth}});
            addTeethRule("26a Teeth - Beggars", ojson{{"parts", {"teeth"}}, {"faction", {"FavorJobsBeggarsFaction"}}, {"skins", decayTeeth}});
        } else if (auto beggarFallback = teethPackIfActive("Heavy Yellow"); !beggarFallback.empty()) {
            addTeethRule("26a Teeth - Beggars", ojson{{"parts", {"teeth"}}, {"faction", {"FavorJobsBeggarsFaction"}}, {"skins", {beggarFallback}}});
        }
        addTeethRule("25c Teeth - Remaining ElderRace Keep Default", ojson{
            {"parts", {"teeth"}},
            {"race", {"ElderRace", "ElderRaceVampire"}},
            {"gameSkin", true},
        });
        if (auto heavyYellow = teethPackIfActive("Heavy Yellow"); !heavyYellow.empty()) {
            addTeethRule("26b Teeth - Drunks", ojson{{"parts", {"teeth"}}, {"faction", {"FavorJobsDrunksFaction"}}, {"skins", {heavyYellow}}});
        }
        if (auto banditTeeth = buildTeethPool("teeth_bandit", {
            {"Heavy Gold", 5},
            {"Gold", 10},
            {"Missing Yellow", 10},
            {"Missing", 20},
            {"Crooked", 15},
            {"Yellow", 40},
        }); !banditTeeth.empty()) {
            addTeethRule("27 Teeth - Bandits", ojson{{"parts", {"teeth"}}, {"faction", {"BanditFaction"}}, {"skins", banditTeeth}});
        }
        if (auto gap = teethPackIfActive("Gap"); !gap.empty()) {
            addTeethRule("28a Teeth - Young Eager (Gap)", ojson{
                {"parts", {"teeth"}},
                {"voiceType", kVoicesYoungEager},
                {"skins", {gap}},
            });
        }
        if (auto white = teethPackIfActive("White"); !white.empty()) {
            addTeethRule("28b Teeth - Noble & Clean Voices", ojson{{"parts", {"teeth"}}, {"voiceType", kVoicesCleanTeeth}, {"skins", {white}}});
        }
        auto regTeeth = buildTeethPool("teeth_reg", {
            {"Missing", 5},
            {"Heavy Yellow", 10},
            {"Crooked", 10},
            {"Yellow", 75},
        });
        if (regTeeth.empty()) {
            if (auto white = teethPackIfActive("White"); !white.empty()) regTeeth = {white};
        }
        if (!regTeeth.empty()) {
            addTeethRule("29 Teeth - Regular Folks", ojson{{"parts", {"teeth"}}, {"skins", regTeeth}});
        }
    }

    // -----------------------------------------------------------------------
    // SECTION C: Fantasy Mer Class / All Overrides (30..33)
    // -----------------------------------------------------------------------
    auto getMerClasses = [](const std::string& label) -> const std::vector<std::string>& {
        if (label == "Bosmer") return kClassesFantasyBosmer;
        if (label == "Orsimer") return kClassesFantasyOrc;
        return kClassesFantasyMage;
    };

    for (const auto& r : kRaceDefs) {
        if (!r.isMer) continue;
        const auto& fm = config.fantasyMer[static_cast<std::size_t>(r.subIndex)];
        const std::string label = r.label;
        const int slot = 30 + r.subIndex;

        for (bool isF : {true, false}) {
            if ((isF && !useF) || (!isF && !useM)) continue;
            if (!AllowSex(fm.scope, isF)) continue;
            const std::string sc = isF ? "F" : "M";
            const std::string sexWord = isF ? "female" : "male";
            const std::string fanPack = "RSV " + label + " Fantasy (" + sc + ")";
            if (!hasPack(fanPack)) continue;

            if (fm.allNonVampires) {
                rules[std::to_string(slot) + " Fantasy " + label + " (" + sc + ") - All Non-Vampires"] = ojson{
                    {"sex", sexWord},
                    {"race", {r.mortalRace}},
                    {"vampire", false},
                    {"skins", {fanPack}},
                };
            } else if (fm.byClass) {
                rules[std::to_string(slot) + " Fantasy " + label + " (" + sc + ") - Class Targeted"] = ojson{
                    {"sex", sexWord},
                    {"race", {r.mortalRace}},
                    {"class", getMerClasses(label)},
                    {"vampire", false},
                    {"skins", {fanPack}},
                };
            }
        }
    }

    // -----------------------------------------------------------------------
    // SECTION D: Racial Vampires (40..47)
    // Placed BEFORE Class Muscles (50..55) & Head Age Normals (60..61) so ALL
    // Vampires — including mortal-race NPC overhauls in DLC1VampireFaction or
    // Named Vampires like ColdSun's Serana — get BnP's dedicated smooth
    // VampireBody / VampireBeast normals and never receive warrior class muscles.
    // -----------------------------------------------------------------------
    for (std::size_t idx = 0; idx < kRaceDefs.size(); ++idx) {
        const auto& r = kRaceDefs[idx];
        const std::string label = r.label;
        const int vSlot = 40 + static_cast<int>(idx);

        for (bool isF : {true, false}) {
            if ((isF && !useF) || (!isF && !useM)) continue;
            const std::string sc = isF ? "F" : "M";
            const std::string sexWord = isF ? "female" : "male";
            const std::string basePack = "RSV " + label + " (" + sc + ")";
            if (!hasPack(basePack)) continue;

            const auto& vbCfg = isF ? config.vampireBeastFemale : config.vampireBeastMale;
            const std::string vampBody = "RSV Vampire Body (" + sc + ")";
            const std::string vampBeast = "RSV Vampire Beast (" + sc + ")";
            const std::string vampMixName = "RSV " + label + " Vampire (" + sc + ")";

            std::vector<std::string> vampPool;
            if (vbCfg.allVampires && hasPack(vampBeast)) {
                vampPool = {vampBeast};
            } else {
                std::string paleEntry = basePack;
                if (hasPack(vampBody)) {
                    mixes[vampMixName] = ojson{
                        {"base", basePack},
                        {"diffuse", vampBody},
                        {"normal", vampBody},
                        {"specular", vampBody},
                    };
                    hidden.insert(vampMixName);
                    paleEntry = vampMixName;
                }
                if (vbCfg.randomChancePct > 0 && hasPack(vampBeast)) {
                    const auto [wPale, wBeast] = QuantizePair(vbCfg.randomChancePct);
                    vampPool = BuildWeightedPool(mixes, hidden, "vamp_" + label + "_" + sc, {
                        {{paleEntry}, wPale},
                        {{vampBeast}, wBeast},
                    });
                } else {
                    vampPool = {paleEntry};
                }
            }

            if (auto namedVamps = filterNpcs(MakeNpcNamedVampiresForRace(label, isF)); !namedVamps.empty()) {
                rules[std::to_string(vSlot) + "a Vampire " + label + " (" + sc + ") - Named Vampires"] = ojson{
                    {"sex", sexWord}, {"npcFormID", std::move(namedVamps)}, {"skins", vampPool},
                };
            }
            if (label == "Nord" && isF) {
                rules[std::to_string(vSlot) + "a2 Vampire Nord (F) - Serana & Valerica Voices"] = ojson{
                    {"sex", "female"},
                    {"voiceType", {"DLC1SeranaVoice", "DLC1FemaleUniqueValerica"}},
                    {"skins", vampPool},
                };
            } else if (label == "Nord" && !isF) {
                rules[std::to_string(vSlot) + "a2 Vampire Nord (M) - Harkon Voice"] = ojson{
                    {"sex", "male"},
                    {"voiceType", {"DLC1MaleUniqueHarkon"}},
                    {"skins", vampPool},
                };
            }
            rules[std::to_string(vSlot) + "b Vampire " + label + " (" + sc + ") - Volkihar Faction"] = ojson{
                {"sex", sexWord}, {"race", {r.mortalRace, r.vampRace}},
                {"faction", {"DLC1VampireFaction"}}, {"skins", vampPool},
            };
            rules[std::to_string(vSlot) + "c Vampire " + label + " (" + sc + ") - Racial Vampires"] = ojson{
                {"sex", sexWord}, {"race", {r.mortalRace, r.vampRace}},
                {"vampire", true}, {"skins", vampPool},
            };
        }
    }

    // -----------------------------------------------------------------------
    // SECTION E: Class Body Muscularity Normals — Pure Class + Weight (51..55)
    // Driven directly by BnP - RSV Patch's built-in normal ladder + OSkin
    // weight bands ([0, 100]). All other classes fall through to their Race's
    // weight-graded curve in Section G.
    // -----------------------------------------------------------------------
    auto filterExistingPacks = [&](const std::vector<std::string>& candidates) {
        std::vector<std::string> out;
        for (const auto& p : candidates) {
            if (hasPack(p)) out.push_back(p);
        }
        return out;
    };

    for (bool isF : {true, false}) {
        if ((isF && !useF) || (!isF && !useM)) continue;
        const auto& cm = isF ? config.classMusclesFemale : config.classMusclesMale;
        const std::string sc = isF ? "F" : "M";
        const std::string sexWord = isF ? "female" : "male";
        const std::string pSmooth = "RSV Muscle - Smooth (" + sc + ")";
        const std::string pSkinny = isF ? "RSV Muscle - Skinny (F)" : pSmooth;

        const std::vector<std::string> fitSteps = isF
            ? filterExistingPacks({"RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 2 (F)", "RSV Muscle - Fit 3 (F)"})
            : filterExistingPacks({"RSV Muscle - Fit 1 (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)", "RSV Muscle - Fit 4 (M)"});
        const std::vector<std::string> fullSteps = filterExistingPacks({
            "RSV Muscle - Full 1 (" + sc + ")",
            "RSV Muscle - Full 2 (" + sc + ")",
            "RSV Muscle - Full 3 (" + sc + ")",
        });

        if (cm.skinny && hasPack(pSkinny)) {
            rules["51a Body Normals (" + sc + ") - Beggars (Skinny)"] = ojson{
                {"parts", {"normal"}}, {"sex", sexWord}, {"faction", {"FavorJobsBeggarsFaction"}},
                {"vampire", false}, {"skins", {pSkinny}},
            };
            if (hasPack(pSmooth) && pSkinny != pSmooth) {
                auto necro = BuildWeightedPool(mixes, hidden, "necro_" + sc, {{{pSkinny}, 70}, {{pSmooth}, 30}});
                rules["51b Body Normals (" + sc + ") - Necromancers (70% Skinny)"] = ojson{
                    {"parts", {"normal"}}, {"sex", sexWord}, {"class", {"CombatMageNecro"}},
                    {"vampire", false}, {"skins", necro},
                };
                auto wiz = BuildWeightedPool(mixes, hidden, "wizb_" + sc, {{{pSkinny}, 40}, {{pSmooth}, 60}});
                rules["51c Body Normals (" + sc + ") - Bandit Wizards (40% Skinny)"] = ojson{
                    {"parts", {"normal"}}, {"sex", sexWord}, {"class", {"EncClassBanditWizard"}},
                    {"vampire", false}, {"skins", wiz},
                };
                auto civ = BuildWeightedPool(mixes, hidden, "civsk_" + sc, {{{pSkinny}, 10}, {{pSmooth}, 90}});
                rules["51d Body Normals (" + sc + ") - Citizens (10% Skinny)"] = ojson{
                    {"parts", {"normal"}}, {"sex", sexWord}, {"class", {"Citizen"}},
                    {"vampire", false}, {"skins", civ},
                };
            }
        }

        if (cm.smooth && hasPack(pSmooth)) {
            rules["52 Body Normals (" + sc + ") - Citizens, Mages, Bards & Merchants (Smooth)"] = ojson{
                {"parts", {"normal"}}, {"sex", sexWord}, {"class", kClassesSmooth},
                {"vampire", false}, {"skins", {pSmooth}},
            };
        }

        if (cm.muscular && !fullSteps.empty()) {
            for (std::size_t i = 0; i < fullSteps.size(); ++i) {
                ojson rule{
                    {"parts", {"normal"}},
                    {"sex", sexWord},
                    {"class", kClassesMuscular},
                    {"vampire", false},
                    {"skins", {fullSteps[i]}},
                };
                std::string suffix;
                if (fullSteps.size() > 1) {
                    const auto [lo, hi] = WeightBandBounds(i, fullSteps.size());
                    rule["weight"] = {lo, hi};
                    suffix = " [w" + std::to_string(lo) + "-" + std::to_string(hi) + "]";
                }
                const char letter = static_cast<char>('a' + i);
                rules[std::string("54") + letter + " Body Normals (" + sc + ") - Warriors, Barbarians & Heavy Melee (Muscular)" + suffix] = std::move(rule);
            }
        }

        if (cm.fit && !fitSteps.empty()) {
            for (std::size_t i = 0; i < fitSteps.size(); ++i) {
                std::vector<std::string> fitPool;
                if (cm.skinny && hasPack(pSkinny) && pSkinny != fitSteps[i]) {
                    fitPool = BuildWeightedPool(mixes, hidden, "fit_" + sc + "_" + std::to_string(i), {
                        {{fitSteps[i]}, 90},
                        {{pSkinny}, 10},
                    });
                } else {
                    fitPool = {fitSteps[i]};
                }
                ojson rule{
                    {"parts", {"normal"}},
                    {"sex", sexWord},
                    {"class", kClassesFit},
                    {"vampire", false},
                    {"skins", fitPool},
                };
                std::string suffix;
                if (fitSteps.size() > 1) {
                    const auto [lo, hi] = WeightBandBounds(i, fitSteps.size());
                    rule["weight"] = {lo, hi};
                    suffix = " [w" + std::to_string(lo) + "-" + std::to_string(hi) + "]";
                }
                const char letter = static_cast<char>('a' + i);
                rules[std::string("55") + letter + " Body Normals (" + sc + ") - Archers, Thieves, Scouts & Assassins (Fit)" + suffix] = std::move(rule);
            }
        }
    }

    // -----------------------------------------------------------------------
    // SECTION F: Head Age Normal Maps (60..61)
    // -----------------------------------------------------------------------
    const bool femHeadAllYoung = useF && (config.headNormalsMode == HeadNormalsMode::FemalesYoung_MalesVoice ||
                                          config.headNormalsMode == HeadNormalsMode::AllYoung);
    const bool femHeadLore = useF && (config.headNormalsMode == HeadNormalsMode::LoreBoth ||
                                      config.headNormalsMode == HeadNormalsMode::FemalesVoice_MalesYoung);
    const bool maleHeadAllYoung = useM && (config.headNormalsMode == HeadNormalsMode::FemalesVoice_MalesYoung ||
                                           config.headNormalsMode == HeadNormalsMode::AllYoung);
    const bool maleHeadLore = useM && (config.headNormalsMode == HeadNormalsMode::LoreBoth ||
                                       config.headNormalsMode == HeadNormalsMode::FemalesYoung_MalesVoice);

    if (femHeadAllYoung && hasPack("RSV Head Age - Young (F)")) {
        rules["60 Head Normals (F) - All Non-Vampire Females Young Smooth"] = ojson{
            {"parts", {"headNormal"}}, {"sex", "female"}, {"vampire", false},
            {"skins", {"RSV Head Age - Young (F)"}},
        };
    } else if (femHeadLore) {
        if (hasPack("RSV Head Age - Young (F)")) {
            if (auto youngF = filterNpcs(MakeNpcHeadFemaleYoung()); !youngF.empty()) {
                rules["60a Head Normals (F) - Named Young Women"] = ojson{
                    {"parts", {"headNormal"}}, {"sex", "female"}, {"npcFormID", std::move(youngF)},
                    {"skins", {"RSV Head Age - Young (F)"}},
                };
            }
        }
        if (hasPack("RSV Head Age - Old (F)")) {
            if (auto oldF = filterNpcs(MakeNpcHeadFemaleOld()); !oldF.empty()) {
                rules["60b Head Normals (F) - Named Mature Women"] = ojson{
                    {"parts", {"headNormal"}}, {"sex", "female"}, {"npcFormID", std::move(oldF)},
                    {"skins", {"RSV Head Age - Old (F)"}},
                };
            }
        }
        if (hasPack("RSV Head Age - Young (F)")) {
            rules["60c Head Normals (F) - Young Female Voices"] = ojson{
                {"parts", {"headNormal"}}, {"sex", "female"}, {"voiceType", kVoicesFemaleYoung},
                {"vampire", false}, {"skins", {"RSV Head Age - Young (F)"}},
            };
        }
        if (hasPack("RSV Head Age - Old (F)")) {
            rules["60d Head Normals (F) - Mature Female Voices"] = ojson{
                {"parts", {"headNormal"}}, {"sex", "female"}, {"voiceType", kVoicesFemaleMature},
                {"vampire", false}, {"skins", {"RSV Head Age - Old (F)"}},
            };
        }
    }

    if (maleHeadAllYoung && hasPack("RSV Head Age - Young (M)")) {
        rules["61 Head Normals (M) - All Non-Vampire Males Young Smooth"] = ojson{
            {"parts", {"headNormal"}}, {"sex", "male"}, {"vampire", false},
            {"skins", {"RSV Head Age - Young (M)"}},
        };
    } else if (maleHeadLore) {
        if (hasPack("RSV Head Age - Young (M)")) {
            rules["61c Head Normals (M) - Young Male Voices"] = ojson{
                {"parts", {"headNormal"}}, {"sex", "male"}, {"voiceType", kVoicesMaleYoung},
                {"vampire", false}, {"skins", {"RSV Head Age - Young (M)"}},
            };
        }
        if (hasPack("RSV Head Age - Old (M)")) {
            rules["61d Head Normals (M) - Mature & Weathered Male Voices"] = ojson{
                {"parts", {"headNormal"}}, {"sex", "male"}, {"voiceType", kVoicesMaleMature},
                {"vampire", false}, {"skins", {"RSV Head Age - Old (M)"}},
            };
        }
    }

    // -----------------------------------------------------------------------
    // SECTION G: Base Mortal Races — BnP Weight Curves + Akaviri / Fantasy % (80..87)
    // Uses SkinMix normal overrides per weight band so mortal races without an
    // earlier Class Muscle match scale smoothly across actor weight (0..100).
    // -----------------------------------------------------------------------
    auto getRaceNormalCurve = [&](const std::string& label, bool isF) -> std::vector<std::string> {
        if (isF) {
            if (label == "Breton")   return filterExistingPacks({"RSV Muscle - Skinny (F)", "RSV Muscle - Smooth (F)", "RSV Muscle - Soft (F)", "RSV Muscle - Fit 1 (F)"});
            if (label == "Imperial") return filterExistingPacks({"RSV Muscle - Smooth (F)", "RSV Muscle - Soft (F)", "RSV Muscle - Fit 2 (F)", "RSV Muscle - Fit 3 (F)"});
            if (label == "Nord")     return filterExistingPacks({"RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 3 (F)", "RSV Muscle - Full 1 (F)", "RSV Muscle - Full 2 (F)"});
            if (label == "Redguard") return filterExistingPacks({"RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 2 (F)", "RSV Muscle - Full 1 (F)", "RSV Muscle - Full 2 (F)"});
            if (label == "Altmer")   return filterExistingPacks({"RSV Muscle - Skinny (F)", "RSV Muscle - Smooth (F)", "RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 2 (F)"});
            if (label == "Dunmer")   return filterExistingPacks({"RSV Muscle - Skinny (F)", "RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 2 (F)", "RSV Muscle - Fit 3 (F)"});
            if (label == "Bosmer")   return filterExistingPacks({"RSV Muscle - Skinny (F)", "RSV Muscle - Smooth (F)", "RSV Muscle - Fit 1 (F)", "RSV Muscle - Fit 2 (F)"});
            if (label == "Orsimer")  return filterExistingPacks({"RSV Muscle - Fit 3 (F)", "RSV Muscle - Full 1 (F)", "RSV Muscle - Full 2 (F)", "RSV Muscle - Full 3 (F)"});
        } else {
            if (label == "Breton")   return filterExistingPacks({"RSV Muscle - Smooth (M)", "RSV Muscle - Fit 1 (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)"});
            if (label == "Imperial") return filterExistingPacks({"RSV Muscle - Smooth (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)", "RSV Muscle - Full 1 (M)"});
            if (label == "Nord")     return filterExistingPacks({"RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 4 (M)", "RSV Muscle - Full 1 (M)", "RSV Muscle - Full 2 (M)"});
            if (label == "Redguard") return filterExistingPacks({"RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)", "RSV Muscle - Full 1 (M)", "RSV Muscle - Full 2 (M)"});
            if (label == "Altmer")   return filterExistingPacks({"RSV Muscle - Smooth (M)", "RSV Muscle - Fit 1 (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)"});
            if (label == "Dunmer")   return filterExistingPacks({"RSV Muscle - Smooth (M)", "RSV Muscle - Fit 1 (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 4 (M)"});
            if (label == "Bosmer")   return filterExistingPacks({"RSV Muscle - Smooth (M)", "RSV Muscle - Fit 1 (M)", "RSV Muscle - Fit 2 (M)", "RSV Muscle - Fit 3 (M)"});
            if (label == "Orsimer")  return filterExistingPacks({"RSV Muscle - Fit 4 (M)", "RSV Muscle - Full 1 (M)", "RSV Muscle - Full 2 (M)", "RSV Muscle - Full 3 (M)"});
        }
        return {};
    };

    for (std::size_t idx = 0; idx < kRaceDefs.size(); ++idx) {
        const auto& r = kRaceDefs[idx];
        const std::string label = r.label;
        const int bSlot = 80 + static_cast<int>(idx);

        for (bool isF : {true, false}) {
            if ((isF && !useF) || (!isF && !useM)) continue;
            const std::string sc = isF ? "F" : "M";
            const std::string sexWord = isF ? "female" : "male";
            const std::string basePack = "RSV " + label + " (" + sc + ")";
            if (!hasPack(basePack)) continue;

            const auto curve = getRaceNormalCurve(label, isF);
            const std::size_t bandCount = curve.size() >= 2 ? curve.size() : 1;

            for (std::size_t b = 0; b < bandCount; ++b) {
                std::string bandBase = basePack;
                if (b < curve.size()) {
                    const std::string& stepPack = curve[b];
                    auto srcIt = musclePackSourceLabel.find(stepPack);
                    if (srcIt == musclePackSourceLabel.end() || srcIt->second != label) {
                        const std::string mixName = "~m_" + label + "_" + sc + "_w" + std::to_string(b);
                        mixes[mixName] = ojson{
                            {"base", basePack},
                            {"normal", stepPack},
                        };
                        hidden.insert(mixName);
                        bandBase = mixName;
                    }
                }

                std::vector<std::string> mortalPool = {bandBase};
                std::string suffixTag;
                const std::string weightTag = bandCount > 1 ? ("_w" + std::to_string(b)) : "";

                if (!r.isMer) {
                    const auto& ak = config.akaviri[static_cast<std::size_t>(r.subIndex)];
                    const std::string asianPack = "RSV Asian (" + sc + ")";
                    if (ak.chancePct > 0 && AllowSex(ak.scope, isF) && hasPack(asianPack)) {
                        const auto [wBase, wAk] = QuantizePair(ak.chancePct);
                        mortalPool = BuildWeightedPool(mixes, hidden, "race_" + label + "_" + sc + weightTag, {
                            {{bandBase}, wBase},
                            {{asianPack}, wAk},
                        });
                        suffixTag = " [" + std::to_string(ak.chancePct) + "% Akaviri]";
                    }
                } else {
                    const auto& fm = config.fantasyMer[static_cast<std::size_t>(r.subIndex)];
                    const std::string fanPack = "RSV " + label + " Fantasy (" + sc + ")";
                    if (!fm.allNonVampires && fm.randomChancePct > 0 && AllowSex(fm.scope, isF) && hasPack(fanPack)) {
                        const auto [wBase, wFan] = QuantizePair(fm.randomChancePct);
                        mortalPool = BuildWeightedPool(mixes, hidden, "race_" + label + "_" + sc + weightTag, {
                            {{bandBase}, wBase},
                            {{fanPack}, wFan},
                        });
                        suffixTag = " [" + std::to_string(fm.randomChancePct) + "% Fantasy]";
                    }
                }

                ojson rule{
                    {"sex", sexWord},
                    {"race", {r.mortalRace}},
                    {"vampire", false},
                    {"skins", mortalPool},
                };
                std::string ruleName;
                if (bandCount > 1) {
                    const auto [lo, hi] = WeightBandBounds(b, bandCount);
                    rule["weight"] = {lo, hi};
                    const char letter = static_cast<char>('a' + b);
                    ruleName = std::to_string(bSlot) + letter + " Race - " + label + " (" + sc + ")" + suffixTag +
                               " [w" + std::to_string(lo) + "-" + std::to_string(hi) + "]";
                } else {
                    ruleName = std::to_string(bSlot) + " Race - " + label + " (" + sc + ")" + suffixTag;
                }
                rules[ruleName] = std::move(rule);
            }
        }
    }

    // -----------------------------------------------------------------------
    // Build Final JSON Payloads (never touches OSkin_Settings.json!)
    // -----------------------------------------------------------------------
    constexpr auto kSafeUtf8 = nlohmann::json::error_handler_t::replace;
    ojson packsDoc = ojson{{"packs", packs}};
    bundle.packsJson = packsDoc.dump(2, ' ', false, kSafeUtf8) + "\n";

    ojson rulesDoc = ojson::object();
    rulesDoc["skinRules"] = rules;
    if (!mixes.empty()) rulesDoc["skinMixes"] = mixes;
    if (!hidden.empty()) rulesDoc["blacklistedSkinsFromRandomDistribution"] = std::vector<std::string>(hidden.begin(), hidden.end());
    bundle.rulesJson = rulesDoc.dump(2, ' ', false, kSafeUtf8) + "\n";

    bundle.stats.packsWritten = packs.size();
    bundle.stats.rulesWritten = rules.size();
    bundle.stats.mixesWritten = mixes.size();
    bundle.stats.hiddenSkins = hidden.size();
    return bundle;
}

void SyncConfigFromOSkinSettings(const std::filesystem::path& dataDir, UserConfig& config) {
    const auto settingsPath = dataDir / "SKSE" / "Plugins" / "OSkin" / "OSkin_Settings.json";
    std::ifstream ifs(settingsPath, std::ios::binary);
    if (!ifs.is_open()) return;
    try {
        const auto doc = nlohmann::json::parse(ifs);
        if (!doc.is_object()) return;
        if (doc.contains("ownTexturesGetSkins") && doc["ownTexturesGetSkins"].is_boolean()) {
            config.protectCustomOverhauls = !doc["ownTexturesGetSkins"].get<bool>();
        }
        if (doc.contains("playerFollowsRules") && doc["playerFollowsRules"].is_boolean()) {
            config.playerFollowsRules = doc["playerFollowsRules"].get<bool>();
        }
    } catch (...) {
    }
}

bool PatchOSkinSettingsFile(
    const std::filesystem::path& dataDir,
    std::optional<bool> ownTexturesGetSkins,
    std::optional<bool> playerFollowsRules,
    bool& outChanged,
    std::string* outError) {
    outChanged = false;
    if (!ownTexturesGetSkins.has_value() && !playerFollowsRules.has_value()) {
        return true;
    }

    const auto settingsPath = dataDir / "SKSE" / "Plugins" / "OSkin" / "OSkin_Settings.json";
    ojson doc = ojson::object();
    if (std::ifstream ifs(settingsPath, std::ios::binary); ifs.is_open()) {
        try {
            auto parsed = ojson::parse(ifs);
            if (parsed.is_object()) {
                doc = std::move(parsed);
            }
        } catch (...) {
        }
    }

    if (ownTexturesGetSkins.has_value()) {
        doc["ownTexturesGetSkins"] = *ownTexturesGetSkins;
    }
    if (playerFollowsRules.has_value()) {
        doc["playerFollowsRules"] = *playerFollowsRules;
    }

    constexpr auto kSafeUtf8 = nlohmann::json::error_handler_t::replace;
    const std::string content = doc.dump(2, ' ', false, kSafeUtf8) + "\n";
    return WriteIfChanged(settingsPath, content, outChanged, outError);
}

bool WriteOSkinBundleToData(
    const std::filesystem::path& dataDir,
    const DiscoveredAssets& assets,
    const UserConfig& config,
    GenerationStats& outStats,
    std::string* outError) {
    const auto oskinRoot = dataDir / "SKSE" / "Plugins" / "OSkin";
    const auto packsPath = oskinRoot / "oskin_packs" / "BnP_RSV_AutoPacks.json";
    const auto rulesPath = oskinRoot / "oskin_includes" / "50_BnP_RSV_AutoRules.json";

    auto bundle = GenerateOSkinBundle(assets, config);
    outStats = bundle.stats;

    if (!WriteIfChanged(packsPath, bundle.packsJson, outStats.packsFileUpdated, outError)) return false;
    if (!WriteIfChanged(rulesPath, bundle.rulesJson, outStats.rulesFileUpdated, outError)) return false;
    return true;
}

}  // namespace oskin_rsv
