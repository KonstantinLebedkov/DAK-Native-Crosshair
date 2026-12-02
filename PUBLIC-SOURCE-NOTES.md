# Public source selection

The public tree contains the DAK native implementation, Papyrus/compiler input and generated assembly, reconstruction tools, test code, MinHook sources/notices, and the current SDK source snapshot. Relative source layout is retained so CMake include paths and Python imports retain their original meaning.

Excluded from the private working archives:

- SkyrimSE.exe, SKSE DLLs, Address Library binary databases, and other game executables.
- Creation Kit compiler/assembler EXEs and their DLL dependencies; obtain them from the official installation.
- All compiled DLL/PEX/ESP/BSA outputs, saved games, co-saves, dumps and game instruction `.bin` fixtures.
- Machine-specific audit/provenance files, logs, Vortex implementation excerpts and local capture/packaging scripts.
- Unrelated Flash assets and development/editor settings from the SDK snapshot.

These exclusions do not remove native plugin source. Some historical verification scripts intentionally remain as source documentation: full parity, package verification and ABI-oracle runs need the original upstream mod assets and game instruction fixtures supplied locally. They are not claimed to run on a bare public checkout. Build the native DLL with the root wrapper; build Papyrus from PSC/PAS using the included source tools and separately obtained official compiler.

The CommonLib include/src source is copied exactly. It is a retained local SDK snapshot, not a claim that all current upstream releases are equivalent. No dependency hash is used as an execution/compatibility condition.
