# DAK Addons Collection — Native Crosshair 3.3.0

See [RELEASE-PACKAGES.md](RELEASE-PACKAGES.md) for the current 3.3.0 installers, restored approved name and final asset hashes. Earlier installer hashes below are historical.

**Installer correction, same version 3.3.0:** the incorrect FOMOD FOSE prerequisite was removed. Both corrected packages keep their original names and native/game payload. The clean publication builder and regression checks are updated. See [INSTALLER-CORRECTION.md](INSTALLER-CORRECTION.md) for exact XML, reproduction and corrected archive hashes.

Public sources for **Optimization: Dynamic Activation Key - Addons Collection (Native Crosshair)**, maintained by **EvilCreator**. Version **3.3.0** combines the current native implementation and Papyrus scripts with ten complete, reviewed localizations.

| Release | Skyrim / SKSE64 | Native source |
| --- | --- | --- |
| 3.3.0 | 1.6.1170 / 2.2.8 | `Working/Publication330-1.6.1170/Native` |
| 3.3.0 | 1.7.104 / 2.3.1 | `Working/Publication330-1.7.104/Native` |

Each installer contains one target DLL; both use the same scripts and ten language sets. Requirements remain: matching Address Library, all three Skyrim DLCs, base Dynamic Activation Key, DAK MCM and Addons Collection 2.3.0. **Start a new game.** Keep each ESS with its corresponding SKSE co-save.

## Sources

- Two target-specific C++ trees, generated programs, test code and MinHook.
- Current Papyrus PSC, compiler input, generated PAS and assembly/parser tools under `Working/Release-3.2.0` and `Source/Release-3.0.0/Tools`. Gameplay scripts are unchanged in 3.3.0.
- The retained CommonLib source/header snapshot under `Source/Release-3.0.0/CommonLib`, including GPL text and exceptions.
- Editable ten-language JSON and a portable resource builder under `Localization`.
- fmt, spdlog, DirectXTK, DirectXMath and rapidcsv source, licenses, installed vcpkg recipes and exact backport patches under `ThirdParty`.
- Historical native 2.2.0/2.3.0 sources for both DLLs in publication FOMOD 2.3.0, plus source inputs from 3.0.2–3.2.0. Historical code retains its original version directory.

`SOURCE-MANIFEST.json` records unchanged release-source identity. `PUBLICATION-VALIDATION.md` records final checks and installer identities. Hashes identify source copies only; **no runtime hash gate or DLL allowlist** is used.

## Native build

Use Windows x64, Visual Studio 2026 with MSVC/C++23, CMake 3.26+, and an existing static x64 vcpkg prefix containing fmt, spdlog, DirectXTK, DirectXMath and rapidcsv. Put CMake on PATH or pass `-CMake`. Use short checkout/build paths to avoid Windows compiler/MSBuild path limits.

```powershell
./Build-Native.ps1 -Runtime 1.6.1170 -DependencyRoot C:/deps/vcpkg/installed/x64-windows-static -BuildDir C:/b/dak1170
./Build-Native.ps1 -Runtime 1.7.104 -DependencyRoot C:/deps/vcpkg/installed/x64-windows-static -BuildDir C:/b/dak17104
```

The wrapper builds `DAKNativeCrosshair` from the selected unchanged release sources and bundled SDK. `-PrebuiltSDK` optionally accepts an independently built matching CommonLib library. The original publication reused the unchanged 3.1.0 SDK library after comparing its retained source; a fresh SDK compilation is not claimed to reproduce that library's bytes. The wrapper does not install or deploy game files.

Build all test executables with `cmake --build <build-dir> --config Release`. Some tests need private game-instruction fixtures and original mod PEX inputs; see [PUBLIC-SOURCE-NOTES.md](PUBLIC-SOURCE-NOTES.md). They are not claimed to run on a bare public checkout.

Historical DLL 2.2.0: pass `-Version 2.2.0` and a prefix containing its installed CommonLibSSE CMake package for 1.6.1170. Historical DLL 2.3.0: pass `-Version 2.3.0 -CommonLibSource <original-1.7.104-compatible-SDK>`; it originally used external CommonLib-Alan. The later bundled SDK is not claimed to reproduce that older SDK binary.

## Localization build

English, French, Italian, German, Spanish (Spain), Russian, Polish, Traditional Chinese (`chinese`), Japanese and Brazilian Portuguese (`portuguese`) each contain 89 MCM values and 53 plugin values: **890 MCM and 530 plugin values** total.

```powershell
node Localization/build.cjs
```

This writes all 30 resources into `build/localization`, using the original serialization code and final reviewed JSON. Outputs were compared byte for byte with both final 3.3.0 installers.

## Papyrus reconstruction

Final PSC: `Working/Release-3.2.0/Package/Scripts/Source`. Compiler inputs: `Working/Release-3.2.0/CompilerInput`. Generated assembly: `Working/Release-3.2.0/Compiled`. Parser/writer dependencies: `Source/Release-3.0.0/Tools`.

From the repository root, create `Notes/Release-3.2.0` and run `python Working/Release-3.2.0/assemble.py` to reconstruct the two changed PEX from supplied PAS. Python 3.14 was used locally. The other Frame1 script's PSC is also supplied.

For fresh official PSC compilation, obtain Creation Kit tools separately and run isolated copies in a build directory. Place this configuration next to each copied compiler/assembler EXE:

```xml
<configuration><startup useLegacyV2RuntimeActivationPolicy="true"><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.0"/></startup></configuration>
```

Pass explicit source/include/output paths and `Source/Release-3.0.0/Headers/TESV_Papyrus_Flags.flg`. Game/compiler executables, compiled DLLs, private logs and saves are excluded.

## Validation limits

Both original publication targets passed 17 CTests and 10,240 + 48 PEX cases in each of two execution modes. **3.3.0 has not been tested in-game on 1.6.1170**; earlier gameplay testing there concerned publication package 2.3.0. The underlying 3.2.0 implementation has partial runtime evidence on 1.7.104. Full gameplay, all-language display, ESS/co-save persistence and performance acceptance remain incomplete. Base DAK and MCM remain separate components.

## Credits and licenses

 - EvilCreator — native optimization, integration and packaging.
 - MaskedRPGFan — Addons Collection and original scripts.
 - JaySerpa — base DAK.
 - Biggie Boss — original quick plant/harvest fix credited by Addons Collection.
 - Tsuda Kageyu — MinHook.
 - Vyacheslav Patkov — HDE.
 - CommonLibSSE contributors — the SDK.

The native plugin and original project tooling are distributed under **GPL-3.0-or-later** with the supplied [exceptions](EXCEPTIONS.md);see [COPYING.txt](COPYING.txt).

The bundled CommonLib uses the same GPL license and exceptions; its historical MIT notice is retained for attribution, not as its current overall license. Dependencies retain their own notices.

Original upstream scripts and translations retain authorship and applicable permissions.

[LICENSES-3.3.0.txt](LICENSES-3.3.0.txt) preserves the final installer notices and translation credits.

See [DEPENDENCIES.md](DEPENDENCIES.md).
