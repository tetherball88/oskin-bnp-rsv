# OSkin - BnP RSV Plug and Play (`OSkinBnPRSV.dll`)

**Native C++23 SKSE companion plugin that turns [OSkin NG](https://www.nexusmods.com/skyrimspecialedition/mods/199146) into a true 1-click, plug-and-play replacement for *Racial Skin Variance - SPID (BnP RSV)*** — with **zero `.esp` plugins**, **zero Papyrus scripts**, **zero FOMOD**, **zero *Racial Skin Variance - SPID* dependency**, **zero `NiOverride` co-save bloat**, **weight-graded racial & 4-tier class muscles built straight from *BnP - RSV Patch***, and a clean 1-page in-game **SKSE Menu Framework** configurator.

---

## Why `OSkinBnPRSV.dll`?

| Pain Point | Legacy *Racial Skin Variance - SPID* | Raw *OSkin NG* Out of the Box | **`OSkinBnPRSV.dll` (This Mod)** |
| :--- | :--- | :--- | :--- |
| **Installer / Setup** | 79-page FOMOD + `.esp`s + SPID + dozens of NPC exclusion patches | Blank slate ("not plug-and-play"); running `OSkin Auto Convert` merges all 279 BnP RSV files into 1 broken pack | **True 1-Click Install (Zero FOMOD)** — auto-discovers installed BnP/RSV folders in C++ at `kPostLoad` |
| **Runtime Engine** | `.esp` `ARMA` body swaps + Papyrus `ActiveMagicEffect` + `NiOverride` FaceGen string baking | Native C++ (`Load3D` / `FixSkinInstances` + async `.dds` streaming) | **100% Native C++** (`OSkinBnPRSV.dll` + `OSkin.dll`, 0 `.esp`s, 0 Papyrus VM load) |
| **Co-Save & Neck Seams** | Persistent `NiOverride` FaceGen strings baked into `.skse` save; head lags behind body on load | Nothing baked into save; atomic body + head + teeth swap | **Zero save bloat, zero delayed head pop-in** |
| **In-Game Configuration** | Player-only MCM; changing NPC distribution requires re-running a 79-page FOMOD | Low-level 400-rule JSON/EditorID table | **1-Page SKSE Menu Framework UI** with 1-click presets, `0%–100%` sliders, and live hot-reload |
| **Weight & Class Muscles** | Requires 79-page FOMOD + hundreds of `.esp` `ARMA` records (`RSV - Add On - Classes.esp`) + ~6.8 GB installed (4K) duplicated loose `.dds` files | Native C++ weight-stepping, blank out of the box | **Zero-RSV Built-In BnP Weight Curves + 4 Class Tiers** mapped directly from *BnP - RSV Patch*'s official normal maps scaled by actor weight (`0–100`) |
| **NPC Overhauls** *(Bijin, ColdSun, custom-skin)* | Breaks custom faces/bodies unless manual `RSVignore` patches are installed for every overhaul | Automatic C++ custom-path & per-NPC overhaul detection (`ownTexturesGetSkins`) | **Zero exclusion patches needed** |
| **In-Game `K` Dashboard** | Cannot preview or assign skins to NPCs | Only lists manually converted packs | **All 35 complete BnP RSV skins** cleanly listed & assignable to any NPC or Player (**no `OSkin Auto Convert` needed!**) |

---

## Documentation Map

- **[README.md](file:///E:/Skyrim/development/mods/OSkin%20BnP%20RSV%20Dev/README.md)** — Requirements, step-by-step player installation, **what to disable from legacy RSV**, load order, and building from source.
- **[USER_CUSTOMIZATION.md](file:///E:/Skyrim/development/mods/OSkin%20BnP%20RSV%20Dev/USER_CUSTOMIZATION.md)** — **Player & Modder Guide:** Using the in-game SKSE Menu Framework configurator, `SKSE/Plugins/OSkinBnPRSV/config.json` schema reference, drop-in override/custom-race recipes (`01_*.json` & `90_*.json`), and reading `OSkinBnPRSV.log` / `OSkin.log`.
- **[ARCHITECTURE.md](file:///E:/Skyrim/development/mods/OSkin%20BnP%20RSV%20Dev/ARCHITECTURE.md)** — **Technical Reference:** Pure-core C++23 split (`oskin_bnp_rsv_core` vs `OSkinBnPRSV.dll`), `kPostLoad` $\rightarrow$ `kDataLoaded` SKSE lifecycle, USVFS in-place truncation (zero MO2 `Overwrite/` clutter), VFS scanner, zero-copy linked virtual packs, `10..87` per-part rule composition, and Rendezvous-hash (`~w_*`) probability weighting.
- **[CHANGELOG.md](file:///E:/Skyrim/development/mods/OSkin%20BnP%20RSV%20Dev/CHANGELOG.md)** — Release history.

---

## 1. Requirements

### A. Core SKSE Frameworks (Required)
1. **SKSE64** *(supports Skyrim SE `1.5.97`, AE `1.6.x`, and VR via CommonLibVR / Address Library)*
2. **Address Library for SKSE Plugins**
3. **powerofthree's Tweaks** (`po3_Tweaks.dll`) — required by OSkin NG for EditorID matching.
4. **SKSE Menu Framework** (`SKSEMenuFramework.dll`) — hosts both OSkin NG and the **OSkin - BnP RSV** in-game configurator.
5. **OSkin NG - Skin Texture Distributor and Configurator** *(Nexus #199146, v1.1.1+)*
   > **IMPORTANT:** Do **NOT** run `OSkin Auto Convert` on BnP Skin, BnP RSV, or BnP Teeth! `OSkinBnPRSV.dll` links directly to untouched Nexus BnP/RSV folders (while also auto-detecting pre-converted Wabbajack modlists like SEF automatically).

### B. BnP Texture Assets (No *Racial Skin Variance - SPID* Needed!)
1. **BnP - Female Skin** *(Nexus #65274)* &/or **BnP - Male Skin** *(Nexus #65402)* — install the **Replacer + Player** version matching your body mesh (`CBBE 3BA`, `BHUNP`, `HIMBO / SOS Full`, `The New Gentleman`).
2. **BnP - RSV Patch** *(Nexus #102667)* — install the **Female** and/or **Male** main files (plus any `.sk` update/fix file on that page). Pick whichever visual art styles you like in its FOMOD (*Frostnip, Tanlines, Scars, Silver/Gold Altmer, Spring/Autumn Bosmer, Red/Grey Dremora, Monster Vampire markings*). **This already includes BnP's official muscle normal maps (Skinny, Smooth, Fit, and Muscular steps) — you do NOT need *Racial Skin Variance - SPID* at all!**
3. *(Optional)* **BnP - Teeth Overhaul** + **BnP Teeth RSV Patch** *(Nexus #84288)* — auto-detected for 16-type teeth distribution.
4. *(Optional)* **Frosty Snow Elf Skin Renewal** *(Nexus #103897)* — auto-detected for modded female Snow Elf NPCs.

---

## 2. Step-by-Step Installation & Migrating From Legacy RSV

### Step 1: Install BnP Base Skins & *BnP - RSV Patch*
Install them normally in MO2 or Vortex. **Do not run `OSkin Auto Convert`.**

### Step 2: Completely Uninstall Legacy *Racial Skin Variance - SPID* & Old RSV Patches
You do **not** need *Racial Skin Variance - SPID*, its 79-page FOMOD, its SPID `*_DISTR.ini` files, or any of its `.esp` plugins:
1. **Uninstall / disable `Racial Skin Variance - SPID`** completely in your mod manager *(frees ~6.8 GB installed on disk for the 4K version of duplicated loose `.dds` files and eliminates its `.esp`s, Papyrus scripts, and SPID files in one click!)*.
   *(If a legacy RSV `.esp` is ever left active, `OSkinBnPRSV.dll` detects it at runtime and displays a red conflict banner at the top of the in-game configurator!)*
2. **Uninstall / disable obsolete third-party RSV patches:**
   Remove **Official RSV Patch Hub**, Bijin/Pandorable/ColdSun `*_RSVExclusions_DISTR.ini` mods, standalone `RSV all female young`, and standalone `RSV - Teeth Variance` INI-only mods.
3. **Mid-Save Migration Note:**
   New games are 100% plug-and-play. If migrating an *existing save* that had `Racial Skin Variance - SPID.esp` active, open RSV's MCM inside a small interior cell, run **Uninstall / Shutdown**, and save once *before* uninstalling *Racial Skin Variance - SPID* so RSV clears its old baked `NiOverride` FaceGen strings.

### Step 3: Recommended Mod Priority Order (Top $\rightarrow$ Bottom)
1. Body Mesh Mods (*CBBE 3BA / BHUNP*, *HIMBO*, *The New Gentleman / SOS*)
2. *BnP - Female Skin (Replacer + Player)*
3. *BnP - Female Skin (RSV Patch)* (+ any BnP RSV `.sk` fix)
4. *BnP - Male Skin (Replacer + Player)*
5. *BnP - Male Skin (RSV Patch)*
6. *(Optional)* *Frosty Snow Elf Skin Renewal*
7. *(Optional)* *BnP - Teeth Overhaul* + *BnP Teeth RSV Patch*
8. *OSkin NG - Skin Texture Distributor and Configurator*
9. **OSkin - BnP RSV Plug and Play** *(Loaded AFTER OSkin NG)*

---

## 3. In-Game Usage

- **Automatic Out-of-the-Box Distribution:** On first launch, `OSkinBnPRSV.dll` automatically generates and applies the **Classic RSV Preset** (*all 8 racial skins + weight-graded body normals, Elders/Dremora/Afflicted/Snow Elves/Tribal Werebears, `10%` Akaviri, Class + `10%` Fantasy Mer, Boss + `10%` Vampire Beast, all 4 Class Muscle tiers scaled by actor weight, Lore Voice Age Head Normals for both sexes, BnP Teeth Variance, Babette/Child Race exclusions, and Custom Overhaul Protection*).
- **Customizing Distribution In-Game:** Open **SKSE Menu Framework** $\rightarrow$ **OSkin - BnP RSV** $\rightarrow$ **Configurator** to switch between **5 quick presets** (*Classic RSV*, *Lore-Friendly*, *Young Females*, *High Fantasy*, *Pure Racial*), drag `0%–100%` sliders, toggle tiers, and click **Save & Update OSkin Rules** (then click **Reload config** in OSkin's menu to apply live to nearby NPCs without restarting Skyrim!).
- **Manual Skin Preview & Per-NPC Assignment:** Target any NPC (or look at nothing for your Player) and press **`K`** to preview and assign any of the **35 clean BnP RSV skins** in OSkin's 3D free-cam studio.

> **NOTE — OSkin Settings & Compatibility:**
> This mod ships plug-and-play defaults in `SKSE/Plugins/OSkin/OSkin_Settings.json` (`blacklistedSkinsShowInMenu: false`, `disableSkinDistribution: "all"`, `ownTexturesGetSkins: false`, `excludedNpcsGetSkins: false`, `playerFollowsRules: false`) and **never resets `OSkin_Settings.json` on game launch**:
> - Any global setting you change in OSkin's own **`K` menu → Settings** tab persists permanently across launches (and our menu syncs its *Protect Custom-Texture NPC Overhauls* and *Player Follows Rules* checkboxes from `OSkin_Settings.json` on startup).
> - When you explicitly toggle *Protect Custom-Texture NPC Overhauls* or *Player Follows Rules* in our SKSE Menu Framework menu and click **Save**, `OSkinBnPRSV.dll` patches **only** that specific key inside `OSkin_Settings.json` — preserving every other OSkin setting (`menuHotkey`, `disableSkinDistribution`, `blacklistedSkinsShowInMenu`, `excludedNpcsGetSkins`, etc.).
> - If another mod overrides `OSkin_Settings.json`, `OSkinBnPRSV.dll` never resets it on boot (just keep *Show blacklisted skins in menu* OFF so internal helper mixes don't clutter the `K` menu).
> - Do **not** hand-edit `BnP_RSV_AutoPacks.json` or `50_BnP_RSV_AutoRules.json` (both are regenerated on boot).
> - **100% Safe (Never Overwritten):** Manual per-NPC skins & mixes picked in OSkin's `K` menu (`OSkin_Ingame.json`), any other OSkin skin packs, and separate include files in `oskin_includes/` (`01_*.json`–`49_*.json` override above our rules; `60_*.json`–`99_*.json` extend below them).

---

## 4. Building From Source & Running Unit Tests

### Prerequisites
- Visual Studio 2022 (MSVC C++23 toolset + bundled `cmake` & `vcpkg`)
- `COMMONLIB_SSE_FOLDER` pointing to MIT `CommonLibVR` (defaults to `E:/Skyrim/development/mods/_Sources/CommonLibVR`)

### Build DLL + Run Native Pure-C++ Unit Tests
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-build-and-test/scripts/build-and-test.ps1" -Target all
```
This runs:
1. Pure-core header hygiene verification (ensuring `SKSE_Source/core/` and `SKSE_Source/tests/` have zero `RE/`, `SKSE/`, or `Windows.h` dependencies).
2. `oskin_bnp_rsv_tests.exe` — native unit tests covering `UserConfig` serialization, USVFS-safe standard & Auto-Convert folder discovery, Vampire-before-Class-Muscle priority ordering, Rendezvous-hash weighted mix generation, single-sex zero-dangling-reference guarantees, and USVFS in-place file truncation.
3. `OSkinBnPRSV.dll` compilation and post-build deployment to `SKSE/Plugins/OSkinBnPRSV.dll`.
