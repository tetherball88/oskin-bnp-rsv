#include "oskin_rsv/VfsScanner.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <set>
#include <unordered_map>

namespace oskin_rsv {

namespace {

namespace fs = std::filesystem;

std::string PathToUtf8(const fs::path& p) {
    const auto u8 = p.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

std::string GenericPathToUtf8(const fs::path& p) {
    const auto u8 = p.generic_u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

std::string ToLowerAscii(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (unsigned char c : sv) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

bool EndsWithCI(std::string_view s, std::string_view suffix) {
    if (s.size() < suffix.size()) return false;
    return ToLowerAscii(s.substr(s.size() - suffix.size())) == ToLowerAscii(suffix);
}

bool ContainsCI(std::string_view s, std::string_view needle) {
    return ToLowerAscii(s).find(ToLowerAscii(needle)) != std::string::npos;
}

// Finds a child directory matching targetName case-insensitively.
fs::path FindChildDirCI(const fs::path& parent, std::string_view targetName) {
    std::error_code ec;
    if (!fs::is_directory(parent, ec)) return {};
    const std::string targetLow = ToLowerAscii(targetName);
    for (const auto& entry : fs::directory_iterator(parent, fs::directory_options::skip_permission_denied, ec)) {
        if (!entry.is_directory(ec)) continue;
        if (ToLowerAscii(PathToUtf8(entry.path().filename())) == targetLow) {
            return parent / entry.path().filename();
        }
    }
    return {};
}

// Resolves a relative slash-separated path case-insensitively under root.
fs::path ResolveSubpathCI(const fs::path& root, std::initializer_list<std::string_view> parts) {
    fs::path cur = root;
    for (auto part : parts) {
        cur = FindChildDirCI(cur, part);
        if (cur.empty()) return {};
    }
    return cur;
}

bool DirHasDdsFiles(const fs::path& dir, bool recursive = false) {
    std::error_code ec;
    if (dir.empty() || !fs::is_directory(dir, ec)) return false;
    if (recursive) {
        for (const auto& entry : fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
            if (entry.is_regular_file(ec) && EndsWithCI(PathToUtf8(entry.path().filename()), ".dds")) {
                return true;
            }
        }
    } else {
        for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
            if (entry.is_regular_file(ec) && EndsWithCI(PathToUtf8(entry.path().filename()), ".dds")) {
                return true;
            }
        }
    }
    return false;
}

bool DirHasFilenameContaining(const fs::path& dir, std::string_view token) {
    std::error_code ec;
    if (dir.empty() || !fs::is_directory(dir, ec)) return false;
    for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        const auto name = PathToUtf8(entry.path().filename());
        if (EndsWithCI(name, ".dds") && ContainsCI(name, token)) {
            return true;
        }
    }
    return false;
}

std::string RelTexPath(const fs::path& texRoot, const fs::path& fullDir) {
    return NormalizeTextureRelPath(texRoot, fullDir);
}

struct RaceScanDef {
    const char* label;
    const char* fSub;
    const char* mSub;
    bool hasFantasy;
};

constexpr std::array<RaceScanDef, 8> kRaceScanDefs = {{
    {"Breton",   "bretonfemale",   "BretonMale",   false},
    {"Imperial", "imperialfemale", "ImperialMale", false},
    {"Nord",     "NordFemale",     "NordMale",     false},
    {"Redguard", "redguardfemale", "RedguardMale", false},
    {"Altmer",   "highelffemale",  "HighElfMale",  true},
    {"Dunmer",   "darkelffemale",  "DarkElfMale",  true},
    {"Bosmer",   "woodelffemale",  "WoodElfMale",  true},
    {"Orsimer",  "femaleorc",      "OrcMale",      true},
}};

struct SpecialScanDef {
    const char* label;
    const char* sub;
};

constexpr std::array<SpecialScanDef, 6> kFemaleSpecials = {{
    {"Asian",         "AsianFemale"},
    {"Elder",         "FemaleOld"},
    {"Dremora",       "DremoraFemale"},
    {"Afflicted",     "AfflictedFemale"},
    {"Vampire Beast", "VampireBeastFemale"},
    {"Vampire Body",  "VampireFemale"},
}};

constexpr std::array<SpecialScanDef, 7> kMaleSpecials = {{
    {"Asian",         "AsianMale"},
    {"Elder",         "maleold"},
    {"Dremora",       "DremoraMale"},
    {"Afflicted",     "AfflictedMale"},
    {"Snow Elf",      "SnowMale"},
    {"Vampire Beast", "VampireBeastMale"},
    {"Vampire Body",  "VampireMale"},
}};

constexpr std::array<std::pair<const char*, const char*>, 16> kTeethScanDefs = {{
    {"Bloody",         "Bloody"},
    {"Heavy Bloody",   "Hbloody"},
    {"Crooked",        "Crocked"},
    {"Dremora",        "Dremora"},
    {"Fangs",          "Fangs"},
    {"Gap",            "Gap"},
    {"Gold",           "Gold"},
    {"Heavy Gold",     "Hgold"},
    {"Yellow",         "Yellow"},
    {"Heavy Yellow",   "Hyellow"},
    {"Missing",        "Missing"},
    {"Missing Yellow", "MissingYellow"},
    {"Rotten",         "Rotten"},
    {"Sharp",          "Sharp"},
    {"Toothless",      "Toothless"},
    {"White",          "White"},
}};

struct TrackedNamedNpc {
    const char* plugin;
    const char* formId;
    const char* editorId;
};

// Every named/boss NPC that may be targeted by an npcFormID rule (for non-unique-voiced
// NPCs, plus generic Master Vampires for FaceGen/SPID safety). Unique-voiced NPCs such as
// Harkon, Gelebor, Vyrthur, Serana, Valerica, Maven, Delphine, Astrid, Ulfric, etc. are
// matched via voiceType/faction so OSkin's own native ownTexturesGetSkins handles them.
constexpr std::array<TrackedNamedNpc, 64> kTrackedNamedNpcs = {{
    // Named male vampire dungeon bosses (generic voice types)
    {"Skyrim.esm",     "05B830", "dunBloodletThroneVampireBoss"},  // Vighar
    {"Skyrim.esm",     "08BB91", "dunMovarthVampireBoss"},         // Movarth Piquine ("Master Vampire")
    // Named mortal-race hidden vampires (non-unique voice types)
    {"Skyrim.esm",     "0135E6", "Alva"},
    {"Skyrim.esm",     "01367B", "Hern"},
    {"Skyrim.esm",     "01367C", "Hert"},
    {"Skyrim.esm",     "0132AA", "SybilleStentor"},
    {"Skyrim.esm",     "0274A0", "MS14LaeletteVampire"},
    // Rich gold teeth (non-unique voice)
    {"Skyrim.esm",     "013BBF", "Nazeem"},
    // Named female head-age overrides (non-unique voices)
    {"Skyrim.esm",     "019959", "Borgakh"},
    {"Skyrim.esm",     "048C2F", "dunDarklightIllia"},
    {"Skyrim.esm",     "037E04", "LeonaraArius"},
    {"Skyrim.esm",     "013297", "Lisette"},
    {"Skyrim.esm",     "047CAD", "Luaffyn"},
    {"Skyrim.esm",     "01A6D7", "Ria"},
    {"Skyrim.esm",     "01361F", "Seren"},
    {"Skyrim.esm",     "013476", "Sigrid"},
    {"Skyrim.esm",     "0132AB", "Taarie"},
    {"Skyrim.esm",     "0133BC", "Uaile"},
    {"Skyrim.esm",     "01327A", "VittoriaVici"},
    {"Dawnguard.esm",  "003363", "DLC1FuraBloodmouth"},
    {"Dragonborn.esm", "018FA9", "DLC2SVMorwen"},
    {"Skyrim.esm",     "01335F", "Haelga"},
    {"Skyrim.esm",     "013267", "Safia"},
    {"Dragonborn.esm", "018FBD", "DLC2SVEdla"},
    // Generic Master Vampires (Male & Female) - checked in case a custom-skin boss mod replaces them
    {"Skyrim.esm",     "03383E", ""}, {"Skyrim.esm",     "03383F", ""},
    {"Skyrim.esm",     "033851", ""}, {"Skyrim.esm",     "033852", ""},
    {"Skyrim.esm",     "046283", ""},
    {"Dawnguard.esm",  "00282A", ""}, {"Dawnguard.esm",  "00282B", ""},
    {"Dawnguard.esm",  "002831", ""}, {"Dawnguard.esm",  "002832", ""},
    {"Dawnguard.esm",  "002833", ""}, {"Dawnguard.esm",  "002834", ""},
    {"Dawnguard.esm",  "002835", ""}, {"Dawnguard.esm",  "006343", ""},
    {"Dawnguard.esm",  "00996C", ""}, {"Dawnguard.esm",  "00F4FF", ""},
    {"Dawnguard.esm",  "014C7C", ""},
    {"Skyrim.esm",     "033883", ""}, {"Skyrim.esm",     "033884", ""},
    {"Skyrim.esm",     "033885", ""}, {"Skyrim.esm",     "033886", ""},
    {"Skyrim.esm",     "033887", ""}, {"Skyrim.esm",     "033888", ""},
    {"Skyrim.esm",     "033929", ""}, {"Skyrim.esm",     "03392D", ""},
    {"Skyrim.esm",     "03392E", ""}, {"Skyrim.esm",     "03392F", ""},
    {"Dawnguard.esm",  "00282C", ""}, {"Dawnguard.esm",  "00282D", ""},
    {"Dawnguard.esm",  "00282E", ""}, {"Dawnguard.esm",  "00282F", ""},
    {"Dawnguard.esm",  "002830", ""},
    {"Dawnguard.esm",  "017F8A", ""}, {"Dawnguard.esm",  "017F8B", ""},
    {"Dawnguard.esm",  "017F8C", ""}, {"Dawnguard.esm",  "017F8D", ""},
    {"Dawnguard.esm",  "017F8E", ""}, {"Dawnguard.esm",  "017F8F", ""},
    {"Dawnguard.esm",  "017F90", ""}, {"Dawnguard.esm",  "017F91", ""},
    {"Dawnguard.esm",  "017F92", ""},
}};

std::string TrimAscii(std::string_view sv) {
    std::size_t start = 0;
    while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start]))) ++start;
    std::size_t end = sv.size();
    while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1]))) --end;
    return std::string(sv.substr(start, end - start));
}

std::string NormalizeHexFormId6(std::string_view raw) {
    std::string s = TrimAscii(raw);
    if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s.erase(0, 2);
    }
    // Strip leading zeros, then left-pad to 6 uppercase hex digits (keep last 6 if 8-digit load-order FormID).
    std::string hex;
    hex.reserve(s.size());
    for (unsigned char c : s) {
        if (!std::isxdigit(c)) return {};
        hex.push_back(static_cast<char>(std::toupper(c)));
    }
    if (hex.empty()) return {};
    if (hex.size() > 6) {
        hex = hex.substr(hex.size() - 6);
    }
    if (hex.size() < 6) {
        hex.insert(0, 6 - hex.size(), '0');
    }
    return hex;
}

fs::path FindChildFileCI(const fs::path& parent, std::string_view targetName) {
    std::error_code ec;
    if (parent.empty() || !fs::is_directory(parent, ec)) return {};
    const std::string targetLow = ToLowerAscii(targetName);
    for (const auto& entry : fs::directory_iterator(parent, fs::directory_options::skip_permission_denied, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        if (ToLowerAscii(PathToUtf8(entry.path().filename())) == targetLow) {
            return parent / entry.path().filename();
        }
    }
    return {};
}

bool IsSkinTexturePathCustom(std::string_view rawPath) {
    std::string p = ToLowerAscii(rawPath);
    std::replace(p.begin(), p.end(), '/', '\\');
    while (!p.empty() && p.front() == '\\') p.erase(p.begin());
    if (p.rfind("data\\", 0) == 0) p.erase(0, 5);
    if (p.rfind("textures\\", 0) == 0) p.erase(0, 9);
    if (!EndsWithCI(p, ".dds")) return false;

    const auto slashPos = p.find_last_of('\\');
    const std::string_view fileName = (slashPos == std::string::npos) ? std::string_view(p) : std::string_view(p).substr(slashPos + 1);

    // Only inspect actual head/body/hands/mouth skin maps — never eyes, hair, brows, beards,
    // tint masks, scars, or detail maps (which face-mesh overhauls like Pandorable customize
    // while intentionally inheriting vanilla/RSV skin textures).
    const bool looksLikeSkin =
        fileName.find("head") != std::string_view::npos ||
        fileName.find("body") != std::string_view::npos ||
        fileName.find("hand") != std::string_view::npos ||
        fileName.find("mouthhuman") != std::string_view::npos;
    if (!looksLikeSkin) return false;

    constexpr std::array<std::string_view, 16> kNonSkinTokens = {
        "detail", "tint", "brow", "beard", "hair", "scalp", "eye", "lash",
        "scar", "freckle", "frekle", "makeup", "warp", "cubemap", "mask", "age40",
    };
    for (const auto tok : kNonSkinTokens) {
        if (fileName.find(tok) != std::string_view::npos) return false;
    }
    if (fileName.find("age50") != std::string_view::npos || fileName.find("rough") != std::string_view::npos) {
        return false;
    }

    constexpr std::array<std::string_view, 29> kVanillaSkinPrefixes = {
        "actors\\character\\male\\",
        "actors\\character\\female\\",
        "actors\\character\\nord\\",
        "actors\\character\\nordmale\\",
        "actors\\character\\nordfemale\\",
        "actors\\character\\breton\\",
        "actors\\character\\bretonmale\\",
        "actors\\character\\bretonfemale\\",
        "actors\\character\\imperial\\",
        "actors\\character\\imperialmale\\",
        "actors\\character\\imperialfemale\\",
        "actors\\character\\redguard\\",
        "actors\\character\\redguardmale\\",
        "actors\\character\\redguardfemale\\",
        "actors\\character\\highelf\\",
        "actors\\character\\highelfmale\\",
        "actors\\character\\highelffemale\\",
        "actors\\character\\darkelf\\",
        "actors\\character\\darkelfmale\\",
        "actors\\character\\darkelffemale\\",
        "actors\\character\\woodelf\\",
        "actors\\character\\woodelfmale\\",
        "actors\\character\\woodelffemale\\",
        "actors\\character\\orc\\",
        "actors\\character\\orcmale\\",
        "actors\\character\\femaleorc\\",
        "actors\\character\\mouth\\",
        "actors\\character\\rsv\\",
        "actors\\character\\character assets\\",
    };
    for (const auto prefix : kVanillaSkinPrefixes) {
        if (p.rfind(prefix, 0) == 0) return false;
    }
    if (p.rfind("actors\\character\\elder", 0) == 0 ||
        p.rfind("actors\\character\\maleold\\", 0) == 0 ||
        p.rfind("actors\\character\\femaleold\\", 0) == 0 ||
        p.rfind("actors\\character\\facegendata\\", 0) == 0) {
        return false;
    }

    // Any remaining head/body/hands/mouth skin texture outside vanilla folders is a custom skin!
    return true;
}

bool FaceGenNifHasCustomSkin(const fs::path& nifPath) {
    std::error_code ec;
    const auto sz = fs::file_size(nifPath, ec);
    if (ec || sz == 0 || sz > 16u * 1024u * 1024u) return false;

    std::ifstream ifs(nifPath, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::string buf(static_cast<std::size_t>(sz), '\0');
    ifs.read(buf.data(), static_cast<std::streamsize>(sz));
    if (!ifs.good() && !ifs.eof()) return false;

    // Scan printable ASCII runs for .dds paths (NIF BSShaderTextureSet strings are plain ASCII).
    std::size_t i = 0;
    while (i < buf.size()) {
        while (i < buf.size() && (static_cast<unsigned char>(buf[i]) < 0x20 || static_cast<unsigned char>(buf[i]) > 0x7E)) {
            ++i;
        }
        const std::size_t start = i;
        while (i < buf.size() && static_cast<unsigned char>(buf[i]) >= 0x20 && static_cast<unsigned char>(buf[i]) <= 0x7E) {
            ++i;
        }
        const std::size_t len = i - start;
        if (len >= 8) {
            const std::string_view run(buf.data() + start, len);
            if (EndsWithCI(run, ".dds") && IsSkinTexturePathCustom(run)) {
                return true;
            }
        }
    }
    return false;
}

bool TryParsePluginFormToken(std::string_view tok, std::string& outKey) {
    const std::string t = TrimAscii(tok);
    if (t.empty()) return false;
    // Form 1: "Skyrim.esm|0x0132AA" or "Skyrim.esm|0132AA" (SkyPatcher)
    if (const auto pipePos = t.find('|'); pipePos != std::string::npos) {
        const std::string plug = TrimAscii(std::string_view(t).substr(0, pipePos));
        const std::string fid = NormalizeHexFormId6(std::string_view(t).substr(pipePos + 1));
        if (!plug.empty() && !fid.empty()) {
            outKey = MakeNpcKey(plug, fid);
            return true;
        }
    }
    // Form 2: "0x0132AA~Skyrim.esm" (SPID)
    if (const auto tildePos = t.find('~'); tildePos != std::string::npos) {
        const std::string fid = NormalizeHexFormId6(std::string_view(t).substr(0, tildePos));
        const std::string plug = TrimAscii(std::string_view(t).substr(tildePos + 1));
        if (!plug.empty() && !fid.empty()) {
            outKey = MakeNpcKey(plug, fid);
            return true;
        }
    }
    return false;
}

}  // namespace

std::string MakeNpcKey(std::string_view plugin, std::string_view formIdHex) {
    const std::string normFid = NormalizeHexFormId6(formIdHex);
    return ToLowerAscii(TrimAscii(plugin)) + "|" + normFid;
}

std::set<std::string> ScanCustomOverhauledNpcs(const fs::path& dataDir) {
    std::set<std::string> detected;
    std::error_code ec;
    if (dataDir.empty() || !fs::is_directory(dataDir, ec)) return detected;

    // Build lookup tables for tracked NPCs
    std::set<std::string> trackedKeys;
    std::unordered_map<std::string, std::string> editorIdToKey;
    for (const auto& npc : kTrackedNamedNpcs) {
        const std::string key = MakeNpcKey(npc.plugin, npc.formId);
        trackedKeys.insert(key);
        if (npc.editorId && npc.editorId[0] != '\0') {
            editorIdToKey[ToLowerAscii(npc.editorId)] = key;
        }
    }

    auto recordToken = [&](std::string_view rawTok) {
        std::string tok = TrimAscii(rawTok);
        if (tok.empty() || tok.front() == '-') return;
        std::string parsedKey;
        if (TryParsePluginFormToken(tok, parsedKey)) {
            if (trackedKeys.contains(parsedKey)) detected.insert(parsedKey);
            return;
        }
        const std::string low = ToLowerAscii(tok);
        if (auto it = editorIdToKey.find(low); it != editorIdToKey.end()) {
            detected.insert(it->second);
        }
    };

    // 1. Loose FaceGen NIF inspection (Data\meshes\actors\character\facegendata\facegeom\<Plugin>\00<FormID>.nif)
    if (const auto fgRoot = ResolveSubpathCI(dataDir, {"meshes", "actors", "character", "facegendata", "facegeom"}); !fgRoot.empty()) {
        std::unordered_map<std::string, fs::path> pluginDirs;
        for (const auto& npc : kTrackedNamedNpcs) {
            const std::string plugLow = ToLowerAscii(npc.plugin);
            auto it = pluginDirs.find(plugLow);
            if (it == pluginDirs.end()) {
                it = pluginDirs.emplace(plugLow, FindChildDirCI(fgRoot, npc.plugin)).first;
            }
            if (it->second.empty()) continue;

            const std::string nifName = "00" + NormalizeHexFormId6(npc.formId) + ".nif";
            const auto nifPath = FindChildFileCI(it->second, nifName);
            if (!nifPath.empty() && FaceGenNifHasCustomSkin(nifPath)) {
                detected.insert(MakeNpcKey(npc.plugin, npc.formId));
            }
        }
    }

    // 2. Active SkyPatcher NPC visual-style / skin overrides (Data\SKSE\Plugins\SkyPatcher\npc\**\*.ini)
    if (const auto spNpcRoot = ResolveSubpathCI(dataDir, {"SKSE", "Plugins", "SkyPatcher", "npc"}); !spNpcRoot.empty()) {
        for (const auto& entry : fs::recursive_directory_iterator(spNpcRoot, fs::directory_options::skip_permission_denied, ec)) {
            if (!entry.is_regular_file(ec) || !EndsWithCI(PathToUtf8(entry.path().filename()), ".ini")) continue;
            std::ifstream ifs(entry.path());
            if (!ifs.is_open()) continue;
            std::string line;
            while (std::getline(ifs, line)) {
                std::string trimmed = TrimAscii(line);
                if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#') continue;
                if (const auto cPos = trimmed.find_first_of(";#"); cPos != std::string::npos) {
                    trimmed.resize(cPos);
                }
                const std::string low = ToLowerAscii(trimmed);
                const bool modifiesVisuals =
                    low.find("copyvisualstyle=") != std::string::npos ||
                    low.find(":skin=") != std::string::npos ||
                    low.find(":headparts=") != std::string::npos ||
                    low.find(":facetextureset=") != std::string::npos;
                if (!modifiesVisuals) continue;

                const auto filterPos = low.find("filterbynpcs=");
                if (filterPos == std::string::npos) continue;
                const std::size_t valStart = filterPos + 13;
                const auto colonPos = trimmed.find(':', valStart);
                const std::string_view val = (colonPos == std::string::npos)
                    ? std::string_view(trimmed).substr(valStart)
                    : std::string_view(trimmed).substr(valStart, colonPos - valStart);

                std::size_t pos = 0;
                while (pos < val.size()) {
                    const auto comma = val.find(',', pos);
                    const auto piece = (comma == std::string_view::npos) ? val.substr(pos) : val.substr(pos, comma - pos);
                    recordToken(piece);
                    if (comma == std::string_view::npos) break;
                    pos = comma + 1;
                }
            }
        }
    }

    // 3. Active SPID RSVignore rules (Data\*_DISTR.ini)
    for (const auto& entry : fs::directory_iterator(dataDir, fs::directory_options::skip_permission_denied, ec)) {
        if (!entry.is_regular_file(ec) || !EndsWithCI(PathToUtf8(entry.path().filename()), "_distr.ini")) continue;
        std::ifstream ifs(entry.path());
        if (!ifs.is_open()) continue;
        std::string line;
        while (std::getline(ifs, line)) {
            std::string trimmed = TrimAscii(line);
            if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#') continue;
            if (const auto cPos = trimmed.find_first_of(";#"); cPos != std::string::npos) {
                trimmed.resize(cPos);
            }
            const auto eqPos = trimmed.find('=');
            if (eqPos == std::string::npos) continue;
            if (ToLowerAscii(TrimAscii(std::string_view(trimmed).substr(0, eqPos))) != "keyword") continue;

            const std::string rhs = TrimAscii(std::string_view(trimmed).substr(eqPos + 1));
            const auto bar1 = rhs.find('|');
            if (bar1 == std::string::npos) continue;
            if (ToLowerAscii(TrimAscii(std::string_view(rhs).substr(0, bar1))) != "rsvignore") continue;

            const auto bar2 = rhs.find('|', bar1 + 1);
            const std::string_view filterField = (bar2 == std::string_view::npos)
                ? std::string_view(rhs).substr(bar1 + 1)
                : std::string_view(rhs).substr(bar1 + 1, bar2 - (bar1 + 1));

            std::size_t pos = 0;
            while (pos < filterField.size()) {
                const auto comma = filterField.find(',', pos);
                const auto piece = (comma == std::string_view::npos)
                    ? filterField.substr(pos)
                    : filterField.substr(pos, comma - pos);
                recordToken(piece);
                if (comma == std::string_view::npos) break;
                pos = comma + 1;
            }
        }
    }

    return detected;
}

std::string NormalizeTextureRelPath(const fs::path& texRoot, const fs::path& fullDir) {
    if (fullDir.empty()) return {};

    // Purely lexical relative path: NEVER calls weakly_canonical() / GetFinalPathNameByHandleW(),
    // which under MO2 USVFS resolves virtual Data\textures\... handles to physical ..\..\mods\<Mod>\textures\... paths.
    fs::path rel = fullDir.lexically_relative(texRoot);
    const bool validLexical = !rel.empty() && PathToUtf8(*rel.begin()) != "..";
    if (!validLexical) {
        // Belt-and-suspenders fallback if fullDir came from a physical MO2 mod path:
        // extract everything after the last "textures" directory component.
        std::vector<fs::path> parts(fullDir.begin(), fullDir.end());
        int lastTexIdx = -1;
        for (int i = 0; i < static_cast<int>(parts.size()); ++i) {
            if (ToLowerAscii(PathToUtf8(parts[static_cast<std::size_t>(i)])) == "textures") {
                lastTexIdx = i;
            }
        }
        if (lastTexIdx < 0 || lastTexIdx + 1 >= static_cast<int>(parts.size())) {
            return {};
        }
        rel.clear();
        for (int i = lastTexIdx + 1; i < static_cast<int>(parts.size()); ++i) {
            rel /= parts[static_cast<std::size_t>(i)];
        }
    }

    std::string s = GenericPathToUtf8(rel);
    if (s == ".") return {};
    std::replace(s.begin(), s.end(), '/', '\\');
    return s;
}

DiscoveredAssets ScanDataTextures(const fs::path& dataDir) {
    DiscoveredAssets out;
    std::error_code ec;

    const fs::path texRoot = FindChildDirCI(dataDir, "textures");
    if (texRoot.empty()) return out;

    // Collect candidate roots: standard Nexus layout first, then ANY OSkin Auto-Convert subfolders.
    struct CandidateRoot {
        fs::path path;
        bool isAutoConvert = false;
        std::string packName;
    };

    std::vector<CandidateRoot> rsvCandidates;
    std::vector<CandidateRoot> teethCandidates;

    if (auto stdRsv = ResolveSubpathCI(texRoot, {"actors", "character", "RSV"}); !stdRsv.empty()) {
        rsvCandidates.push_back({stdRsv, false, {}});
    }
    if (auto stdMouth = ResolveSubpathCI(texRoot, {"actors", "character", "mouth"}); !stdMouth.empty()) {
        teethCandidates.push_back({stdMouth, false, {}});
    }

    std::set<std::string> rawAutoSet;
    if (auto oskinRoot = FindChildDirCI(texRoot, "OSkin"); !oskinRoot.empty()) {
        std::vector<fs::path> oskinChildren;
        for (const auto& entry : fs::directory_iterator(oskinRoot, fs::directory_options::skip_permission_denied, ec)) {
            if (entry.is_directory(ec)) oskinChildren.push_back(entry.path());
        }
        std::sort(oskinChildren.begin(), oskinChildren.end());

        for (const auto& packDir : oskinChildren) {
            const std::string packName = PathToUtf8(packDir.filename());
            if (auto subRsv = ResolveSubpathCI(packDir, {"actors", "character", "RSV"}); !subRsv.empty()) {
                rsvCandidates.push_back({subRsv, true, packName});
                rawAutoSet.insert(packName);
            }
            if (auto subMouth = ResolveSubpathCI(packDir, {"actors", "character", "mouth"}); !subMouth.empty()) {
                teethCandidates.push_back({subMouth, true, packName});
                rawAutoSet.insert(packName);
            }
        }
    }
    out.rawAutoConvertPacks.assign(rawAutoSet.begin(), rawAutoSet.end());

    // 1. Pick Female RSV root (must contain FemaleOld or NordFemale with femalehead.dds)
    fs::path femRootPath;
    for (const auto& c : rsvCandidates) {
        const auto nordF = FindChildDirCI(c.path, "NordFemale");
        const auto oldF = FindChildDirCI(c.path, "FemaleOld");
        if (DirHasDdsFiles(oldF) || DirHasFilenameContaining(nordF, "femalehead")) {
            femRootPath = c.path;
            out.femaleRsvRoot = RelTexPath(texRoot, c.path);
            out.usedAutoConvertFemale = c.isAutoConvert;
            break;
        }
    }

    // 2. Pick Male RSV root (must contain maleold or NordMale with malehead.dds)
    fs::path maleRootPath;
    for (const auto& c : rsvCandidates) {
        const auto nordM = FindChildDirCI(c.path, "NordMale");
        const auto oldM = FindChildDirCI(c.path, "maleold");
        if (DirHasDdsFiles(oldM) || DirHasFilenameContaining(nordM, "malehead")) {
            maleRootPath = c.path;
            out.maleRsvRoot = RelTexPath(texRoot, c.path);
            out.usedAutoConvertMale = c.isAutoConvert;
            break;
        }
    }

    // 3. Pick Teeth RSV root
    fs::path teethRootPath;
    for (const auto& c : teethCandidates) {
        if (DirHasDdsFiles(FindChildDirCI(c.path, "White")) ||
            DirHasDdsFiles(FindChildDirCI(c.path, "Fangs")) ||
            DirHasDdsFiles(FindChildDirCI(c.path, "Rotten"))) {
            teethRootPath = c.path;
            out.teethRsvRoot = RelTexPath(texRoot, c.path);
            out.usedAutoConvertTeeth = c.isAutoConvert;
            break;
        }
    }

    // 4. Shared Female/Male folders
    if (!femRootPath.empty()) {
        const auto sh = FindChildDirCI(femRootPath, "Female");
        if (DirHasDdsFiles(sh)) out.femaleSharedDir = RelTexPath(texRoot, sh);
    }
    if (!maleRootPath.empty()) {
        const auto sh = FindChildDirCI(maleRootPath, "Male");
        if (DirHasDdsFiles(sh)) out.maleSharedDir = RelTexPath(texRoot, sh);
    }

    // 5. Optional Frosty Snow Elf Female folder
    if (auto sf = ResolveSubpathCI(texRoot, {"actors", "character", "SnowElfFemale"}); DirHasDdsFiles(sf)) {
        out.snowElfFemaleDir = RelTexPath(texRoot, sf);
    } else if (!femRootPath.empty()) {
        if (auto sf2 = FindChildDirCI(femRootPath, "SnowFemale"); DirHasDdsFiles(sf2)) {
            out.snowElfFemaleDir = RelTexPath(texRoot, sf2);
        }
    }

    // 6. Race directories & fantasy availability
    for (const auto& r : kRaceScanDefs) {
        if (!femRootPath.empty()) {
            const auto fd = FindChildDirCI(femRootPath, r.fSub);
            if (DirHasDdsFiles(fd)) {
                out.femaleRaceDirs[r.label] = RelTexPath(texRoot, fd);
                if (r.hasFantasy && DirHasFilenameContaining(fd, "fantasy")) {
                    out.femaleHasFantasy[r.label] = true;
                }
            }
        }
        if (!maleRootPath.empty()) {
            const auto md = FindChildDirCI(maleRootPath, r.mSub);
            if (DirHasDdsFiles(md)) {
                out.maleRaceDirs[r.label] = RelTexPath(texRoot, md);
                if (r.hasFantasy && DirHasFilenameContaining(md, "fantasy")) {
                    out.maleHasFantasy[r.label] = true;
                }
            }
        }
    }

    // 7. Special folders
    if (!femRootPath.empty()) {
        for (const auto& sp : kFemaleSpecials) {
            const auto d = FindChildDirCI(femRootPath, sp.sub);
            if (DirHasDdsFiles(d)) out.femaleSpecialDirs[sp.label] = RelTexPath(texRoot, d);
        }
        if (const auto y = FindChildDirCI(femRootPath, "Young"); DirHasDdsFiles(y, true)) {
            out.femaleHeadYoungDir = RelTexPath(texRoot, y);
        }
        if (const auto o = FindChildDirCI(femRootPath, "Old"); DirHasDdsFiles(o, true)) {
            out.femaleHeadOldDir = RelTexPath(texRoot, o);
        }
    }
    if (!maleRootPath.empty()) {
        for (const auto& sp : kMaleSpecials) {
            const auto d = FindChildDirCI(maleRootPath, sp.sub);
            if (DirHasDdsFiles(d)) out.maleSpecialDirs[sp.label] = RelTexPath(texRoot, d);
        }
        if (const auto y = FindChildDirCI(maleRootPath, "Young"); DirHasDdsFiles(y, true)) {
            out.maleHeadYoungDir = RelTexPath(texRoot, y);
        }
        if (const auto o = FindChildDirCI(maleRootPath, "Old"); DirHasDdsFiles(o, true)) {
            out.maleHeadOldDir = RelTexPath(texRoot, o);
        }
    }

    // 8. Teeth folders
    if (!teethRootPath.empty()) {
        for (const auto& [label, sub] : kTeethScanDefs) {
            if (const auto td = FindChildDirCI(teethRootPath, sub); DirHasDdsFiles(td)) {
                out.teethDirs[label] = RelTexPath(texRoot, td);
            }
        }
    }

    // 9. Per-NPC custom-skin overhaul detection (loose FaceGen NIFs, SkyPatcher, SPID RSVignore)
    out.customOverhauledNpcs = ScanCustomOverhauledNpcs(dataDir);

    return out;
}

}  // namespace oskin_rsv
