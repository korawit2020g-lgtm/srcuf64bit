# RAN AI Player — Source-Level Experiment

วันที่ 28 กันยายน 2026

## ขอบเขตการทดลอง

ผู้ใช้อนุญาตให้ทดลองจาก source ใน `D:\srcuf` การทดลองรอบนี้เป็น static/source-level เท่านั้น: ตรวจ body ของ Field/character lifecycle และจำลองผลของเงื่อนไขจากโค้ดโดยอ่านไฟล์ ไม่ได้แก้ source, project, config, database หรือ binary; ไม่ได้เปิด server หรือสร้าง actor ใน process ที่ทำงานจริง

เหตุผลที่ไม่ spawn runtime actor ในรอบนี้: `GLChar::CreateChar` ต้องรับ `PCHARDATA2` ที่มี persistent identity; `GLGaeaServer::CreatePC` bind GaeaID, ClientID และลง `m_mapCHARID`; `GLChar::FrameMove` มี periodic `SaveCharDB` และ direct inventory autosave; `GetViewAround()` คืน `E_FAIL` ถ้าไม่มี `DxMsgServer`; และ `SENDTOCLIENT` แม้ไม่มี transport ก็ยังทำ money-ranking side effect ต่อได้ การตั้ง fake ID หรือทดลองกับ Field/DB จริงจึงไม่แยกความเสี่ยงออกจากผู้เล่นและข้อมูลจริงได้

## คำถามและผล

### 1. Server สร้าง/นับ actor โดยไม่เปิด client ได้ไหม?

**นับได้ถ้ามี `GLChar` อยู่ใน Field list; ยังไม่มี no-connection spawn path ที่รองรับและพิสูจน์แล้ว**

- `GLGaeaServer::DropPC()` เพิ่ม `GLChar` ลง `m_GaeaPCList` และ `m_pLandMan->m_GlobPCList`, แล้วบันทึก `m_PCArray`, `m_PCNameMap`, `m_PCClientIDMAP`, `m_mapCHARID` ใน `Lib_Client/G-Logic/GLGaeaServer.cpp` แถว 1472–1510
- `GLGaeaServer::GetNumPC()` คืน `m_GaeaPCList.m_dwAmount` ใน `Lib_Client/G-Logic/GLGaeaServer.h` แถว 326; Field log ใช้ค่านี้ตรง ๆ ใน `Lib_Network/s_CFieldServer.cpp` แถว 820–838 ไม่มีการกรอง client socket ในตัวนับ
- แต่ `GLGaeaServer::CreatePC()` ตรวจ slot, `ClientID`, duplicate name และ save-pending `UserID` ก่อนสร้าง; จากนั้นกำหนด `_dwClientID`/`_dwGaeaID` และเรียก `DropPC()` (`GLGaeaServer.cpp` แถว 588 เป็นต้นไป)
- การเปิดมุมมองรอบตัวใน `GLChar::GetViewAround()` ต้องมี `DxMsgServer`; ถ้า null จะคืน `E_FAIL` ก่อนลงทะเบียน spatial/view objects (`GLCharEx.cpp` แถว 903 เป็นต้นไป)
- `MsgReady` เป็น message handler ที่ล้าง `EM_ACT_WAITING` (`GLCharMsg.cpp` แถว 195); server dispatch เรียก handler ผ่าน GaeaID ที่ bind แล้ว (`GLGaeaServerMsg.cpp` แถว 6989 เป็นต้นไป)

### 2. Server สร้าง/นับ AI ว่า online ได้ไหม?

**ตัวนับ actor ของ Field นับ; สถานะ online ของ account/character ไม่ได้ถูกทำให้จริงด้วยการเพิ่ม `GLChar` อย่างเดียว**

- login path ปกติใน `Lib_Network/s_CAgentServerMsg.cpp` เรียก `GLAgentServer::CreatePC()` และ enqueue `CSetCharacterOnline` (`s_CAgentServerMsg.cpp` แถว 972–1007)
- `GetNumPC()` เป็นจำนวน actor ใน Field list ไม่ใช่จำนวน authenticated sessions หรือ DB online rows
- ไม่พบ AI lifecycle ใน source จริง; ชื่อ manager/controller ในเอกสาร AI เป็นข้อเสนอ ไม่ใช่ implementation ตาม `AI_PLAYER_ANALYSIS.md` หัวข้อ 1/19

### 3. Server ทำ AFK โดยไม่ผ่าน client ได้ไหม?

**การนับเวลาและ logic ให้รางวัลรันฝั่ง server; การเริ่มตาม path ปัจจุบันยังต้องมี request/control endpoint และการรับรางวัลพึ่ง client identity**

- `GLChar::MsgReqStartAFK()` ตรวจ `m_bAFKZone`, `m_bIsAFK`, config รางวัล, ร้านค้า, contribution, level และ quota ก่อนตั้ง `m_bIsAFK=true` และ timer (`GLCharMsg.cpp` แถว 5064–5120)
- `GLChar::FrameMove()` นับ AFK timer และเรียก `IsAFK()` เมื่อครบเวลา (`GLChar.cpp` แถว 5173 เป็นต้นไป)
- `m_bAFKZone`/zone index ตั้งเมื่อ Field ประมวลผล `EMLANDEFFECT_AFK_ZONE` ใน `GLogixExPC.cpp` แถว 2591–2592
- `IsAFK()` ตรวจซ้ำและใส่รางวัลลง inventory; quota ใช้ UserID/CharID และข้อความตอบกลับส่งไป `m_dwClientID` (`GLCharMsg.cpp` แถว 5123 เป็นต้นไป)
- request C2F ผ่าน dispatch ที่ต้องมี GaeaID ไม่ใช่ `GAEAID_NULL` และ resolve `GLChar` ใน Field (`GLGaeaServerMsg.cpp` แถว 6989 เป็นต้นไป)

## Verdict

| ความสามารถ | ผล source-level |
|---|---|
| `GLChar` ถูกนับในจำนวน Character ของ Field | **ใช่** หลังผ่าน `DropPC` |
| `GLChar` ถูกแสดง/land-in โดยไม่ client connection ด้วย flow เดิม | **ยังพิสูจน์ไม่ได้; path ปกติต้องใช้ `MsgServer` และ message routing** |
| สถานะ online สำหรับ account/DB โดยไม่ login session | **ไม่** จาก `DropPC` อย่างเดียว |
| server ทำ AFK timer/reward logic | **ใช่** แต่ต้องมี policy identity/persistence/inventory ที่ปลอดภัย |
| AI start/claim AFK แบบ no-client ด้วย path ปัจจุบัน | **ไม่ครบ**; dispatch/replies/quota ยังผูกกับ bound client/user/character identity |
| Runtime spawn/visible/AFK claim | **ไม่ได้รัน** |

## ข้อเสนอการทดลอง runtime ถัดไป

ให้ทำได้เฉพาะ local isolated build/process พร้อม Field config และ test DB แยกจาก production และ identity namespace ที่ได้รับอนุมัติ จากนั้นแยก endpoint/persistence contract ก่อนสร้าง actor ทดลอง การทดลองขั้นต่ำควรวัด: baseline/after `GetNumPC()`, land/spatial registration, visible state, ready/body state, map/zone index, timer progression, inventory delta, quota delta, despawn cleanup และ restart/DB isolation ก่อนเรียกผลว่า runtime PASS

## ไฟล์ source ที่อ่าน

- `Lib_Client/G-Logic/GLGaeaServer.cpp`
- `Lib_Client/G-Logic/GLGaeaServer.h`
- `Lib_Client/G-Logic/GLChar.cpp`
- `Lib_Client/G-Logic/GLCharEx.cpp`
- `Lib_Client/G-Logic/GLCharMsg.cpp`
- `Lib_Client/G-Logic/GLGaeaServerMsg.cpp`
- `Lib_Client/G-Logic/GLogixExPC.cpp`
- `Lib_Network/s_CAgentServerMsg.cpp`
- `Lib_Network/s_CFieldServer.cpp`
- `AI_PLAYER_ANALYSIS.md`
- `AI_PLAYER_PHASE1.md`
- `AI_IDENTITY_AUDIT.md`
