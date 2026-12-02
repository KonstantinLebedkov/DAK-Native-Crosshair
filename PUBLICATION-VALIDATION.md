# Source publication validation — 2026-12-02

See [RELEASE-PACKAGES.md](RELEASE-PACKAGES.md) for the current 3.3.0 installers, restored approved name and final asset hashes. Earlier installer hashes below are historical.

The corrected FOMOD packages retain version **3.3.0**. Only `fomod/ModuleConfig.xml` changed. See [INSTALLER-CORRECTION.md](INSTALLER-CORRECTION.md) for current checksums and regression evidence. The installer hashes in the historical section below identify the original rejected archives. The former FOMOD test used an inaccurate extender callback; its installation result is superseded by the corrected installed-adapter checks. Native/Papyrus/localization identity checks remain valid.

## Historical source and payload verification

Verified 3521 release-source identity entries and 158 native files against the final 3.3.0 source archive.

Both DLL targets were successfully compiled from this public tree using its bundled headers and the same retained static CommonLib library as the publication build. A fresh SDK build was not performed. Neither compiled check DLL is committed.

The source PAS reconstructed both changed PEX identically. All 30 resources rebuilt from the published localization JSON match each final installer byte for byte. All three final PSC files match.

The original release checks passed 17 CTests per runtime and two PEX parity modes (10,240 + 48 cases each). Those full fixture-dependent suites were not rerun on the filtered public checkout. Gameplay acceptance remains limited as described in README.

## Installer correspondence

### Skyrim 1.6.1170

Installer: `Optimization - DAK AC (Native Crosshair)-3.3.0-Skyrim-1.6.1170.zip`

Installer SHA-256: `5bd56b359bb28f34e6b466e3fc0fc7e44ae9e4567f19557b5f0a3247457c190b`

DLL SHA-256: `b61f8264bb87f1234da8ffd80ae56d7f58850f049ecb95a90cc9aedeaf3ea905`

### Skyrim 1.7.104

Installer: `Optimization - DAK AC (Native Crosshair)-3.3.0-Skyrim-1.7.104.zip`

Installer SHA-256: `2494c96676d60398b6030865a56781665f394bcba74fed50c6e9396d14f7e3e0`

DLL SHA-256: `059b8f3c517daa26d243fad7fe194efc854d03cc13a869812f46ac378eb0bcbc`

These hashes identify published source/installer copies only. They are not runtime compatibility requirements.
