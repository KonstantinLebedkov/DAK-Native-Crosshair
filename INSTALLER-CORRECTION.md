# FOMOD correction — package version remains 3.3.0

See [RELEASE-PACKAGES.md](RELEASE-PACKAGES.md) for the current 3.3.0 installers, restored approved name and final asset hashes. Earlier installer hashes below are historical.

Only `fomod/ModuleConfig.xml` changed in each installer. The incorrect `foseDependency` node was removed; the minimum game version, native DLL SKSE requirements, descriptions and all 38 game files remain unchanged. In the installed Vortex 2.10.1 adapter, `getExtenderVersion` returns the game version. The former test supplied the SKSE version directly and therefore missed the prerequisite rejection.

The regular publication builder now omits the incorrect node. Exact final XML and metadata are under `Working/Installer-Fix-3.3.0/Metadata/<runtime>`. The corrective repacker and corrected regression checks are alongside them. The canonical `Working/Publication-3.3.0/verify_installer.cjs` now models the adapter's game-version behavior and rejects error instructions or any extender query. The additional regression harness below executes the actual installed adapter body and checks the original failure and the older-game negative control.

## Reproduce the correction

Obtain the original rejected 3.3.0 installers and place them under `Output/Publication-3.3.0` with their original names. The original checksums are recorded below. Run from the repository root:

```powershell
python Working/Installer-Fix-3.3.0/prepare_vortex_sources.py
python Working/Installer-Fix-3.3.0/repack.py
node Working/Installer-Fix-3.3.0/verify_installer.cjs 1.6.1170 baseline
node Working/Installer-Fix-3.3.0/verify_installer.cjs 1.6.1170 fixed
node Working/Installer-Fix-3.3.0/verify_installer.cjs 1.7.104 baseline
node Working/Installer-Fix-3.3.0/verify_installer.cjs 1.7.104 fixed
node Working/Installer-Fix-3.3.0/verify_installer.cjs 1.7.104 older-game
node Working/Installer-Fix-3.3.0/verify_metadata.cjs 1.6.1170
node Working/Installer-Fix-3.3.0/verify_metadata.cjs 1.7.104
```

The extractor reads the installed Vortex `app.asar`/source map (default `C:/Program Files/Vortex/resources/app.asar`; an alternate path is its optional argument). Tests require Vortex 2.10.1's native FOMOD module at the path specified in the scripts and a Node version supporting `stripTypeScriptTypes`. Extracted Vortex sources, original/final archives, validation reports and test payloads are ignored by Git. No live Vortex database or game state is used. The repacker's baseline digest is taken from the preserved snapshot, including on repeated runs.

## Verification from this public source tree

Both repacked installer ZIPs reproduced the corrected final packages byte for byte. Old packages reproduced the FOSE error. Corrected packages produced no prerequisite errors and selected exactly 38 game files; license files remained outside staging. The older-game negative control still failed the game prerequisite. Both targets passed five isolated Vortex metadata checks each. DLL/PSC/PEX, ESP, translations and licenses were unchanged. Native suites were not rerun for this XML-only correction; previous native source verification remains applicable.

The public `v3.3.0` tag is updated to this correction at the user's request to keep version 3.3.0. Earlier commits remain in repository history. The native build wrapper and DLL metadata continue to use 3.3.0.

## Artifact identities

### Skyrim 1.6.1170

Corrected installer SHA-256: `7558cace793142b2c64d5e3ce91944f534dad52a14ba1dca53f623512b52dd78`

Original rejected installer SHA-256: `5bd56b359bb28f34e6b466e3fc0fc7e44ae9e4567f19557b5f0a3247457c190b`

Unchanged DLL SHA-256: `b61f8264bb87f1234da8ffd80ae56d7f58850f049ecb95a90cc9aedeaf3ea905`

### Skyrim 1.7.104

Corrected installer SHA-256: `da13849085b19fffe0f4df7e847fcbf42687e0b3bae0d63a000c563067591ea0`

Original rejected installer SHA-256: `2494c96676d60398b6030865a56781665f394bcba74fed50c6e9396d14f7e3e0`

Unchanged DLL SHA-256: `059b8f3c517daa26d243fad7fe194efc854d03cc13a869812f46ac378eb0bcbc`

Hashes identify artifact copies only; they are not runtime compatibility gates.
