# OSkin - BnP RSV Plug and Play — Technical Architecture (`OSkinBnPRSV.dll`)

This document describes the internal C++23 architecture of **`OSkinBnPRSV.dll`**, how it coordinates with **`OSkin.dll`** across the SKSE load lifecycle, how it avoids Mod Organizer 2 `Overwrite/` pollution under USVFS, and how its rule generator models BnP + RSV distribution inside OSkin NG's C++ engine.

---

## 1. Repository & Target Architecture

`SKSE_Source/` is split into two strictly separated CMake targets so 100% of VFS discovery, configuration serialization, and OSkin JSON generation can be unit-tested natively in milliseconds without launching Skyrim:

```text
SKSE_Source/
├── core/                                      # Target 1: oskin_bnp_rsv_core (Pure C++23 static lib)
│   ├── include/oskin_rsv/
│   │   ├── Config.h                           # UserConfig data model, presets & JSON persistence
│   │   ├── VfsScanner.h                       # DiscoveredAssets & USVFS-safe Data\textures\ scanner
│   │   └── OSkinJsonGenerator.h               # Pure bundle generator + USVFS in-place file writer
│   └── src/
│       ├── Config.cpp
│       ├── VfsScanner.cpp
│       └── OSkinJsonGenerator.cpp
├── tests/                                     # Target 2: oskin_bnp_rsv_tests (Native CLI unit test suite)
│   └── test_main.cpp
├── include/
│   ├── SKSEMenuFramework.h                    # SKSE Menu Framework public C ABI header
│   └── SKSEMenuFrameworkCompat.h              # Clean C++ wrapper around ImGuiMCP
├── src/                                       # Target 3: OSkinBnPRSV.dll (SKSE runtime + ImGui UI)
│   ├── PluginController.h / .cpp              # Thread-safe singleton orchestrating kPostLoad & kDataLoaded
│   └── MenuUI.h / .cpp                        # 1-page SKSE Menu Framework "OSkin - BnP RSV" configurator
└── plugin.cpp                                 # SKSEPlugin_Load entrypoint & spdlog initialization
```

**Header Hygiene Invariant:** `build-and-test.ps1` enforces at build time that no file under `core/` or `tests/` ever `#include`s `RE/*`, `SKSE/*`, `Windows.h`, `PCH.h`, or `SKSEMenuFramework*`.

---

## 2. SKSE Boot Lifecycle & Coordination With `OSkin.dll`

Reverse-engineering `OSkin.dll` v1.1.1 (`OSkin.pdb` & `OSkin.log`) established its exact initialization sequence:
1. **`SKSEPlugin_Load`:** `OSkin.dll` registers its SKSE messaging listener (`<1 ms`). It does **not** touch `Data\textures\` or `Data\SKSE\Plugins\OSkin\` yet.
2. **`kPostLoad`:** `OSkin.dll` exchanges C++ plugin interfaces with `OBody.dll` and `skee64.dll` (RaceMenu). Still zero pack or config disk reads.
3. **`kDataLoaded`:** After all BSAs and plugins mount, `OSkin.dll` runs `Skin::Packs::Scan()` (reading `Data\SKSE\Plugins\OSkin\oskin_packs\*.json`) followed immediately by `ConfigLoader` (reading `OSkin_Settings.json` and `oskin_includes\*.json` in alphabetical order).

`OSkinBnPRSV.dll` exploits this exact window:

```mermaid
sequenceDiagram
    participant SKSE as SKSE64 Loader
    participant RSV as OSkinBnPRSV.dll
    participant VFS as Data\ (USVFS / Disk)
    participant OSkin as OSkin.dll
    participant SMF as SKSEMenuFramework.dll

    SKSE->>RSV: SKSEPlugin_Load()
    RSV->>SMF: MenuUI::RegisterMenu("OSkin - BnP RSV")
    SKSE->>RSV: MessagingInterface::kPostLoad
    RSV->>VFS: LoadUserConfig("SKSE/Plugins/OSkinBnPRSV/config.json")
    RSV->>VFS: ScanDataTextures("Data/textures/...")
    RSV->>VFS: WriteOSkinBundleToData() (in-place truncation if changed)
    Note over RSV,VFS: Completes in ~3–8 ms — 20–30s BEFORE kDataLoaded!
    SKSE->>OSkin: MessagingInterface::kDataLoaded
    OSkin->>VFS: Skin::Packs::Scan() -> reads BnP_RSV_AutoPacks.json
    OSkin->>VFS: ConfigLoader -> reads OSkin_Settings.json & 50_BnP_RSV_AutoRules.json
    SKSE->>RSV: MessagingInterface::kDataLoaded
    RSV->>RSV: Check GetModuleHandleW("OSkin.dll") & TESDataHandler for legacy RSV*.esp conflicts
```

Because `PluginController::OnPostLoad()` finishes writing all three target JSON files during `kPostLoad`, `OSkin.dll` always sees a 100% up-to-date, machine-tailored pack and rule bundle on the very first boot—even when the user installs, removes, or updates BnP texture mods or BodySlide preset packs between sessions.

---

## 3. USVFS In-Place File Strategy (Zero MO2 `Overwrite/` Clutter)

Mod Organizer 2's virtual filesystem (**USVFS**) has two well-known behaviors when an SKSE `.dll` writes files under `Data\`:
1. Creating a **brand-new** filename that does not exist in any active MO2 mod routes that file into MO2's `Overwrite\` folder.
2. Modifying an **already-existing** file mapped from an active MO2 mod updates that file **in place** inside the owning mod's folder (and avoids OSkin's mid-run new-file visibility limitation).

To guarantee zero `Overwrite\` pollution and reliable live `Reload config` updates:
- The release archive ships three valid pre-existing JSON files inside `OSkin - BnP RSV Plug and Play`:
  - `SKSE/Plugins/OSkin/OSkin_Settings.json`
  - `SKSE/Plugins/OSkin/oskin_packs/BnP_RSV_AutoPacks.json`
  - `SKSE/Plugins/OSkin/oskin_includes/50_BnP_RSV_AutoRules.json`
- `WriteFileInPlaceIfChanged()` in `OSkinJsonGenerator.cpp` first compares the newly generated JSON string byte-for-byte against the existing file on disk:
  - If identical, **no disk write occurs at all** (`packsFileUpdated = false`, preserving timestamps).
  - If changed, it opens the existing path directly with `std::ios::out | std::ios::trunc | std::ios::binary` (rather than `temp-file + rename`, which USVFS treats as a new file creation!) so USVFS mutates the mod's file cleanly in place.
- User settings (`SKSE/Plugins/OSkinBnPRSV/config.json`) are intentionally **not** shipped in the release zip so upgrading the mod never overwrites a player's saved preferences.

---

## 4. Dynamic VFS Asset Discovery & Zero-Copy Virtual Packs (`VfsScanner.cpp`)

`ScanDataTextures(dataDir)` performs case-insensitive directory discovery across two layouts simultaneously:
1. **Standard Nexus Layout (Preferred — Zero `OSkin Auto Convert` Required):**
   - `Data\textures\actors\character\RSV\<Subfolder>`
   - `Data\textures\actors\character\mouth\<Subfolder>`
   - `Data\textures\actors\character\SnowElfFemale` *(optional Frosty Snow Elf Skin Renewal)*
2. **Any `OSkin Auto Convert` Layout (Pre-Converted Modlists like SEF):**
   - Scans every directory under `Data\textures\OSkin\<AnyPackName>\` for nested `actors\character\RSV` or `actors\character\mouth` trees—working automatically even if the user gave their converted mod a custom folder name.
   - Records every raw Auto-Convert container name in `DiscoveredAssets::rawAutoConvertPacks` and adds them to `blacklistedSkinsFromRandomDistribution` so raw 279-texture mega-packs never clutter OSkin's `K` menu.

### Virtual Linked Pack Construction (`BnP_RSV_AutoPacks.json`)
- **Only Installed Folders Are Emitted:** Each pack (`RSV Nord (F)`, `RSV Muscle - Full 2 (M)`, `RSV Teeth - White`, etc.) is only written to `BnP_RSV_AutoPacks.json` if its `.dds` directory actually exists on disk, and every rule calls `hasPack(...)` before referencing a pack. Single-sex installs, no-teeth installs, and partial installs produce **zero** missing-folder or missing-pack warnings in `OSkin.log`.
- **Zero-RSV Built-In BnP Muscle Ladder:** `BnP - RSV Patch` already ships 8–9 distinct official BnP body muscle normal maps across its race folders (`Bosmer` Skinny, `Asian` Smooth, `Breton` Soft, `Dunmer`/`Altmer`/`Imperial`/`SnowMale` Fit 1–4, `Redguard`/`Nord`/`Orsimer` Full 1–3). `OSkinJsonGenerator.cpp` emits hidden body-normal-only virtual packs for each step (hiding `head*_msn.dds`, diffuse, specular, and fantasy maps via `"keys"` so racial face normals never leak) and drives both Class Muscles (`51..55`) and per-race weight curves (`80..87`) using contiguous `"weight": [lo, hi]` bands across `[0, 100]`.
- **Zero-Warning `variant` & `keys` Remapping:**
  - Mer folders (`highelffemale`, `darkelffemale`, `woodelffemale`, `femaleorc`, and male equivalents) contain both standard and `*fantasy*` `.dds` files. Standard Mer packs map `*fantasy*.dds` to `""` in `"keys"`; Fantasy Mer packs set `"variant": "fantasy"` and map plain non-fantasy counterparts to `""`.
  - Race-specific head normals are remapped so Nord age normals target `female\femalehead_msn.dds` / `male\malehead_msn.dds` and Orc age normals target `femaleorc\femaleheadorc_msn.dds` / `orcmale\maleheadorc_msn.dds`.

---

## 5. Per-Part Rule Ladder & Rendezvous-Hash Probability Weighting (`OSkinJsonGenerator.cpp`)

`OSkin.dll` merges `oskin_includes/*.json` alphabetically (placing `50_BnP_RSV_AutoRules.json` cleanly in the middle at slot `50` so user files named `01_*.json`..`49_*.json` can override above it and `60_*.json`..`99_*.json` can extend below it) and evaluates rules **top-to-bottom, first-match-wins per skin part**:

```mermaid
flowchart TD
    A["10..15: Special Full-Skin Races & Vampire Bosses\n(ElderRace, Snow Elves + Gelebor/Vyrthur, Dremora, Afflicted, Master/Ancient/Nightlord Bosses)\nLocks WHOLE SKIN"] --> B["20..29: BnP Teeth Ladder (parts: ['teeth'])\nOrcs/Beasts default -> Dremora -> Bosmer Sharp -> Vampires -> Nazeem/Maven Gold -> Elders/Beggars -> Drunks -> Bandits -> Young/Nobles -> Regular Folks"]
    B --> C["30..33: Class / 100% Fantasy Mer\n(Altmer/Dunmer Mages, Bosmer Rogues/Archers, Orc Warriors/Guards)\nLocks remaining WHOLE SKIN so Fantasy normals stay intact"]
    C --> D["40..47: Racial Vampires\n(Named Human-Race Vampires + Volkihar Faction + Vampire Keyword)\nLocks Pale Smooth Vampire Body + Racial Head / N% Vampire Beast BEFORE Class Muscles"]
    D --> E["51..55: Class Body Muscularity Normals (parts: ['normal'])\nBnP Built-In Ladder + Weight Bands: 51 Skinny -> 52 Smooth -> 54 Muscular (3 bands) -> 55 Fit (3-4 bands)"]
    E --> F["60..61: Head Age Normals (parts: ['headNormal'])\nFemales (All Young Smooth OR Lore Voices + 29 Named Women) & Males (Voices + 30 Unique-Voiced Men)"]
    F --> G["80..87: Base Mortal Races\n(Breton, Imperial, Nord, Redguard + N% Akaviri; Altmer, Dunmer, Bosmer, Orsimer + N% Fantasy; 4-band per-race weight curves via SkinMix)"]
```

### Stateless Rendezvous Hashing & `~w_*` Weighted Mixes
In `OSkin.dll` (`PickRuleSkin`), candidate selection from `"skins"` uses a stateless **64-bit Rendezvous Hash**:
$$\text{Score}(S) = \text{SplitMix64}\big(\text{FNV1a}(\text{ActorSeed},\ \text{RuleName},\ S)\big)$$
Because duplicate string entries produce identical hashes, repeating `"RSV Imperial (F)"` 9 times does **not** weight probabilities. `BuildWeightedPool()` reduces integer weights by $\gcd(w_1, \dots, w_k)$ and generates distinct hidden `SkinMix` entries (`"~w_race_imperial_f_RSV Imperial (F)_2": {"base": "RSV Imperial (F)"}`), giving exact `0%–100%` slider ratios while always resolving `SkinMix` fields directly to real `Pack` names (never chaining mix-to-mix).

### Schema Hygiene
- `OSkin_Settings.json` holds all global settings (`disableSkinDistribution: "all"`, `playerFollowsRules`, `ownTexturesGetSkins`, `excludedNpcsGetSkins`, `blacklistedSkinsShowInMenu`, plus preserving any custom user `menuHotkey` from an existing `OSkin_Settings.json`).
- `50_BnP_RSV_AutoRules.json` contains **only** `skinRules`, `skinMixes`, and `blacklistedSkinsFromRandomDistribution`, ensuring **zero** `ConfigLoader.cpp:414` warnings in `OSkin.log`.
