---
name: oskin-bnp-rsv-release
description: >-
  Prepare, bump, and verify a new OSkin - BnP RSV Plug and Play release (vX.Y.Z). Activate when asked to prepare a release, bump version metadata, finalize CHANGELOG.md, audit DLL parity and placeholders, or prepare GitHub/Nexus release notes.
---

# OSkin - BnP RSV Release Runbook

Use this workflow whenever preparing a new `OSkin - BnP RSV Plug and Play` release (`vX.Y.Z`).

## How Releases Work

- Pushing a `v*` tag (`.\tag-push.bat vX.Y.Z`) triggers [.github/workflows/release-zip.yml](../../../.github/workflows/release-zip.yml) on `ubuntu-latest`.
- The workflow packages `SKSE/` and `README.md` (excluding `*.pdb` and user `config.json`), creates the GitHub Release from `CHANGELOG.md`, and publishes to Nexus Mods via `Nexus-Mods/upload-action@v1.0.0-beta.11` when Nexus secrets/vars are configured.
- `SKSE/Plugins/OSkinBnPRSV.dll` **must** be freshly built and committed before tagging.

## Steps

1. Bump version metadata:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-release/scripts/prepare_release.ps1" -Version vX.Y.Z -ApplyVersion
   ```
2. Update `CHANGELOG.md` with a `## vX.Y.Z` section.
3. Rebuild DLL & run unit tests with `-Reconfigure`:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-build-and-test/scripts/build-and-test.ps1" -Target all -Reconfigure
   ```
4. Run full pre-release audit:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File ".agents/skills/oskin-bnp-rsv-release/scripts/prepare_release.ps1" -Version vX.Y.Z
   ```
5. Hand off suggested commit & tag commands (`git commit -m "release vX.Y.Z"`, `git push`, `.\tag-push.bat vX.Y.Z`) without auto-pushing unless requested.
