#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

#include <nlohmann/json.hpp>

#include "oskin_rsv/Config.h"
#include "oskin_rsv/OSkinJsonGenerator.h"
#include "oskin_rsv/VfsScanner.h"

namespace fs = std::filesystem;

namespace {

void RequireImpl(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
        std::abort();
    }
}

#define REQUIRE(expr) RequireImpl(static_cast<bool>(expr), #expr, __LINE__)

void TouchFile(const fs::path& p, const std::string& content = "DDS ") {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    ofs << content;
}

fs::path MakeTempRoot(const std::string& tag) {
    auto root = fs::temp_directory_path() / ("oskin_bnp_rsv_test_" + tag);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    return root;
}

void PopulateMockBnpRsvPatch(const fs::path& dataDir, bool includeMale, bool includeTeeth) {
    const fs::path rsv = dataDir / "textures" / "actors" / "character" / "RSV";
    // Female base + fantasy + special + head age (exact BnP - RSV Patch layout, ZERO legacy RSV mod!)
    TouchFile(rsv / "Female" / "femalebody_1_sk.dds");
    for (const char* sub : {"bretonfemale", "imperialfemale", "NordFemale", "redguardfemale",
                            "highelffemale", "darkelffemale", "woodelffemale", "femaleorc"}) {
        TouchFile(rsv / sub / "femalehead.dds");
        TouchFile(rsv / sub / "femalebody_1.dds");
        TouchFile(rsv / sub / "femalebody_1_msn.dds");
    }
    for (const char* sub : {"highelffemale", "darkelffemale", "woodelffemale", "femaleorc"}) {
        TouchFile(rsv / sub / "FemaleHeadFantasy.dds");
    }
    for (const char* sp : {"AsianFemale", "FemaleOld", "DremoraFemale", "AfflictedFemale", "VampireBeastFemale", "VampireFemale"}) {
        TouchFile(rsv / sp / "femalebody_1.dds");
        TouchFile(rsv / sp / "femalebody_1_msn.dds");
    }
    TouchFile(rsv / "Young" / "NordFemale" / "femalehead_msn.dds");
    TouchFile(rsv / "Old" / "NordFemale" / "femalehead_msn.dds");

    if (includeMale) {
        TouchFile(rsv / "Male" / "malebody_1_sk.dds");
        for (const char* sub : {"BretonMale", "ImperialMale", "NordMale", "RedguardMale",
                                "HighElfMale", "DarkElfMale", "WoodElfMale", "OrcMale"}) {
            TouchFile(rsv / sub / "malehead.dds");
            TouchFile(rsv / sub / "malebody_1.dds");
            if (std::string(sub) != "HighElfMale") {
                TouchFile(rsv / sub / "malebody_1_msn.dds");
            }
        }
        for (const char* sub : {"HighElfMale", "DarkElfMale", "WoodElfMale", "OrcMale"}) {
            TouchFile(rsv / sub / "MaleHeadFantasy.dds");
        }
        for (const char* sp : {"AsianMale", "maleold", "DremoraMale", "AfflictedMale", "SnowMale", "VampireBeastMale", "VampireMale"}) {
            TouchFile(rsv / sp / "malebody_1.dds");
            TouchFile(rsv / sp / "malebody_1_msn.dds");
        }
        TouchFile(rsv / "Young" / "NordMale" / "malehead_msn.dds");
        TouchFile(rsv / "Old" / "NordMale" / "malehead_msn.dds");
    }

    if (includeTeeth) {
        const fs::path mouth = dataDir / "textures" / "actors" / "character" / "mouth";
        for (const char* t : {"Bloody", "Hbloody", "Crocked", "Dremora", "Fangs", "Gap", "Gold", "Hgold",
                              "Yellow", "Hyellow", "Missing", "MissingYellow", "Rotten", "Sharp", "Toothless", "White"}) {
            TouchFile(mouth / t / "mouthhuman.dds");
        }
    }
}

void VerifyBundleIntegrity(const oskin_rsv::GeneratedBundle& bundle) {
    auto packsDoc = nlohmann::ordered_json::parse(bundle.packsJson);
    auto rulesDoc = nlohmann::ordered_json::parse(bundle.rulesJson);

    // 1. Forbidden global settings keys must NEVER appear in include file
    for (const char* forbidden : {"blacklistedSkinsShowInMenu", "disableSkinDistribution", "playerFollowsRules", "ownTexturesGetSkins", "excludedNpcsGetSkins", "menuHotkey"}) {
        REQUIRE(!rulesDoc.contains(forbidden));
    }

    // 2. Collect packs & mixes and verify zero dangling references & zero '..' USVFS escape paths
    std::set<std::string> packNames;
    for (auto& [k, v] : packsDoc["packs"].items()) {
        REQUIRE(v.contains("folder"));
        auto checkFolderStr = [](const std::string& f) {
            REQUIRE(!f.empty());
            REQUIRE(f.find("..") == std::string::npos);
        };
        if (v["folder"].is_string()) {
            checkFolderStr(v["folder"].get<std::string>());
        } else {
            for (const auto& f : v["folder"]) checkFolderStr(f.get<std::string>());
        }
        packNames.insert(k);

        // Built-in BnP muscle packs MUST hide head normals so they never leak racial face normals
        if (k.rfind("RSV Muscle - ", 0) == 0) {
            REQUIRE(v.contains("keys"));
            const bool isFemPack = k.find("(F)") != std::string::npos;
            REQUIRE(v["keys"].contains(isFemPack ? "femalehead_msn.dds" : "malehead_msn.dds"));
            REQUIRE(v["keys"][isFemPack ? "femalehead_msn.dds" : "malehead_msn.dds"] == "");
        }
    }

    std::set<std::string> mixNames;
    if (rulesDoc.contains("skinMixes")) {
        for (auto& [mName, mVal] : rulesDoc["skinMixes"].items()) {
            REQUIRE(!packNames.contains(mName));  // Mix must not collide with pack name
            for (auto& [part, target] : mVal.items()) {
                (void)part;
                const std::string t = target.get<std::string>();
                REQUIRE(packNames.contains(t));  // Mix fields MUST point to real packs, never mixes!
            }
            mixNames.insert(mName);
        }
    }

    int lastVampireRuleIdx = -1;
    int firstMuscleRuleIdx = 999999;
    int lastMuscleOrHeadIdx = -1;
    int firstBaseRaceIdx = 999999;
    int idx = 0;

    for (auto& [rName, rVal] : rulesDoc["skinRules"].items()) {
        // Pure Class + Weight: zero OBody preset overrides anywhere
        REQUIRE(!rVal.contains("obodyPreset"));

        const bool hasSkins = rVal.contains("skins");
        const bool hasGameSkin = rVal.contains("gameSkin");
        REQUIRE(hasSkins != hasGameSkin);
        if (hasSkins) {
            REQUIRE(!rVal["skins"].empty());
            for (const auto& s : rVal["skins"]) {
                const std::string name = s.get<std::string>();
                REQUIRE(packNames.contains(name) || mixNames.contains(name));
            }
        }

        if (rName.find(" Vampire ") != std::string::npos && rName.find("Bosses") == std::string::npos) {
            lastVampireRuleIdx = idx;
        }
        if (rName.find("Body Normals ") != std::string::npos) {
            firstMuscleRuleIdx = std::min(firstMuscleRuleIdx, idx);
            lastMuscleOrHeadIdx = std::max(lastMuscleOrHeadIdx, idx);
        }
        if (rName.find("Head Normals ") != std::string::npos) {
            lastMuscleOrHeadIdx = std::max(lastMuscleOrHeadIdx, idx);
        }
        if (rName.find("Race - ") != std::string::npos) {
            firstBaseRaceIdx = std::min(firstBaseRaceIdx, idx);
        }
        ++idx;
    }

    if (lastVampireRuleIdx >= 0 && firstMuscleRuleIdx < 999999) {
        REQUIRE(lastVampireRuleIdx < firstMuscleRuleIdx);
    }
    if (lastMuscleOrHeadIdx >= 0 && firstBaseRaceIdx < 999999) {
        REQUIRE(lastMuscleOrHeadIdx < firstBaseRaceIdx);
    }
}

void TestConfigRoundTrip() {
    auto root = MakeTempRoot("cfg");
    const auto cfgPath = root / "config.json";

    auto classic = oskin_rsv::UserConfig::MakeClassicRsv();
    REQUIRE(classic.akaviri[1].chancePct == 10);
    REQUIRE(classic.akaviri[2].chancePct == 10);
    REQUIRE(classic.headNormalsMode == oskin_rsv::HeadNormalsMode::LoreBoth);

    auto lore = oskin_rsv::UserConfig::MakeLoreFriendly();
    REQUIRE(lore.akaviri[1].chancePct == 10);   // Imperial 10%
    REQUIRE(lore.akaviri[2].chancePct == 0);    // Nord 0% (Farkas stays Nord!)
    REQUIRE(lore.fantasyMer[0].byClass && lore.fantasyMer[0].randomChancePct == 0);
    REQUIRE(lore.vampireBeastFemale.bosses && lore.vampireBeastFemale.randomChancePct == 0);

    auto young = oskin_rsv::UserConfig::MakeYoungFemales();
    REQUIRE(young.headNormalsMode == oskin_rsv::HeadNormalsMode::FemalesYoung_MalesVoice);

    auto fantasy = oskin_rsv::UserConfig::MakeHighFantasy();
    REQUIRE(fantasy.fantasyMer[0].allNonVampires);
    REQUIRE(fantasy.vampireBeastFemale.randomChancePct == 25);

    auto pure = oskin_rsv::UserConfig::MakePureRacial();
    REQUIRE(!pure.classMusclesFemale.muscular && !pure.classMusclesMale.muscular);

    lore.protectCustomOverhauls = false;
    lore.headNormalsMode = oskin_rsv::HeadNormalsMode::FemalesVoice_MalesYoung;
    lore.teeth = oskin_rsv::TeethConfig::MakeNoDecayOrMissing();
    lore.teeth.gap = false;
    lore.akaviri[2].chancePct = 15;
    lore.fantasyMer[0].allNonVampires = true;
    lore.vampireBeastMale.randomChancePct = 25;

    REQUIRE(oskin_rsv::SaveUserConfig(cfgPath, lore));
    oskin_rsv::UserConfig loaded;
    REQUIRE(oskin_rsv::LoadUserConfig(cfgPath, loaded));
    REQUIRE(loaded == lore);

    // Backward-compatibility check: legacy "all_females_young_male_age" string must map to FemalesYoung_MalesVoice
    TouchFile(cfgPath, R"({"headNormalsMode": "all_females_young_male_age"})");
    oskin_rsv::UserConfig legacyLoaded;
    REQUIRE(oskin_rsv::LoadUserConfig(cfgPath, legacyLoaded));
    REQUIRE(legacyLoaded.headNormalsMode == oskin_rsv::HeadNormalsMode::FemalesYoung_MalesVoice);
    fs::remove_all(root);
    std::cout << "[PASS] TestConfigRoundTrip\n";
}

void TestStandardAndFemalesOnlyGeneration() {
    auto rootFull = MakeTempRoot("std_full");
    PopulateMockBnpRsvPatch(rootFull, true, true);
    auto assetsFull = oskin_rsv::ScanDataTextures(rootFull);
    REQUIRE(assetsFull.femaleRaceDirs.size() == 8);
    REQUIRE(assetsFull.maleRaceDirs.size() == 8);
    REQUIRE(assetsFull.teethDirs.size() == 16);
    REQUIRE(!assetsFull.usedAutoConvertFemale);

    auto cfg = oskin_rsv::UserConfig::MakeClassicRsv();
    auto bundle = oskin_rsv::GenerateOSkinBundle(assetsFull, cfg);
    VerifyBundleIntegrity(bundle);
    auto packsDoc = nlohmann::json::parse(bundle.packsJson);
    auto rulesDoc = nlohmann::json::parse(bundle.rulesJson);

    // Verify BnP-only built-in muscle packs & weight-banded class/racial rules exist (zero legacy RSV!)
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Skinny (F)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Smooth (F)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Fit 1 (F)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Full 3 (F)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Smooth (M)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Fit 4 (M)"));
    REQUIRE(packsDoc["packs"].contains("RSV Muscle - Full 3 (M)"));
    REQUIRE(packsDoc["packs"]["RSV Vampire Beast (F)"]["keys"]["femaleheadvampire.dds"] == "female\\femalehead.dds");
    REQUIRE(packsDoc["packs"]["RSV Vampire Beast (M)"]["keys"]["maleheadvampire.dds"] == "male\\malehead.dds");
    REQUIRE(packsDoc["packs"]["RSV Afflicted (F)"]["keys"]["femalebodyafflicted.dds"] == "female\\femalebody_1.dds");
    REQUIRE(packsDoc["packs"]["RSV Afflicted (M)"]["keys"]["maleheadafflicted.dds"] == "male\\malehead.dds");
    REQUIRE(rulesDoc["skinRules"].contains("05 Excluded Races - Children & Babette"));
    REQUIRE(rulesDoc["skinRules"].contains("11b Snow Elves (Gelebor & Vyrthur Voices)"));
    REQUIRE(rulesDoc["skinRules"].contains("14 Tribal Werebears (Solstheim)"));
    REQUIRE(!rulesDoc["skinRules"].contains("20a Teeth - TEETHignore Keep Default"));
    REQUIRE(rulesDoc["skinRules"].contains("20 Teeth - Orcs & Beast Races Keep Default"));
    REQUIRE(rulesDoc["skinRules"].contains("24a Teeth - Maven Black-Briar Gold (Voice)"));
    REQUIRE(rulesDoc["skinRules"].contains("28a Teeth - Young Eager (Gap)"));
    REQUIRE(rulesDoc["skinRules"].contains("54a Body Normals (F) - Warriors, Barbarians & Heavy Melee (Muscular) [w0-33]"));
    REQUIRE(rulesDoc["skinRules"].contains("54c Body Normals (F) - Warriors, Barbarians & Heavy Melee (Muscular) [w66-100]"));
    REQUIRE(rulesDoc["skinRules"].contains("55d Body Normals (M) - Archers, Thieves, Scouts & Assassins (Fit) [w75-100]"));
    REQUIRE(rulesDoc["skinRules"].contains("60c Head Normals (F) - Young Female Voices"));
    REQUIRE(rulesDoc["skinRules"].contains("60d Head Normals (F) - Mature Female Voices"));
    REQUIRE(rulesDoc["skinRules"].contains("82a Race - Nord (F) [10% Akaviri] [w0-25]"));
    REQUIRE(rulesDoc["skinRules"].contains("82d Race - Nord (F) [10% Akaviri] [w75-100]"));

    auto containsStr = [](const nlohmann::json& arr, const std::string& needle) {
        for (const auto& item : arr) {
            if (item.is_string() && item.get<std::string>() == needle) return true;
        }
        return false;
    };

    // Unique-voiced named NPCs work via voiceType even when Protect Custom Overhauls is ON
    REQUIRE(containsStr(rulesDoc["skinRules"]["11b Snow Elves (Gelebor & Vyrthur Voices)"]["voiceType"], "DLC1MaleUniqueVyrthur"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["15c Vampire Bosses (Harkon Voice)"]["voiceType"], "DLC1MaleUniqueHarkon"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["23c Teeth - Vampires (Named Volkihar Voices)"]["voiceType"], "DLC1SeranaVoice"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["23a Teeth - Vampires (Keyword)"]["skins"], "RSV Teeth - White"));
    REQUIRE(!containsStr(rulesDoc["skinRules"]["23a Teeth - Vampires (Keyword)"]["skins"], "RSV Teeth - Yellow"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["42a2 Vampire Nord (F) - Serana & Valerica Voices"]["voiceType"], "DLC1SeranaVoice"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["42a2 Vampire Nord (F) - Serana & Valerica Voices"]["voiceType"], "DLC1FemaleUniqueValerica"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["60d Head Normals (F) - Mature Female Voices"]["voiceType"], "FemaleUniqueAstrid"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["61d Head Normals (M) - Mature & Weathered Male Voices"]["voiceType"], "MaleUniqueUlfric"));

    // Clean Data\ (zero custom overhauls installed): Protect Custom Overhauls ON must NEVER blanket-drop
    // un-overhauled NPCs (Movarth, Vighar, Nazeem, Alva, Hern, Hert, Sybille, Borgakh, Haelga, etc.)!
    REQUIRE(rulesDoc["skinRules"].contains("24b Teeth - Nazeem Gold"));
    REQUIRE(rulesDoc["skinRules"].contains("40a Vampire Breton (F) - Named Vampires"));
    REQUIRE(!rulesDoc["skinRules"].contains("40a Vampire Breton (M) - Named Vampires"));
    REQUIRE(rulesDoc["skinRules"].contains("42a Vampire Nord (F) - Named Vampires"));
    REQUIRE(rulesDoc["skinRules"].contains("42a Vampire Nord (M) - Named Vampires"));
    REQUIRE(rulesDoc["skinRules"].contains("43a Vampire Redguard (F) - Named Vampires"));
    REQUIRE(!rulesDoc["skinRules"].contains("43a Vampire Redguard (M) - Named Vampires"));
    REQUIRE(rulesDoc["skinRules"].contains("60a Head Normals (F) - Named Young Women"));
    REQUIRE(rulesDoc["skinRules"].contains("60b Head Normals (F) - Named Mature Women"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["15b Vampire Bosses & Master Vampires (M)"]["npcFormID"]["Skyrim.esm"], "08BB91"));
    REQUIRE(containsStr(rulesDoc["skinRules"]["15b Vampire Bosses & Master Vampires (M)"]["npcFormID"]["Skyrim.esm"], "05B830"));

    // Verify exact 1% hand-edited config.json quantization (3:97) with protection OFF
    auto cfgUnprotected = cfg;
    cfgUnprotected.protectCustomOverhauls = false;
    cfgUnprotected.akaviri[0].chancePct = 3;
    auto bundleUnprotected = oskin_rsv::GenerateOSkinBundle(assetsFull, cfgUnprotected);
    VerifyBundleIntegrity(bundleUnprotected);
    auto rulesUnprot = nlohmann::json::parse(bundleUnprotected.rulesJson);
    REQUIRE(rulesUnprot["skinRules"]["80a Race - Breton (F) [3% Akaviri] [w0-25]"]["skins"].size() == 100);

    // Verify all 4 HeadNormalsMode combinations (including FemalesVoice_MalesYoung & AllYoung)
    auto cfgMaleYoung = cfg;
    cfgMaleYoung.headNormalsMode = oskin_rsv::HeadNormalsMode::FemalesVoice_MalesYoung;
    auto rulesMaleYoung = nlohmann::json::parse(oskin_rsv::GenerateOSkinBundle(assetsFull, cfgMaleYoung).rulesJson);
    REQUIRE(rulesMaleYoung["skinRules"].contains("60c Head Normals (F) - Young Female Voices"));
    REQUIRE(rulesMaleYoung["skinRules"].contains("61 Head Normals (M) - All Non-Vampire Males Young Smooth"));
    REQUIRE(!rulesMaleYoung["skinRules"].contains("61d Head Normals (M) - Mature & Weathered Male Voices"));

    auto cfgAllYoung = cfg;
    cfgAllYoung.headNormalsMode = oskin_rsv::HeadNormalsMode::AllYoung;
    auto bundleAllYoung = oskin_rsv::GenerateOSkinBundle(assetsFull, cfgAllYoung);
    VerifyBundleIntegrity(bundleAllYoung);
    auto rulesAllYoung = nlohmann::json::parse(bundleAllYoung.rulesJson);
    REQUIRE(rulesAllYoung["skinRules"].contains("60 Head Normals (F) - All Non-Vampire Females Young Smooth"));
    REQUIRE(rulesAllYoung["skinRules"].contains("61 Head Normals (M) - All Non-Vampire Males Young Smooth"));

    // Verify per-type Teeth toggles (e.g. excluding Rotten, Missing, Missing Yellow, Toothless & Gap)
    auto cfgNoDecay = cfg;
    cfgNoDecay.teeth = oskin_rsv::TeethConfig::MakeNoDecayOrMissing();
    cfgNoDecay.teeth.gap = false;
    auto bundleNoDecay = oskin_rsv::GenerateOSkinBundle(assetsFull, cfgNoDecay);
    VerifyBundleIntegrity(bundleNoDecay);
    // Packs JSON must remain identical so teeth toggles hot-reload live without restarting Skyrim!
    REQUIRE(bundleNoDecay.packsJson == bundle.packsJson);
    REQUIRE(bundleNoDecay.rulesJson.find("RSV Teeth - Rotten") == std::string::npos ||
            nlohmann::json::parse(bundleNoDecay.rulesJson)["skinRules"].dump().find("RSV Teeth - Rotten") == std::string::npos);
    auto rulesNoDecay = nlohmann::json::parse(bundleNoDecay.rulesJson);
    const std::string activeRulesDump = rulesNoDecay["skinRules"].dump() +
                                        (rulesNoDecay.contains("skinMixes") ? rulesNoDecay["skinMixes"].dump() : "");
    REQUIRE(activeRulesDump.find("RSV Teeth - Rotten") == std::string::npos);
    REQUIRE(activeRulesDump.find("RSV Teeth - Missing") == std::string::npos);
    REQUIRE(activeRulesDump.find("RSV Teeth - Toothless") == std::string::npos);
    REQUIRE(activeRulesDump.find("RSV Teeth - Gap") == std::string::npos);
    REQUIRE(!rulesNoDecay["skinRules"].contains("25a Teeth - Elderly Grumpy (Toothless)"));
    REQUIRE(!rulesNoDecay["skinRules"].contains("25b Teeth - Elderly Kindly"));
    REQUIRE(!rulesNoDecay["skinRules"].contains("28a Teeth - Young Eager (Gap)"));
    REQUIRE(rulesNoDecay["skinRules"].contains("26a Teeth - Beggars"));        // Fell back cleanly to Heavy Yellow
    REQUIRE(rulesNoDecay["skinRules"].contains("27 Teeth - Bandits"));         // Renormalized remaining weights
    REQUIRE(rulesNoDecay["skinRules"].contains("29 Teeth - Regular Folks"));   // Renormalized without Missing

    // Verify idempotent write, boot never resets OSkin_Settings.json, sync reads user edits,
    // and PatchOSkinSettingsFile updates ONLY changed keys while preserving all other OSkin settings!
    const fs::path settingsPath = rootFull / "SKSE" / "Plugins" / "OSkin" / "OSkin_Settings.json";
    const std::string customSettings =
        "{\n  \"menuHotkey\": 99,\n  \"disableSkinDistribution\": \"none\",\n  \"blacklistedSkinsShowInMenu\": true,\n  \"playerFollowsRules\": true,\n  \"ownTexturesGetSkins\": true\n}\n";
    TouchFile(settingsPath, customSettings);

    oskin_rsv::GenerationStats st1{}, st2{};
    REQUIRE(oskin_rsv::WriteOSkinBundleToData(rootFull, assetsFull, cfg, st1));
    REQUIRE(st1.packsFileUpdated && st1.rulesFileUpdated);
    REQUIRE(oskin_rsv::WriteOSkinBundleToData(rootFull, assetsFull, cfg, st2));
    REQUIRE(!st2.packsFileUpdated && !st2.rulesFileUpdated);

    {
        std::ifstream ifs(settingsPath, std::ios::binary);
        std::string afterSettings((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
        REQUIRE(afterSettings == customSettings);
    }

    // SyncConfigFromOSkinSettings must reflect user edits made in OSkin's Settings tab
    auto synced = oskin_rsv::UserConfig::MakeClassicRsv();
    oskin_rsv::SyncConfigFromOSkinSettings(rootFull, synced);
    REQUIRE(!synced.protectCustomOverhauls);  // ownTexturesGetSkins == true
    REQUIRE(synced.playerFollowsRules);       // playerFollowsRules == true

    // PatchOSkinSettingsFile patches ONLY ownTexturesGetSkins when toggled, preserving all other keys!
    bool patched = false;
    REQUIRE(oskin_rsv::PatchOSkinSettingsFile(rootFull, false, std::nullopt, patched));
    REQUIRE(patched);
    {
        std::ifstream ifs(settingsPath, std::ios::binary);
        auto j = nlohmann::json::parse(ifs);
        REQUIRE(j["ownTexturesGetSkins"] == false);
        REQUIRE(j["playerFollowsRules"] == true);            // preserved!
        REQUIRE(j["menuHotkey"] == 99);                      // preserved!
        REQUIRE(j["disableSkinDistribution"] == "none");     // preserved!
        REQUIRE(j["blacklistedSkinsShowInMenu"] == true);    // preserved!
    }

    // Females-only, no teeth -> must still emit female BnP muscles & have ZERO dangling refs!
    auto rootFem = MakeTempRoot("fem_only");
    PopulateMockBnpRsvPatch(rootFem, false, false);
    auto assetsFem = oskin_rsv::ScanDataTextures(rootFem);
    REQUIRE(assetsFem.femaleRaceDirs.size() == 8);
    REQUIRE(assetsFem.maleRaceDirs.empty());
    REQUIRE(assetsFem.teethDirs.empty());
    auto bundleFem = oskin_rsv::GenerateOSkinBundle(assetsFem, cfg);
    VerifyBundleIntegrity(bundleFem);

    fs::remove_all(rootFull);
    fs::remove_all(rootFem);
    std::cout << "[PASS] TestStandardAndFemalesOnlyGeneration\n";
}

void TestCustomAutoConvertDiscovery() {
    auto root = MakeTempRoot("autoconvert");
    const fs::path customFem = root / "textures" / "OSkin" / "My Custom BnP Female Pack" / "actors" / "character" / "RSV";
    TouchFile(customFem / "Female" / "femalebody_1_sk.dds");
    TouchFile(customFem / "NordFemale" / "femalehead.dds");
    TouchFile(customFem / "FemaleOld" / "femalehead.dds");
    TouchFile(root / "textures" / "OSkin" / "Diamond Skin" / "actors" / "character" / "female" / "femalebody_1.dds");

    auto assets = oskin_rsv::ScanDataTextures(root);
    REQUIRE(assets.usedAutoConvertFemale);
    REQUIRE(assets.femaleRaceDirs.contains("Nord"));
    // Must blacklist raw RSV mega-pack, must NOT blacklist unrelated "Diamond Skin"!
    REQUIRE(assets.rawAutoConvertPacks.size() == 1);
    REQUIRE(assets.rawAutoConvertPacks[0] == "My Custom BnP Female Pack");

    auto bundle = oskin_rsv::GenerateOSkinBundle(assets, oskin_rsv::UserConfig::MakeClassicRsv());
    VerifyBundleIntegrity(bundle);

    fs::remove_all(root);
    std::cout << "[PASS] TestCustomAutoConvertDiscovery\n";
}

void TestUsvfsRelativeTexturePath() {
    const fs::path texRoot = R"(D:\Modlists\SEF\Stock Game\Data\textures)";
    const fs::path vfsDir = R"(D:\Modlists\SEF\Stock Game\Data\textures\actors\character\RSV\bretonfemale)";
    REQUIRE(oskin_rsv::NormalizeTextureRelPath(texRoot, vfsDir) == R"(actors\character\RSV\bretonfemale)");

    // Simulate MO2 USVFS physical path redirection across Stock Game vs mods\<ModName>
    const fs::path mo2PhysDir = R"(D:\Modlists\SEF\mods\BnP female skin (RSV patch)\textures\actors\character\RSV\bretonfemale)";
    REQUIRE(oskin_rsv::NormalizeTextureRelPath(texRoot, mo2PhysDir) == R"(actors\character\RSV\bretonfemale)");

    const fs::path mo2AutoDir = R"(D:\Modlists\SEF\mods\Converted Skins\Textures\OSkin\BnP RSV\actors\character\RSV\NordFemale)";
    REQUIRE(oskin_rsv::NormalizeTextureRelPath(texRoot, mo2AutoDir) == R"(OSkin\BnP RSV\actors\character\RSV\NordFemale)");

    std::cout << "[PASS] TestUsvfsRelativeTexturePath\n";
}

void TestUnicodePathsAndEmptyReset() {
    auto baseRoot = MakeTempRoot("unicode");
    const fs::path unicodeData = baseRoot / fs::path(u8"스카이림_Édition_БнП") / "Data";
    const fs::path unicodePackName(u8"백설_BnP_Édition_女");
    const fs::path customFem = unicodeData / "textures" / "OSkin" / unicodePackName / "actors" / "character" / "RSV";
    const fs::path unrelatedCjk = unicodeData / "textures" / "OSkin" / fs::path(u8"달빛_피부_팩") / "actors" / "character" / "female";

    TouchFile(customFem / "Female" / "femalebody_1_sk.dds");
    TouchFile(customFem / "NordFemale" / "femalehead.dds");
    TouchFile(customFem / "NordFemale" / "femalebody_1_msn.dds");
    TouchFile(customFem / "FemaleOld" / "femalehead.dds");
    TouchFile(unrelatedCjk / "femalebody_1.dds");

    auto assets = oskin_rsv::ScanDataTextures(unicodeData);
    REQUIRE(assets.usedAutoConvertFemale);
    REQUIRE(assets.femaleRaceDirs.contains("Nord"));
    REQUIRE(assets.rawAutoConvertPacks.size() == 1);

    const auto cfg = oskin_rsv::UserConfig::MakeClassicRsv();
    REQUIRE(oskin_rsv::SaveUserConfig(unicodeData / "SKSE" / "Plugins" / "OSkinBnPRSV" / "config.json", cfg));
    oskin_rsv::UserConfig loaded;
    REQUIRE(oskin_rsv::LoadUserConfig(unicodeData / "SKSE" / "Plugins" / "OSkinBnPRSV" / "config.json", loaded));
    REQUIRE(loaded == cfg);

    oskin_rsv::GenerationStats stPopulated{};
    REQUIRE(oskin_rsv::WriteOSkinBundleToData(unicodeData, assets, cfg, stPopulated));
    REQUIRE(stPopulated.packsWritten > 0 && stPopulated.rulesWritten > 0);

    // Simulate uninstalling BnP RSV textures: resetting with empty assets MUST clear packs & rules cleanly to {}
    std::error_code ec;
    fs::remove_all(unicodeData / "textures", ec);
    auto emptyAssets = oskin_rsv::ScanDataTextures(unicodeData);
    REQUIRE(!emptyAssets.HasAnySkins());
    oskin_rsv::GenerationStats stReset{};
    REQUIRE(oskin_rsv::WriteOSkinBundleToData(unicodeData, emptyAssets, cfg, stReset));
    REQUIRE(stReset.packsWritten == 0 && stReset.rulesWritten == 0);
    REQUIRE(stReset.packsFileUpdated && stReset.rulesFileUpdated);

    fs::remove_all(baseRoot, ec);
    std::cout << "[PASS] TestUnicodePathsAndEmptyReset\n";
}

void TestPerNpcCustomOverhaulDetection() {
    auto root = MakeTempRoot("per_npc_overhaul");
    PopulateMockBnpRsvPatch(root, true, true);

    const fs::path fgSky = root / "meshes" / "actors" / "character" / "FaceGenData" / "FaceGeom" / "Skyrim.esm";
    // 1. Pandorable-style FaceGen NIF on Movarth (08BB91): vanilla MaleHead.dds + custom hair/eyes -> MUST NOT protect!
    TouchFile(fgSky / "0008BB91.nif",
              std::string("NIF\0textures\\Actors\\Character\\Male\\MaleHead.dds\0"
                          "textures\\Actors\\Character\\Male\\MaleHead_msn.dds\0"
                          "textures\\Pandorable\\PAN_NPCs\\Hair\\hair_2.dds\0"
                          "textures\\Pandorable\\PAN_NPCs\\Eyes\\eyedarksilver.dds\0", 198));
    // 2. Custom-skin FaceGen NIF on Vighar (05B830): ColdSun custom skin path -> MUST protect!
    TouchFile(fgSky / "0005B830.nif",
              std::string("NIF\0textures\\ColdSun\\Visions\\body\\malehead.dds\0", 48));

    // 3. SkyPatcher INIs: active on SybilleStentor & Hert, commented-out on Alva
    const fs::path spDir = root / "SKSE" / "Plugins" / "SkyPatcher" / "npc";
    TouchFile(spDir / "CS_Sybille" / "1-Sybille_Face.ini", "filterByNPCs=SybilleStentor:copyVisualStyle=CS_Sybille_Clone\n");
    TouchFile(spDir / "CS_Hert" / "1-Hert_Face.ini", "filterByNPCs=Hert:copyVisualStyle=CS_Hert_Clone\n");
    TouchFile(spDir / "CS_Alva" / "1-Alva_Face.ini", ";filterByNPCs=Alva:copyVisualStyle=CS_Alva_Clone\n");

    // 4. SPID RSVignore on Nazeem
    TouchFile(root / "MyCustom_DISTR.ini", "Keyword = RSVignore|Nazeem\n");

    auto assets = oskin_rsv::ScanDataTextures(root);
    REQUIRE(!assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "08BB91")));  // Movarth (Pandorable/vanilla skin)
    REQUIRE(assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "05B830")));   // Vighar (custom skin NIF)
    REQUIRE(assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "0132AA")));   // Sybille (active SkyPatcher)
    REQUIRE(assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "01367C")));   // Hert (active SkyPatcher)
    REQUIRE(!assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "0135E6")));  // Alva (commented out!)
    REQUIRE(assets.customOverhauledNpcs.contains(oskin_rsv::MakeNpcKey("Skyrim.esm", "013BBF")));   // Nazeem (RSVignore)

    auto containsStr = [](const nlohmann::json& arr, const std::string& needle) {
        for (const auto& item : arr) {
            if (item.is_string() && item.get<std::string>() == needle) return true;
        }
        return false;
    };

    // With protectCustomOverhauls = true: ONLY truly custom-skinned NPCs are removed!
    auto cfgProt = oskin_rsv::UserConfig::MakeClassicRsv();
    cfgProt.protectCustomOverhauls = true;
    auto bProt = oskin_rsv::GenerateOSkinBundle(assets, cfgProt);
    VerifyBundleIntegrity(bProt);
    auto rProt = nlohmann::json::parse(bProt.rulesJson)["skinRules"];
    REQUIRE(containsStr(rProt["15b Vampire Bosses & Master Vampires (M)"]["npcFormID"]["Skyrim.esm"], "08BB91"));
    REQUIRE(!containsStr(rProt["15b Vampire Bosses & Master Vampires (M)"]["npcFormID"]["Skyrim.esm"], "05B830"));
    REQUIRE(!rProt.contains("40a Vampire Breton (F) - Named Vampires"));  // Sybille was only Breton F -> rule cleanly omitted
    REQUIRE(containsStr(rProt["42a Vampire Nord (F) - Named Vampires"]["npcFormID"]["Skyrim.esm"], "0135E6"));   // Alva kept!
    REQUIRE(!containsStr(rProt["42a Vampire Nord (F) - Named Vampires"]["npcFormID"]["Skyrim.esm"], "01367C"));  // Hert removed!
    REQUIRE(!rProt.contains("24b Teeth - Nazeem Gold"));  // Nazeem RSVignore -> omitted!

    // With protectCustomOverhauls = false: ALL NPCs restored!
    auto cfgOff = cfgProt;
    cfgOff.protectCustomOverhauls = false;
    auto bOff = oskin_rsv::GenerateOSkinBundle(assets, cfgOff);
    VerifyBundleIntegrity(bOff);
    auto rOff = nlohmann::json::parse(bOff.rulesJson)["skinRules"];
    REQUIRE(containsStr(rOff["15b Vampire Bosses & Master Vampires (M)"]["npcFormID"]["Skyrim.esm"], "05B830"));
    REQUIRE(rOff.contains("40a Vampire Breton (F) - Named Vampires"));
    REQUIRE(containsStr(rOff["42a Vampire Nord (F) - Named Vampires"]["npcFormID"]["Skyrim.esm"], "01367C"));
    REQUIRE(rOff.contains("24b Teeth - Nazeem Gold"));

    fs::remove_all(root);
    std::cout << "[PASS] TestPerNpcCustomOverhaulDetection\n";
}

}  // namespace

int main() {
    TestConfigRoundTrip();
    TestStandardAndFemalesOnlyGeneration();
    TestCustomAutoConvertDiscovery();
    TestUsvfsRelativeTexturePath();
    TestUnicodePathsAndEmptyReset();
    TestPerNpcCustomOverhaulDetection();
    std::cout << "All OSkinBnPRSV native core unit tests PASSED!\n";
    return 0;
}
