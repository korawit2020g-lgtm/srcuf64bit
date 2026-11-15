# AI identity audit — Phase 1A safety gate

วันที่ 19 กันยายน 2026 — สถานะ **BLOCKER / NO RUNTIME CHANGES**

อ่าน `D:\srcuf\AI_PLAYER_ANALYSIS.md` ก่อนตรวจ actual allocator, registration, transport และ cleanup เพิ่ม ไม่ใช้ค่า ID ทดลอง ไม่มีการเปิดเซิร์ฟเวอร์หรือเข้าฐานข้อมูล

## 1. ID ไม่ใช่ namespace เดียวกัน

ให้ `Nf` = `GLGaeaServer::m_dwMaxClient`, `Na` = `GLAgentServer::m_dwMaxClient`, `Nc` = client manager ของ process นั้น `m_nMaxClient` ค่าเหล่านี้รับมาจาก startup/config ไม่ได้พิสูจน์ว่าเท่ากันทุก process จึงไม่ระบุ maximum เป็นเลข production ที่เดาเอง

| ตัวระบุ | Range / reserved | เจ้าของและการใช้งาน |
|---|---|---|
| GaeaID ฝั่ง Agent | `0 <= id < Na` | `GLAgentServer::Create` เติม `m_FreePCGIDs` ทั้งช่วง; `CreatePC` pop ID; `DropOutPC` push คืน |
| GaeaID ฝั่ง Field | `0 <= id < Nf` | `CreatePC` ตรวจขอบเขตและ `m_PCArray[id]`; Field รับ ID ที่มาจาก Agent ไม่ได้มี reservation ของ AI แยก |
| GAEAID_NULL | `0xFFFFFFFF` | [GLCharDefine.h](D:/srcuf/Lib_Client/G-Logic/GLCharDefine.h:75); ไม่ใช่ ID ที่ลง array ได้ |
| Physical ClientID | free pool เริ่ม `NET_RESERVED_SLOT=100`, ถึง `<Nc` | `CClientManager` สร้าง `CNetUser[Nc]`; `GetFreeClientID` ดึง free slot และตั้ง online ทันที |
| Reserved physical slots | ต่ำกว่า 100; `NET_RESERVED_SESSION=99` | [s_NetGlobal.h](D:/srcuf/Lib_Network/s_NetGlobal.h:222); ไม่ใช่พื้นที่ว่างสำหรับ AI |
| Field GLChar ClientID guard | `<2*Nf` | เป็นเพียง guard ใน `CreatePC`/send wrapper ไม่ใช่หลักฐานว่า allocator จองหรือ client manager มีขนาดนี้ |
| Agent paired Field connection | IOCP key ใช้ `dwClient + m_nMaxClient` | `CClientAgent::ConnectFieldServer`; ต้องแยก key ของ connection จาก GaeaID |
| Persistent CharID/UserID | DB/account identity | lookup, damage attribution, save, guild; ห้ามประดิษฐ์เลขแล้วใช้กับ save จริง |
| RuntimeAIID/Generation | ยังไม่มี implementation | ต้องแยกจากทุก namespace ข้างต้น; ไม่มี bound GLChar จนได้ lease ที่พิสูจน์ ownership |

GaeaID 0 อยู่ใน pool เดิมได้ แต่ **ไม่ได้แปลว่า ClientID 0 ใช้ได้** และ Phase นี้ไม่ได้เลือกใช้ GaeaID ใดทั้งสิ้น

## 2. Allocator และ reuse ที่ตรวจจาก body

- [GLAgentServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLAgentServer.cpp:156): `GLAgentServer::Create` สร้าง `m_PCArray[Na]` และเติม `m_FreePCGIDs` ตั้งแต่ 0 ถึง Na-1
- [GLAgentServer::CreatePC](D:/srcuf/Lib_Client/G-Logic/GLAgentServer.cpp:440): ตรวจ duplicate name/account/UserID/ClientID; pop_front `m_FreePCGIDs`; สร้าง `GLCharAG`, register array/maps
- [GLAgentServer::DropOutPC](D:/srcuf/Lib_Client/G-Logic/GLAgentServer.cpp:675): push ID กลับ pool, clear array/maps/map-node และลบ object ไม่มี AI generation token ในเส้นทางที่ตรวจ
- [CClientManager constructor](D:/srcuf/Lib_Network/s_CClientManager.cpp:32): สร้าง `m_pClient[Nc]`, `m_deqSleepCID`, `m_mapSleepCID`
- [GetFreeClientID](D:/srcuf/Lib_Network/s_CClientManager.cpp:167): lock, pop pool, erase free map, `SetOnLine`; ไม่ใช่ API สร้าง local actor endpoint
- [ResetPreSleepCID](D:/srcuf/Lib_Network/s_CClientManager.cpp:233): recycle deferred `m_vecSleepCID` เข้า free deque/map; การ clear GLChar อย่างเดียวไม่คืน socket slot ผ่านกลไกนี้
- [CClientAgent::ConnectFieldServer](D:/srcuf/Lib_Network/s_CClientAgent.cpp:127): สร้าง socket/IOCP/WSARecv และ bind paired slots จริง จึงไม่ใช่ no-socket path

**Field slot ว่างไม่ใช่ lease ว่าง:** ผู้เล่นที่ Agent จอง ID ให้อาจอยู่ Field อื่นหรือยังอยู่ระหว่าง join หาก Field หยิบ array hole ใช้เอง Agent ยังอาจจัดเลขเดียวกันให้ผู้เล่นจริงภายหลัง

## 3. Container/indexing/lookup matrix

| File / class | Containers / functions | Insert / cleanup / consequence |
|---|---|---|
| [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1472), `GLGaeaServer` | `m_PCArray`, `m_GaeaPCList`, `m_PCNameMap`, `m_PCClientIDMAP`, `m_mapCHARID` | `DropPC` ลง GaeaID, name, ClientID, persistent CharID; `DropOutPC` ถอนและ `RELEASE_CHAR` |
| [GLAgentServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLAgentServer.cpp:616), `GLAgentServer` | `m_PCArray`, `m_PCList`, `m_PCNameMap`, `m_UAccountMap`, `m_UserNumberMap`, `m_PCClientIDMAP`, `m_mapCharID`, `m_FreePCGIDs` | ต้องสอดคล้องกับ Field; duplicate paths บางอันสั่งถอดผู้เล่นเดิม ไม่ใช่แค่ reject ผู้สมัครใหม่ |
| [GLChar.cpp](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:221), `GLChar` | `m_arrayFieldPC[Nf]`, `m_arrayFieldPET`, `m_arrayFieldSummon` | view tracking ต่อ actor อิง capacity ตอนสร้าง; เพิ่ม Nf กลางทางไม่ทำให้ array เดิมขยายเอง |
| [GLPartyFieldMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLPartyFieldMan.cpp:24), `GLPartyFieldMan` | `m_pParty`, `m_pGaeaTOParty[Nf]` | `GetPartyID`/`SetPartyID` ใช้ Gaea index; แม้ไม่ทำ Party AI การ CreatePC เดิมยังอ่าน party mapping |
| [GLLandMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLLandMan.cpp), `GLLandMan` | `m_GlobPCList`, spatial cell `m_PCList` | `RegistChar`/`RemoveChar`, `GetViewAround`/`ResetViewAround`; ไม่ใช่ free-ID allocator |
| [s_CClientManager.cpp](D:/srcuf/Lib_Network/s_CClientManager.cpp:726), `CClientManager` | `m_pClient[dwClient]` | `SetGaeaID`, `GetGaeaID` index โดยตรงใน body ที่ตรวจ; arbitrary ID เสี่ยงเกิน array |
| [s_CClientField.cpp](D:/srcuf/Lib_Network/s_CClientField.cpp:304), `CClientField` | paired FieldClient/FieldAgent slots | `SendClient`/`SendAgent` route ผ่าน slot metadata; close path จัดการคู่ connection |
| [s_CClientAgent.cpp](D:/srcuf/Lib_Network/s_CClientAgent.cpp:613), `CClientAgent` | `m_pClient`, `m_pField` | `GetGaeaID` แยกช่วง offset; พบการใช้ `>` ใน boundary routing ต้องตรวจ contract เพิ่มก่อนเพิ่ม ID range ไม่แก้ในงานนี้ |
| [GLLandManClient.h](D:/srcuf/Lib_Client/G-Logic/GLLandManClient.h:133), `GLLandManClient` | `CHARMAPID m_PCArray` | client ใช้ map lookup แต่ไม่ได้พิสูจน์ว่าทุก packet consumer รองรับ ID ขยายได้ |
| [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1619), `GLGaeaServer` | `m_reqDropOutChar`, `m_reqSaveDBUserID` | deferred cleanup/save; intent ที่ค้างต้อง invalidate ก่อน ID reuse ไม่ใช่ดูเลข ID ตรงอย่างเดียว |

รายการนี้ครอบคลุม core identity owners และ consumers ที่ยืนยันจาก source รอบนี้ **ยังไม่ใช่การรับรองว่าตรวจทุก GaeaID/ClientID consumer ทุก packet/compile branch ทั้ง repository แล้ว** ต้องทำ exhaustive impact audit ต่อก่อนเปลี่ยน range/protocol การอ้างว่าใช้เลขสูง ๆ ได้อย่างปลอดภัยยังไม่มีหลักฐาน

## 4. Persistent identity conflict ที่จำเป็นต้องแก้ก่อน Spawn

[GLGaeaServer::DropPC](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1506) register `m_mapCHARID[pPC->m_dwCharID]` และ `DropOutPC` assert/erase key นี้ การมี RuntimeAIID แยกเองไม่ทำให้ persistent lookup เป็น optional อัตโนมัติ

ข้อกำหนด `AI_TEST_TRANSIENT` ห้าม account จริง/DB CharID สมมติ จึงต้องออกแบบ explicit non-persistent registration path และ guard consumers ที่ต้องการ persistent identity ก่อน ไม่เลือกเลข magic/0 แล้วให้ผ่านเดิม

## 5. Persistence มากกว่าการ logout

- [GLChar::FrameMove](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:4523): timer 120 วินาทีเรียก `SaveCharDB`
- [GLChar::FrameMove](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:4547): inventory dirty path สร้าง `CDbActAutoSaveInventory` และ `GetDBMan()->AddJob` โดยตรง แยกจาก `SaveCharDB`
- [GLGaeaServer::ClearReservedDropOutPC](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1644): pet/summon removal, `SaveVehicle`, map return, `SavePosition`, death penalty/last call, guild storage, `CDbActSaveChar`, completion message แล้ว `DropOutPC`
- [GLGaeaServer::DropOutPC](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1513): market/confront/event cleanup, view/list/maps, guild storage reset และคืน object

ดังนั้น `if (AI) return` ใน `SaveCharDB` อย่างเดียวไม่ป้องกัน persistence ทั้งหมด และ early-return ใน cleanup ก็ทำให้ actor/list/ID ค้างได้ ต้องแยก cleanup ที่จำเป็นกับ persistence ที่ห้าม พร้อมทดสอบ shutdown/restart/failed spawn

## 6. Outbound audit

| Path | Finding | การออกแบบที่ต้องรักษา |
|---|---|---|
| Move/spawn/state/combat → `GLGaeaServer::SENDTOCLIENT` | เข้าสู่ `CFieldServer::SendClient` | local endpoint ต้องแยก delivery โดยไม่แตะ real recipient |
| [CFieldServer::SendClient / SendAgent](D:/srcuf/Lib_Network/s_CFieldServer.cpp:686) | overload มี ClientID ตรวจ `IsOnline`; ไม่มี ClientID ใช้ Agent slot ของ server | ห้ามตั้ง fake online เพื่อทำให้ส่งผ่าน; server-global Agent events ต่างจาก actor-specific replies |
| [GLGaeaServer::SENDTOCLIENT](D:/srcuf/Lib_Client/G-Logic/GLGaeaServerMsg.cpp:105) | money packet มี rich-ranking side effect ส่ง Agent หลัง network send | delivery fail/no socket ไม่ได้แปลว่า side effect ไม่เกิด; transient economy ต้องปิดอย่าง explicit |
| [SENDTOCLIENT_ONMAP](D:/srcuf/Lib_Client/G-Logic/GLGaeaServerMsg.cpp:176) | direct `m_pMsgServer->SendClient` | hook wrapper เดียวไม่ครอบคลุม |
| [CClientField::SendClient](D:/srcuf/Lib_Network/s_CClientField.cpp:304) | ใช้ FieldClient paired mapping | logical endpoint ใหม่ต้องไม่ปลอมเป็น physical slot |
| [GLChar::GetViewAround](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:903) | ส่ง initial state และลง spatial registration | แยก activation จาก delivery; ห้าม no-op ทั้ง function |

Abstraction ที่เล็กที่สุดซึ่งเสนอ: actor owner/endpoint discriminator `REAL_CLIENT` กับ `LOCAL_AI`, delivery router ที่ explicit, พร้อม persistence policy แยก ไม่ต้องเปลี่ยน physical socket/auth/heartbeat ของ real client แต่ยังต้อง inventory direct sends และ side effects ให้ครบก่อน wire-in

## 7. BLOCKER และทางเลือก

### BLOCKER A — allocator ownership

File/Class/Function: `GLAgentServer.cpp / GLAgentServer::CreatePC`, `DropOutPC`; `GLGaeaServer.cpp / GLGaeaServer::CreatePC`.

Dependency: Agent owns reusable Gaea pool; Field arrays/views/party maps consume same domain.

เหตุผล: Field-only allocator ไม่มีสิทธิ์รับรองว่าเลขว่างไม่ชน Agent/Field อื่น การจองช่วงโดยพลการอาจลด capacity ผู้เล่นจริงหรือชน join ที่กำลังมา

### BLOCKER B — endpoint + persistent registration

File/Class/Function: `GLGaeaServer.cpp / DropPC`, `GLChar.cpp / FrameMove`, `s_CFieldServer.cpp / SendClient`, `GLGaeaServerMsg.cpp / SENDTOCLIENT`.

Dependency: persistent CharID map, periodic/autosave jobs, physical online paired slots, money-ranking side effects.

เหตุผล: controller/feature flag อย่างเดียวไม่เปลี่ยน ownership contract และไม่รับรอง transient isolation; no-socket spawn ต้องแยก lifecycle/endpoint/persistence หลายจุด ไม่ควรทำ workaround

**ทางเลือก A (แนะนำเพื่อแบ่งงาน):** ทำ foundation-only แบบ detached: manager/controller/value snapshot/typed intent/scheduler/unit tests และ adapter ที่ reject `UNBOUND_IDENTITY` ทุกคำสั่งที่ต้องแตะ GLChar จนกว่าจะผ่าน lease gate ไม่มี spawn และไม่ควบคุมผู้เล่นจริง จากนั้นทำ identity/endpoint refactor เป็นงานแยกที่มี test plan ชัดเจน

ความเสี่ยง A: ยังทดสอบ visible/navmesh ในเกมไม่ได้ ต้องไม่รายงานว่า Phase 1A functional target ผ่าน และต้องไม่ทำ fake adapter ที่รายงาน success

**ทางเลือก B:** ออกแบบ coordinated transient identity ทั้ง Agent/Field พร้อม optional persistent registration, endpoint routing และ side-effect policy ก่อน implement spawn ต้องกำหนด lease/capacity/คืน ID/failed join/restart และ audit DB producers ครบ แยก staging เท่านั้น; อาจกระทบ ServerAgent และ internal protocol ซึ่งต้องรายงานขออนุมัติก่อนเปลี่ยนตามคำสั่งผู้ใช้

ความเสี่ยง B: ขอบเขต regression ใหญ่กว่า movement extraction; failure อาจกระทบ login/map transfer/cleanup จึงต้องมี isolated test environment และทดสอบ real player เปรียบเทียบ

ไม่เลือกทางลัดใช้ real account, fabricated DB CharID, high magic ID, ปิด heartbeat, ปิด DB globally หรือปลอม socket
