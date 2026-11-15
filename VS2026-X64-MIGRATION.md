# Ran Online VS2026 / x64 migration status

Date: 2026-10-13

## Outcome

- `D:\srcuf` was copied to `D:\srcuf64bit`; the original tree was not modified.
- `RanOnline.sln` and all legacy projects were upgraded for Visual Studio 2026 (toolset v145).
- A server-only x64 solution is available at `D:\srcuf64bit\RanOnline-Server-x64.sln`.
- The four server projects and their shared libraries compile and link as x64 with Visual Studio 2026.
- Because no x64 GameGuard SDK is available, GameGuard server authentication is temporarily disabled only for x64 builds. Win32 behavior is unchanged.
- `MiniA.exe` remains Win32 by design and builds successfully with VS2026. A 32-bit game process must load 32-bit in-process DLLs; no player-side DLL should be changed to x64 while MiniA remains x86.

## Temporary x64 GameGuard policy

`Lib_Network\s_NetGlobal.h` defines `RAN_SERVER_NO_GAMEGUARD` for `_WIN64` unless `RAN_ENABLE_GAMEGUARD_X64` is explicitly supplied. The x64 build:

- does not link `ggsrvlib.lib`;
- does not initialize or clean up the vendor module;
- uses a no-op per-user authentication object; and
- forces both GameGuard runtime flags OFF and writes an explicit startup log message.

The two original `ggsrvlib.lib` files remain unchanged and are confirmed x86 (`14C`). This bypass reduces anti-cheat protection and is temporary. When an official x64 SDK becomes available, install its headers/library/runtime, define `RAN_ENABLE_GAMEGUARD_X64`, and remove `ggsrvlib.lib` from the x64 ignore list.

After the official x64 library and any matching SDK headers/runtime files are installed, build:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe' `
  'D:\srcuf64bit\RanOnline-Server-x64.sln' `
  /t:Build /p:Configuration=Release /p:Platform=x64 /m:1
```

Server output directory:

`D:\srcuf64bit\_Bin\x64\Release`

## Verified builds and dependencies

- x64: `Lib_Helper`, `Lib_Network`, `Lib_Engine`, `Lib_Client`, `Lib_ClientUI`, `BugTrap.dll`, zlib 1.1.4, Minizip/Unzip 0.22, LZO 2.02, and all four server EXEs.
- Server EXEs: `ServerSession.exe`, `ServerLogin.exe`, `ServerField.exe`, and `ServerAgent.exe`; all report PE machine `8664` (x64).
- Microsoft `Microsoft.DXSDK.D3DX` 9.29.952.3 supplies the x64 D3DX9 import library and `D3DX9_43.dll`. The DLL is copied into the server output directory after each build.
- The Release x64 app-local VC/MFC runtime (`mfc140.dll`, `msvcp140.dll`, `vcruntime140.dll`, and `vcruntime140_1.dll`) is staged beside the server executables by `Tools\StageServerX64Runtime.ps1`. This prevents startup failure on machines without the matching Visual C++ Redistributable already installed.
- `ThirdParty\ServerX64Compat\x64\Release\ServerX64Compat.lib` isolates server-only fallbacks for deprecated x86-only IJL/Ogg/TBB/DXErr components.
- Win32: `Lib_Helper`, `Lib_Network`, `Lib_Engine`, `Lib_Client`, `Lib_ClientUI`, `BugTrap.dll`, and `MiniA.exe`.
- Built client: `D:\srcuf64bit\_Bin\Release\MiniA.exe` (`14C`, x86). The similarly named file under `GameClient\_Bin` is an older pre-migration build and is not the verified output.
- Built server crash DLL: `D:\srcuf64bit\BugTrap\_Bin\x64\Release\BugTrap.dll` (`8664`, x64).

Verified Release hashes (SHA-256):

- `ServerSession.exe`: `79F8B09E99F13B0C043D499FCED866014DB3FE50BED79BA034EC2D2E18153DBD`
- `ServerLogin.exe`: `914DAAF1F854202296F8C746783058C7A041C11699DBD1C7ECBF2B875E9CE0BD`
- `ServerField.exe`: `1792DB48CD4C6170451A89C670005378FD6FC93C5C176CC4BB11647698815163`
- `ServerAgent.exe`: `DBE71EBEED31EC1500B74C834F194B48A89E850A637E2367A4AA6E8196DC8EC9`
- `D3DX9_43.dll`: `36B84DFA0EF9D3FF3549A7AD54D2A8032BD22C879219EE1A959137C4EF8786C4`
- `MiniA.exe`: `6AA72EA4552636ECA47533273D0AFB8001CEDA270EFE25BADB0122D7D5405CB8`

## Protocol compatibility fix

Emperium socket messages previously embedded `std::string` objects inside `#pragma pack(1)` structures. This is unsafe to send as raw bytes and changes layout between x86 and x64. Those fields now use fixed 33-byte buffers and bounded copies.

`Tools\EmperiumPacketSizeCheck.cpp` was compiled and run on both architectures. All eight affected packet structures have identical x86/x64 sizes:

- 53, 90, 49, 49, 1209, 53, 90, and 90 bytes respectively.

The remaining pointer fields found inside packed structures are explicitly documented as internal, same-process messages that do not cross a socket.

## VS2026 client compatibility

- Disabled `/SAFESEH` only for the Win32 MiniA target because the retained legacy x86 IJL, GameGuard, Unzip, Ogg, and Vorbis libraries do not contain SafeSEH metadata.
- Added `legacy_stdio_definitions.lib` for legacy CRT imports used by old binary libraries.
- Aligned the MiniA `OutDir` with its linker output (`_Bin\Release`) so the final VS2026 client build completes without the former MSB8012 path warning.
- Removed an obsolete `inline` specifier from `GLCharacter::IsInsertToInven` so the modern linker emits the externally referenced symbol.
- Removed the same obsolete `inline` pattern from `GLCrow::MoveTo` for the x64 linker.

## Encrypted data compatibility

The legacy versioned AES keys for data files use a 32-byte key length even when
the stored text is shorter. The old code read beyond the string terminator. Its
Win32 build happened to read zero-filled bytes, while x64 could read unrelated
memory and derive a different key. This caused valid encrypted files such as
`Data\GlogicServer\period.ini` to decrypt as invalid text and report that the
`[PERIOD]` section or `RAINRATE` key did not exist.

`CRijndael::Initialize` now zero-pads the textual key material explicitly. This
keeps the existing on-disk format and removes the x86/x64 undefined behavior.
`Tools\CryptoCompatTest.cpp` verifies the real version-9 `period.ini`; the test
passes on both x86 and x64 and finds `[PERIOD]` plus `RAINRATE`.

## Server-only compatibility limits

- Audio decoding (Ogg/Vorbis) and Intel IJL screenshot conversion return a disabled/failure result in x64 server builds. They remain unchanged in the Win32 client.
- The old TBB scheduler wrapper is a no-op in the x64 compatibility library. The affected server path already executes the same `Update()` function serially.
- `DirectXFileCreate` has no usable native x64 runtime on this Windows installation and currently returns `E_NOTIMPL` in the x64 compatibility library. If a server startup/data-load path requires legacy `.x` parsing through this API, that path must be migrated to `ID3DXFile` or another x64-capable loader before production use.

## Testing limits

Compilation, linking, PE machine type checks, dependency inspection, and x86/x64 packet-size checks were completed. The final build logs contain no compile or link errors. Server startup was not executed because the current configuration can connect to the configured database/services; no database or live deployment was authorized. Database login, channel handoff, gameplay, and the legacy `.x` loader fallback therefore remain runtime tests. No files were deployed to the live game or server folders.

The incompatible legacy `BugTrap.pdb` and `MiniA.pdb` files were preserved beside the regenerated files with the suffix `.vs2026-incompatible.bak`; they were not deleted.
