# UF Safe — โมดูลป้องกัน MiniA.exe

UF Safe เป็นโมดูลกันโกงแบบ **คอมไพล์รวมเข้าไปในตัว MiniA.exe โดยตรง** (in-process, user-mode)
ออกแบบสำหรับ Visual C++ 7.1 (VS2003) ทำงานเป็นเธรดเดียว ใช้ทรัพยากรน้อยมาก
ไม่กระตุก ไม่แลค และผู้เล่นปกติจะไม่เห็นอะไรเลย

> โค้ดที่เพิ่ม/แก้ทั้งหมดมีคอมเมนต์ `/*ufdev safe*/` กำกับไว้

---

## 1. การติดตั้ง (ทำแล้วในรอบนี้)

แก้ `GameClient2.cpp` 2 จุด:

```cpp
#include "UFSafe/UFSafe.h"		/*ufdev safe*/      // ส่วน include

// ...ภายใน CGameClient2App::InitInstance()
UFSafe::Initialize();		/*ufdev safe*/          // เรียกครั้งเดียวตอนเปิดเกม
```

ไฟล์ทั้งหมดถูกเพิ่มเข้า `GameClient2.vcproj` แล้ว ภายใต้ filter **UFSafe**
(ตั้งค่า *ไม่ใช้ precompiled header* รายไฟล์ เพื่อให้คอมไพล์แยกจาก `stdafx.h` ได้)

ไม่ต้องเพิ่ม `.lib` ใด ๆ ด้วยมือ — โมดูลใช้ `#pragma comment(lib, "wininet.lib")`
และเรียก native API ทั้งหมดผ่าน `GetProcAddress` เอง

---

## 2. โครงสร้างไฟล์

| ไฟล์ | หน้าที่ |
|------|---------|
| `UFSafe.h` | API สาธารณะ + รหัสการตรวจจับ (`DetectCode`) |
| `UFSafeConfig.h` | สวิตช์เปิด/ปิดแต่ละโมดูล, จังหวะเวลา, ปลายทางเซิร์ฟเวอร์ |
| `UFSafeInternal.h` | ประกาศฟังก์ชันภายใน |
| `UFSafeCore.cpp` | ตัวคุม: เก็บ baseline + เธรดมอนิเตอร์ตัวเดียว |
| `UFAntiDebug.cpp` | กันดีบักเกอร์ + hardware breakpoint + speed-hack/freeze timing |
| `UFIntegrity.cpp` | CRC ของ section `.text` ตัวเอง (กันแก้โค้ด/บายพาส) |
| `UFApiHookScan.cpp` | จับ inline hook บน Winsock send/recv (กัน WPE/rPE) และ RPM/WPM |
| `UFAntiInject.cpp` | เทียบรายการโมดูล + จับชื่อโปรแกรมโกงที่รู้จัก |
| `UFReport.cpp` | ส่ง log ขึ้นเซิร์ฟเวอร์ (ไม่บล็อก) + ปิดเกมเงียบ ๆ |
| `UFNtApi.cpp/.h` | resolve native API ตอนรันไทม์ |
| `UFGuardedValue.h` | template เก็บค่าสำคัญแบบเข้ารหัส (กัน CE สแกนค่า) |

---

## 3. แต่ละข้อที่ขอ ป้องกันยังไง

**ผู้ใช้สแกนค่าไม่ได้ (Cheat Engine)**
ค่าจริงไม่ถูกเก็บแบบ plain ในหน่วยความจำ — ใช้ `UFGuardedValue<T>` เก็บค่าแบบ XOR
ด้วยคีย์สุ่มต่ออินสแตนซ์ พร้อม shadow copy คนละคีย์ การสแกนหา "เลขตรง ๆ" จะไม่เจอ
และถ้ามีการแก้ค่า สองสำเนาจะไม่ตรงกัน → รายงาน `UF_VALUE_TAMPER`

**ผู้ใช้หยุดโปรเซสแล้วหาค่าไม่ได้ / กันดีบักเกอร์**
ตรวจ PEB.BeingDebugged, NtGlobalFlag, `NtQueryInformationProcess`
(DebugPort/DebugObject/DebugFlags), `CheckRemoteDebuggerPresent`
และ hardware breakpoint (Dr0–Dr7) บนทุกเธรด

**ผู้ใช้หยุดเกมชั่วคราวเพื่อแก้ค่าไม่ได้ (best-effort)**
ตัวจับ timing เทียบนาฬิกาผนัง (GetTickCount) กับ QueryPerformanceCounter
ถ้าเหลื่อมกันเกินเกณฑ์ = speed-hack หรือร่องรอย freeze→resume → รายงาน
*(ข้อจำกัดด้านล่าง: การ "freeze ทั้งโปรเซส" จับเต็มรูปแบบต้องใช้ watchdog/driver)*

**บายพาส MiniA.exe ไม่ได้ / กันแก้โค้ด**
CRC ของ `.text` ตอนเปิดเกม แล้วตรวจซ้ำเป็นระยะ ถ้าโค้ดถูก patch (เช่น NOP
ทับเช็ค หรือเปลี่ยน jump) ค่าจะเพี้ยน → รายงาน `UF_CODE_PATCH`

**กัน DLL inject**
เก็บรายการโมดูลตอนเปิดเกมเป็น baseline แล้วเทียบเป็นระยะ
โมดูลใหม่ที่ไม่ได้อยู่ในโฟลเดอร์ระบบ (Windows/System32) = ถูก inject → รายงาน

**กัน WPE / แก้แพ็กเก็ต**
WPE/rPE ทำงานโดย hook ฟังก์ชัน send/recv ของ ws2_32 ด้วย JMP ที่ต้นฟังก์ชัน
UF Safe เก็บ byte ต้นฟังก์ชันตอนเปิดเกม แล้วตรวจว่าถูกแก้ไหม + จับรูปแบบ
redirect (E9/FF25/push-ret/mov-jmp) → รายงาน `UF_API_HOOK`

**เมื่อเจอโกง**
`UFSafe::Report()` ยิง log สั้น ๆ ขึ้นเซิร์ฟเวอร์ (เธรดแยก timeout สั้น ไม่บล็อกเกม)
แล้วปิดเกมเงียบ ๆ ด้วย `TerminateProcess` หลังหน่วงเวลาสุ่มเล็กน้อย เพื่อให้คนโกง
จับต้นเหตุยาก (ไม่มีกล่องข้อความใด ๆ)

---

## 4. ทำไมไม่กระทบผู้เล่นปกติ

- เธรดมอนิเตอร์ **ตัวเดียว** ตั้ง priority ต่ำกว่าปกติ
- แต่ละรอบ `Sleep` แบบสุ่ม 3–7 วินาที (ตั้งค่าได้ใน `UFSafeConfig.h`)
- แต่ละรอบรันเช็คแค่ *บางส่วนแบบหมุนเวียน* (เร็วทุกรอบ / กลางทุก 2 รอบ / หนักทุก 4 รอบ)
- เช็คทั้งหมดเป็น integer/handle ops ราคาถูก, CRC ทำกับ `.text` ไม่กี่ร้อย KB
- การส่ง log เป็น fire-and-forget timeout 2.5 วิ ไม่บล็อกเกมเด็ดขาด

CPU เฉลี่ยจึงเกือบ 0% และไม่มีผลต่อ frame rate

---

## 5. ข้อจำกัด (ตรงไปตรงมา) + แผนต่อยอด

โหมด user-mode + in-process ล้วน มีขีดจำกัดที่ควรรู้:

1. **Freeze ทั้งโปรเซสจากข้างนอก** (เช่น CE "Pause the process") — เมื่อทุกเธรด
   ถูก suspend เธรดมอนิเตอร์ก็หยุดด้วย จึงตรวจ "ตัวเอง" ไม่ได้ขณะนั้น
   ต้องใช้ **watchdog เป็นโปรเซสนอก** หรือ **kernel driver** จึงจะจับได้เต็มรูปแบบ
2. **CE เปิด handle/อ่านหน่วยความจำเราจากข้างนอก** — การ "อ่าน" จากโปรเซสอื่น
   ตรวจใน user-mode แทบไม่ได้ ต้องมี driver ที่ filter `ObRegisterCallbacks`
3. การจับชื่อโปรแกรมโกง (`CheckKnownTools`) เป็นแค่ตัวเสริม เลี่ยงได้ด้วยการเปลี่ยนชื่อ
   — กำลังหลักอยู่ที่ GuardedValue + integrity + hook scan

**Phase 2 (แนะนำ):**
- โปรเซส **watchdog** เล็ก ๆ คู่กับเกม คอยตรวจว่าเกมถูก suspend/แก้ไหม (จับ freeze ได้จริง)
- เข้ารหัสแพ็กเก็ต + ใส่ลำดับ (sequence) ฝั่ง client–server เพื่อกัน WPE/replay ที่ระดับโปรโตคอล
  *(ต้องแก้ฝั่งเซิร์ฟเวอร์ด้วย — client อย่างเดียวกันแพ็กเก็ตแบบสมบูรณ์ไม่ได้)*
- ย้ายค่าสำคัญในเกม (HP/เงิน/ตำแหน่ง) มาใช้ `UFGuardedValue<T>` ทีละจุด
- ตัวเลือก **kernel driver** (cert + WDK) สำหรับกันสแกน/หยุดโปรเซสระดับลึก

**Phase 1:** วางสถาปัตยกรรม + แกนหลักครบ (กันดีบัก, integrity, hook-scan,
anti-inject, guarded value, reporting/response) พร้อมเสียบเข้า MiniA.exe แล้ว

---

## 6. Phase 2 (ทำแล้วในรอบนี้): Watchdog + กันแพ็กเก็ตระดับโปรโตคอล

### 6.1 Watchdog — `UFSafeGuard.exe` (โปรเซสนอก user-mode)

ทำไมต้องมี: in-process ตรวจ "freeze ทั้งโปรเซส" หรือ "CE เปิด handle อ่าน RAM เราจากข้างนอก"
ไม่ได้ — ต้องมีโปรเซสที่สองคอยมองจากภายนอก

ไฟล์: `UFSafe/Watchdog/` (UFGuardShared.h, UFGuardClient.cpp/.h ฝั่งเกม, UFGuardMain.cpp ตัว exe,
UFSafeGuard.vcproj)

กลไก (ใช้ทรัพยากรน้อย — ส่วนใหญ่ Sleep):

- เกมสร้าง shared memory (ชื่อสุ่ม + token 16 byte) แล้ว `CreateProcess` UFSafeGuard.exe แบบซ่อนหน้าต่าง
- ทั้งสองฝั่งเต้น heartbeat สลับกันทุก ~1 วิ ผ่าน shared memory
- **จับ freeze:** ถ้า heartbeat ของเกมหยุดเดินเกิน 8 วิ ทั้งที่โปรเซสยังอยู่ = ถูก suspend (CE pause)
  → watchdog ส่ง log + `TerminateProcess` เกม (เพราะเกมถูกแช่แข็ง รายงานเองไม่ได้)
- **จับ CE เปิด handle:** watchdog สแกน `NtQuerySystemInformation(SystemHandleInformation)` ทุก ~5 วิ
  หาโปรเซสอื่นที่ถือ handle ของเกมพร้อมสิทธิ์ `VM_READ/VM_WRITE/VM_OPERATION` → เจอ = trainer/CE
  เปิดเราอยู่ → log + ปิดเกม
- **กันฆ่า watchdog:** ถ้า heartbeat ฝั่ง watchdog หาย เกมจะ `Report(UF_WATCHDOG_GONE)`
- token กันการปลอม shared memory; ถ้าไม่มี UFSafeGuard.exe เกมก็ยังเล่นได้ (degrade)

ตั้งค่าใน `UFSafeConfig.h`: `UFCFG_WATCHDOG`, และ threshold ใน `UFGuardShared.h`
(`UFG_FREEZE_MS`, `UFG_HANDLE_SCAN_MS`)

**Deploy:** เพิ่ม `UFSafeGuard.vcproj` เข้า solution, แก้ `WD_REPORT_HOST` ใน UFGuardMain.cpp
ให้ตรง endpoint จริง, และ **วาง UFSafeGuard.exe ไว้โฟลเดอร์เดียวกับ MiniA.exe**

### 6.2 UFNet — กัน WPE ระดับโปรโตคอล (`Lib_Network/UFSafeNet/`)

ชั้นเข้ารหัสนอกสุด ก่อน `::send` / หลัง `::recv` ใน `CNetClient` (XTEA-CTR, length-preserving)
keystream ผูกกับตำแหน่ง byte → WPE capture ได้แค่ ciphertext, **replay ไม่ได้, แก้ byte = พัง**

- เสียบที่ `CNetClient::SendNormal/Send` (EncryptOut) และ `Recv` (DecryptIn) แล้ว
- ผ่าน self-test (`UFNet_SelfTest`): roundtrip + ความต่อเนื่องเมื่อ partial send
- **เปิดใช้จริงแล้ว (`UFNET_ENABLE = 1`)** ทั้ง client และ server (บิลด์จาก Lib_Network ชุดเดียวกัน)
  ดูรายละเอียด + ขั้นทดสอบ staging ที่ `UFSafeNet/UFNet_ServerSpec.md`
- **ขอบเขต:** เข้ารหัสเฉพาะช่อง in-game (game client ↔ Field server) ด้วย static key จาก byte 0
  scoped ด้วย `IsClientSlot()` → Agent/Login/inter-server เป็น plaintext ไม่ถูกแตะ ไม่ desync
- **kill switch:** ตั้ง `UFNET_ENABLE 0` ใน `UFNet.h` แล้ว rebuild = กลับ plaintext ทันที
- ⚠️ **ต้องทดสอบบน staging ก่อน production** (โค้ด+cipher ตรวจแล้ว แต่ยังไม่ได้รันกับ server จริง)

**ฝั่ง server เชื่อมแล้ว (Field server):**
- `CClientField::SetAcceptedClient` → key เมื่อ slot เป็น `NET_SLOT_CLIENT`
- `CClientManager::addRcvMsg` → `UFNet_ServerRecv` (decrypt) gate ด้วย `IsClientSlot()`
- `CClientManager::SendClient2` (2-arg, จุด CopyMemory) → `UFNet_ServerSend` (encrypt) gate ด้วย `IsClientSlot()`
- เปลี่ยนคีย์: แก้ `UFNET_SK0..3`/`UFNET_SNONCE` ใน `UFNet.h` แล้ว rebuild client+server พร้อมกัน

> มี `UFNet_DeriveSessionKey` (KDF จาก DH secret + salt) ติดไว้ให้ด้วย เผื่ออยากอัปเป็น
> per-session key ภายหลัง (ตอนนี้ใช้ static key จาก byte 0 เพื่อความเรียบง่าย/ปลอดภัยตอนเปิด)

> หมายเหตุ kernel driver: ยัง **ไม่ทำ** โดยตั้งใจ — บน Win10/11 driver ต้องเซ็น EV + attestation
> ถึงจะโหลดได้ และบั๊กใน driver = จอฟ้าให้ผู้เล่นจริง ไม่คุ้มกับเป้าหมาย "ไม่กระทบผู้เล่นปกติ"
> watchdog + UFNet ครอบเคสที่ Phase 1 ขาดไปได้โดยไม่มีความเสี่ยงระดับ kernel
