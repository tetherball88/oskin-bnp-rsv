# AGENTS.md

Agent entrypoint for **OSkin - BnP RSV Plug and Play** (`OSkinBnPRSV.dll`).

## Architecture
- `SKSE_Source/core/` — Pure C++23 static library (`oskin_bnp_rsv_core`): UserConfig, VfsScanner, OSkinJsonGenerator. Zero `RE/`, `SKSE/`, or `Windows.h` dependencies so it is unit-tested natively without launching Skyrim.
- `SKSE_Source/src/` & `plugin.cpp` — SKSE plugin runtime (`OSkinBnPRSV.dll`) using MIT `CommonLibVR` and `SKSEMenuFramework`.
  - Runs VFS discovery + JSON generation at `SKSE::MessagingInterface::kPostLoad` (guaranteed before `OSkin.dll` reads packs/includes at `kDataLoaded`).
  - Checks for active legacy RSV `.esp` conflicts (`Racial Skin Variance - SPID.esp`, `RSV - Add On - Classes.esp`, etc.) at `kDataLoaded` and registers the in-game **OSkin - BnP RSV** configurator page in SKSE Menu Framework.
- `SKSE/Plugins/OSkin/` — Pre-existing target JSON placeholders (`OSkin_Settings.json`, `oskin_packs/BnP_RSV_AutoPacks.json`, `oskin_includes/50_BnP_RSV_AutoRules.json`) updated in-place via direct truncation so MO2 USVFS never pollutes `Overwrite/`.

## Build & Release Skills
- Build & test: `.agents/skills/oskin-bnp-rsv-build-and-test/SKILL.md`
- Release audit & version bump: `.agents/skills/oskin-bnp-rsv-release/SKILL.md`
- Tag & trigger GitHub/Nexus release: `.\tag-push.bat vX.Y.Z`
