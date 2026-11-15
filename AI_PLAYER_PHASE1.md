# RAN AI PLAYER — Phase 1A status

วันที่ 28 กันยายน 2026

## สถานะ: FOUNDATION IMPLEMENTED — DEFAULT OFF

ทำแนวทางแรก (detached foundation-only) แล้ว โดยเพิ่ม typed value-only identity/snapshot/intent, bounded queue, generation/expiry/map checks, lifecycle/reject state และ budgeted scheduler ใน `Lib_Client/G-Logic/AIPlayerFoundation.*` และลงทะเบียนไฟล์ใน `Lib_Client/Lib_Client.vcproj`.

ตัว subsystem ไม่มีการอ้างถึง `GLChar`, Agent, network transport หรือ DB; ไม่มี spawn, online registration, save หรือ AFK reward grant. Compile gate `UF_AI_PLAYER_FOUNDATION` ปิดเป็นค่าเริ่มต้น และ runtime gate ก็เริ่มปิด. แม้เปิดทั้งสอง gate แล้ว entry ทุกตัวเป็น UNBOUND และ command ถูกปฏิเสธด้วย `REJECT_UNBOUND_IDENTITY`.

## Project to build

Build `Lib_Client` only, in `Debug|Win32` and `Release|Win32`, to validate compilation of the new foundation source. No server executable needs rebuilding: this module is not connected to ServerField or any actor lifecycle. Exact Visual Studio steps and the legacy-solution caveat are in [AI_PLAYER_FOUNDATION_TESTING.md](D:/srcuf/AI_PLAYER_FOUNDATION_TESTING.md).

## Build status on this machine

Not verified. Current MSBuild rejected the Visual Studio 7.1 `.vcproj`/`.sln` format, and `devenv.com` exited with `Unknown Error` before compilation. The `Lib_Client.vcproj` XML parses and lists both new files, but this is not a compile-pass claim.

## Runtime status

No Field or database was started. No actor spawn, online registration, visibility, movement, or AFK reward test was run. This phase has no Field adapter; an in-game test requires identity/endpoint/lifecycle integration in Phase 1B.

## Files

- Added `Lib_Client/G-Logic/AIPlayerFoundation.h`
- Added `Lib_Client/G-Logic/AIPlayerFoundation.cpp`
- Added `AI_PLAYER_FOUNDATION_TESTING.md`
- Updated `Lib_Client/Lib_Client.vcproj`
- Updated this status file
