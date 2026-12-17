# OSkin - BnP RSV Plug and Play — User & Modder Customization Guide

`OSkinBnPRSV.dll` works out of the box with zero configuration—scanning your installed BnP/RSV textures at startup (`kPostLoad`) and generating tailored OSkin NG rules automatically.

Whenever you want to customize distribution percentages, toggle features, pre-ship a preset for a Wabbajack modlist, or author compatibility/override rules for custom NPCs and modded races, everything is controlled either **in-game via SKSE Menu Framework** or via clean plain-text JSON files.

---

## 1. File Locations Overview

All runtime files live under `Data/` (or inside `OSkin - BnP RSV Plug and Play` in MO2 / Vortex):

| File Path (relative to `Data/`) | Managed By | Purpose |
| :--- | :--- | :--- |
| **`SKSE/Plugins/OSkinBnPRSV.dll`** | Mod Release | Native C++23 SKSE plugin (USVFS-safe texture scanner, JSON generator, SKSE Menu Framework UI). |
| **`SKSE/Plugins/OSkinBnPRSV/config.json`** | User / UI *(created on first boot)* | Your persistent BnP RSV preferences (presets, `0–100%` chances, toggles). Never overwritten when updating the mod! |
| **`SKSE/Plugins/OSkin/OSkin_Settings.json`** | `OSkinBnPRSV.dll` *(in-place)* | Master OSkin NG global settings (`ownTexturesGetSkins`, `playerFollowsRules`, `disableSkinDistribution: "all"`, preserves custom `menuHotkey`). |
| **`SKSE/Plugins/OSkin/oskin_packs/BnP_RSV_AutoPacks.json`** | `OSkinBnPRSV.dll` *(in-place)* | Auto-generated zero-copy virtual pack links for all installed BnP RSV, built-in BnP muscle, head-age, and teeth folders. |
| **`SKSE/Plugins/OSkin/oskin_includes/50_BnP_RSV_AutoRules.json`** | `OSkinBnPRSV.dll` *(in-place)* | Auto-generated top-to-bottom distribution rules (`10..87`), weighted `~w_*` mixes, and hidden helper-pack blacklist. |
| *(Optional User Files: `SKSE/Plugins/OSkin/oskin_includes/01_*.json`)* | **You / Patch Authors** | **High-priority overrides!** Loaded alphabetically *before* `50_BnP_RSV_AutoRules.json` and never touched by `OSkinBnPRSV.dll`. |
| *(Optional User Files: `SKSE/Plugins/OSkin/oskin_includes/90_*.json`)* | **You / Patch Authors** | **Fallback extensions!** Loaded alphabetically *after* `50_BnP_RSV_AutoRules.json` (ideal for custom modded races). |

---

## 2. In-Game Configurator (SKSE Menu Framework)

Open **SKSE Menu Framework** in-game and select **OSkin - BnP RSV $\rightarrow$ Configurator**:

1. **Status & Conflict Banner (Top of Window):**
   - Shows live discovered counts: *Female races, Male races, Class Muscle tiers, Teeth variants*, and active visible packs/rules.
   - Displays a red **CONFLICT** warning if any legacy RSV plugin (`Racial Skin Variance - SPID.esp`, `RSV - Add On - Classes.esp`, etc.) was accidentally left checked in your load order.
2. **1-Click Quick Presets:**
   - **`Classic RSV`** *(Default)*: Authentic upstream RSV defaults — `10%` Akaviri across all 4 human races, Fantasy Mer (by class + `10%` random), Vampire Beasts (bosses + `10%` random), all 4 Class Muscle tiers, Lore Age Voices for both sexes (`LoreBoth`), BnP Teeth ON, Overhaul Protection ON, Player untouched.
   - **`Lore-Friendly`**: Grounded Elder Scrolls lore — **Imperials-only `10%` Akaviri** *(Nords like Farkas stay 100% Nord)*, **Class-targeted Fantasy Mer only** (`0%` random), **Boss-only Vampire Beasts** (`0%` random), all 4 Class Muscle tiers, Lore Age Voices for both sexes, BnP Teeth ON.
   - **`Young Females`**: Balanced diversity (Imperials-only `10%` Akaviri, Class + `10%` Fantasy Mer, Bosses + `10%` Vampire Beasts, all 4 Class Muscle tiers, BnP Teeth ON) with **Females Young + Males Voice-Based** (`FemalesYoung_MalesVoice`).
   - **`High Fantasy`**: All Mer (`100%`) get Fantasy Elf skins, Vampire Beasts (bosses + `25%` random), Imperials-only `10%` Akaviri, all 4 Class Muscle tiers, Lore Age Voices, BnP Teeth ON.
   - **`Pure Racial`**: `0%` Akaviri, Fantasy Mer OFF, Vampire Beast OFF, Class Muscle overrides OFF — pure 100% racial skins + per-race weight curves + Lore Age head normals + BnP Teeth.
   - **`Rescan Folders`**: Re-scans `Data\textures\` on demand.
3. **Applying Changes Live (No Game Restart Needed for Rules!):**
   - Adjust any checkboxes or `0%–100%` sliders and click **`Save & Update OSkin Rules`**.
   - `OSkinBnPRSV.dll` writes `config.json` and updates `50_BnP_RSV_AutoRules.json` in place.
   - Switch to **OSkin**'s tab in SKSE Menu Framework (or press `K`) and click **`Reload config`** — nearby NPCs immediately update to your new distribution rules! *(Only adding/removing actual `.dds` texture mods or changing `OSkin_Settings.json` flags requires a restart).*

---

## 3. `SKSE/Plugins/OSkinBnPRSV/config.json` Reference

Modlist curators can pre-configure or edit `Data/SKSE/Plugins/OSkinBnPRSV/config.json` directly in any text editor. Missing keys automatically fall back to `Classic RSV` defaults:

```json
{
  "npcSexScope": "both",
  "protectCustomOverhauls": true,
  "playerFollowsRules": false,
  "includeEldersOldVoices": false,
  "headNormalsMode": "lore_both",
  "teethScope": "both",
  "teeth": {
    "white": true,
    "yellow": true,
    "heavyYellow": true,
    "crooked": true,
    "gap": true,
    "missing": true,
    "missingYellow": true,
    "rotten": true,
    "toothless": true,
    "gold": true,
    "heavyGold": true,
    "bloody": true,
    "heavyBloody": true,
    "sharp": true,
    "fangs": true,
    "dremora": true
  },
  "akaviri": {
    "breton":   { "chancePct": 0,  "scope": "both" },
    "imperial": { "chancePct": 10, "scope": "both" },
    "nord":     { "chancePct": 0,  "scope": "both" },
    "redguard": { "chancePct": 0,  "scope": "both" }
  },
  "fantasyMer": {
    "altmer":  { "byClass": true, "randomChancePct": 10, "allNonVampires": false, "scope": "both" },
    "dunmer":  { "byClass": true, "randomChancePct": 10, "allNonVampires": false, "scope": "both" },
    "bosmer":  { "byClass": true, "randomChancePct": 10, "allNonVampires": false, "scope": "both" },
    "orsimer": { "byClass": true, "randomChancePct": 10, "allNonVampires": false, "scope": "both" }
  },
  "vampireBeast": {
    "female": { "bosses": true, "randomChancePct": 10, "allVampires": false },
    "male":   { "bosses": true, "randomChancePct": 10, "allVampires": false }
  },
  "classMuscles": {
    "female": { "skinny": true, "smooth": true, "fit": true, "muscular": true },
    "male":   { "skinny": true, "smooth": true, "fit": true, "muscular": true }
  }
}
```

### Valid Enum Values
- **`npcSexScope`**: `"both"`, `"female"`, `"male"`
- **`teethScope`** / per-race **`scope`**: `"off"`, `"both"`, `"female"`, `"male"`
- **`headNormalsMode`**:
  - `"lore_both"` *(Default)* — **Males & Females - Voice-Based:** Both sexes use Young/Old head normals by voice type (including unique-voiced named NPCs like Ulfric, Tullius, Brynjolf, Kodlak, Astrid, and Delphine automatically, plus shared-voice named exceptions when Overhaul Protection is OFF).
  - `"females_young_males_voice"` *(also accepts `"all_females_young_male_age"`)* — **Females Young + Males Voice-Based:** All non-vampire females get smooth Young head normals; males use Young/Old by voice type.
  - `"females_voice_males_young"` — **Females Voice-Based + Males Young:** Females use Young/Old by voice type; all non-vampire males get smooth Young head normals.
  - `"all_young"` — **Males & Females - All Young:** Both non-vampire females and non-vampire males get smooth Young head normals (`ElderRace` elders and vampires still keep their dedicated skins).
- **`chancePct` / `randomChancePct`**: Any integer `0`..`100` *(in-game UI slider snaps to `5%` steps; hand-edited `config.json` supports any `1%` integer step like `3` or `7`!)*.

---

## 4. Drop-In Patch Recipes for Modders & Players (`oskin_includes/`)

Because `OSkinBnPRSV.dll` writes exclusively to `50_BnP_RSV_AutoRules.json`, you can place your own standalone JSON files in `Data/SKSE/Plugins/OSkin/oskin_includes/` and **`OSkinBnPRSV.dll` will never overwrite them**:
- Prefix with **`01_`..`49_`** to run **before** `50_BnP_RSV_AutoRules.json` (overrides & exclusions).
- Prefix with **`60_`..`99_`** to run **after** `50_BnP_RSV_AutoRules.json` (custom modded races).
- *(Schema note: include files may only contain `"skinRules"`, `"skinMixes"`, and `"blacklistedSkinsFromRandomDistribution"`—never `OSkin_Settings.json` keys).*

### Recipe 1: Pin Specific NPCs to Specific Skins (`01_MyNPCOverrides.json`)
Listing an NPC's base `TESNPC` hex FormID under `"npcFormID"` **even overrides `protectCustomOverhauls: true`**, letting you give a specific ColdSun/Bijin NPC a BnP skin while keeping all other overhauled NPCs protected:

```json
{
  "skinRules": {
    "01a Give Aela Fantasy Bosmer Skin": {
      "npcFormID": {
        "Skyrim.esm": ["01A697"]
      },
      "skins": ["RSV Bosmer Fantasy (F)"]
    },
    "01b Give Delphine Akaviri Skin": {
      "npcFormID": {
        "Skyrim.esm": ["013478"]
      },
      "skins": ["RSV Asian (F)"]
    }
  }
}
```
*(Tip: For individual NPCs in-game, you can also just look at them, press **`K`**, pick any of the 35 BnP skins, and click **Save skin to config**!)*

### Recipe 2: Exclude a Follower/Overhaul `.esp` When `protectCustomOverhauls` Is Off (`02_MyExclusions.json`)
If you unchecked **Protect Custom-Texture NPC Overhauls** so overhaul NPCs get BnP skins globally, but want to exempt one specific overhaul `.esp`:

```json
{
  "skinRules": {
    "02 Keep Default Skin for Specific Overhaul Plugin": {
      "plugin": [
        "CS_Visions_MixMatch.esp"
      ],
      "gameSkin": true
    }
  }
}
```

### Recipe 3: Patch a Custom Modded Race (`90_CustomRaces.json`)
Match the custom race's exact `EditorID` after slot `50`:

```json
{
  "skinRules": {
    "90 Custom Half-Elf Race Uses BnP Breton or Bosmer": {
      "race": [
        "MyCustomHalfElfRace"
      ],
      "skins": [
        "RSV Breton (F)",
        "RSV Breton (M)",
        "RSV Bosmer (F)",
        "RSV Bosmer (M)"
      ]
    }
  }
}
```

### Recipe 4: Custom Multi-Part `SkinMix` (Base + Muscle + Head Age + Teeth)
Every field inside a `SkinMix` must reference a real `Pack` name registered in `BnP_RSV_AutoPacks.json` (never another mix):

```json
{
  "skinMixes": {
    "Custom Ripped Nord Huntress": {
      "base": "RSV Nord (F)",
      "normal": "RSV Muscle - Full (F)",
      "headNormal": "RSV Head Age - Young (F)",
      "teeth": "RSV Teeth - White"
    }
  },
  "skinRules": {
    "01c Custom Huntress Mix": {
      "npcFormID": {
        "Skyrim.esm": ["01A697"]
      },
      "skins": ["Custom Ripped Nord Huntress"]
    }
  }
}
```

---

## 5. Reading Logs & Troubleshooting

Both logs live in `Documents\My Games\Skyrim Special Edition\SKSE\`:

1. **`OSkinBnPRSV.log`** — Shows startup folder discovery, generation timing, and any active legacy RSV `.esp` conflicts:
   ```text
   [info] kPostLoad: Scanning Data directory 'D:\Modlists\SEF\Stock Game\Data'
   [info] Discovered BnP/RSV assets: FemaleRsv='actors\character\RSV' (8 races), MaleRsv='actors\character\RSV' (8 races), Muscles='actors\character\RSV' (F=4, M=4), Teeth='actors\character\mouth' (16 types)
   [info] Generated OSkin bundle in 12 ms: 65 packs (35 visible in K menu), 75 rules, 214 mixes
   ```
2. **`OSkin.log`** — Shows exact rules & texture paths applied to each NPC on `Load3D` (or full per-slot shader paths when you open the `K` menu on an NPC):
   ```text
   [Apply.cpp:423] FaceGen Erikur (000198A9): swapped 2 of 7 materials to RSV Nord (M) from the rules 29 Teeth - Regular Folks, 54 Body Normals (M) - Warriors, Barbarians & Heavy Melee (Muscular), 61d Head Normals (M) - Mature & Weathered Male Voices, 82 Race - Nord (M)
   ```
