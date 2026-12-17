---
name: oskin-bnp-rsv-build-and-test
description: >-
  Configure, compile, and test OSkinBnPRSV.dll and native pure-C++ unit tests (oskin_bnp_rsv_tests). Activate whenever building C++ changes, checking header hygiene, or running tests in OSkin BnP RSV Dev.
---

# OSkin - BnP RSV Build & Test Runbook

Use [build-and-test.ps1](./scripts/build-and-test.ps1) to enforce pure-core header hygiene, compile `oskin_bnp_rsv_core` + `oskin_bnp_rsv_tests` + `OSkinBnPRSV.dll`, and execute all native unit tests.

## Quick Commands

```powershell
# Full release build + unit tests + post-build DLL copy
powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-build-and-test/scripts/build-and-test.ps1" -Target all

# Fast pure-C++ unit test loop only (no CommonLib relink)
powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-build-and-test/scripts/build-and-test.ps1" -Target tests

# Reconfigure CMake (after version bump or CMakeLists.txt edit)
powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-build-and-test/scripts/build-and-test.ps1" -Target all -Reconfigure
```

## Notes
- Uses MIT `CommonLibVR` (`E:/Skyrim/development/mods/_Sources/CommonLibVR`) and `x64-windows-static` vcpkg triplet.
- Pure core (`SKSE_Source/core/`) must NEVER `#include` `RE/`, `SKSE/`, `PCH.h`, or `Windows.h`.
- Close `SkyrimSE.exe` before final DLL builds so `SKSE/Plugins/OSkinBnPRSV.dll` is not file-locked.
