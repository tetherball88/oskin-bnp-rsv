# Changelog

## v1.0.0

### Added
- Native C++23 SKSE plugin (`OSkinBnPRSV.dll`) built on MIT CommonLibVR that automatically configures **OSkin NG** for **BnP - RSV Patch** out of the box — zero FOMOD, zero `.esp`s, zero Papyrus scripts, and **no legacy *Racial Skin Variance - SPID* mod required**.
- Automatic runtime VFS scanner (`kPostLoad`, before `OSkin.dll` scans at `kDataLoaded`) detecting standard Nexus `BnP - RSV Patch` / `BnP Teeth` / `Frosty Snow Elf` paths AND any `OSkin Auto Convert` folder layout dynamically.
- Built-in BnP weight-graded muscle normal ladder mapped directly from `BnP - RSV Patch`'s installed race folders (body+hands normals only, zero head-normal leakage) powering both 4-tier Class Muscularity (*Skinny, Smooth, Fit, Muscular*) and per-race weight curves (`0–100`) natively via OSkin weight bands.
- Clean 1-page **OSkin - BnP RSV** configurator in **SKSE Menu Framework** featuring 5 one-click presets (*Classic RSV*, *Lore-Friendly*, *Young Females*, *High Fantasy*, *Pure Racial*), `0%–100%` sliders for Akaviri/Fantasy Mer/Vampire Beast per race & sex, Class Muscularity tier toggles, Head Age Normals modes, Teeth toggles, Overhaul Protection toggle, Player Mode toggle, and live legacy RSV `.esp` conflict warning banner.
- Pre-populated USVFS in-place JSON targets (`OSkin_Settings.json`, `BnP_RSV_AutoPacks.json`, `50_BnP_RSV_AutoRules.json`) for zero MO2 `Overwrite/` clutter.
- Native pure-C++ unit test suite (`oskin_bnp_rsv_tests`) + GitHub Actions GitHub/Nexus release workflow (`release-zip.yml`).
