# RAN AI PLAYER — Phase 0 Source Analysis

ตรวจสอบ Source ใน `D:\srcuf` วันที่ 19 กันยายน 2026

## ขอบเขตและข้อสรุปย่อ

เอกสารนี้เป็นผลสำรวจโครงสร้างโปรเจกต์และไล่เส้นทางโค้ดที่เกี่ยวข้องกับผู้เล่นจริง ไม่ใช่การ implement AI และไม่ใช่ผลทดสอบ runtime ได้สร้างเฉพาะเอกสารนี้ ไม่ได้แก้ Source, Database, Network protocol หรือบิลด์/เปิดเซิร์ฟเวอร์

สำรวจรายการโปรเจกต์และไฟล์ แล้วอ่าน declaration, function body และ call sites ของระบบด้านล่าง ไม่ได้อ้างว่าอ่านทุกบรรทัดของทุกไฟล์ใน repository รวมไฟล์สำรองและ binary ทั้งหมด การพบชื่อฟังก์ชันในรายงานไม่ได้หมายความว่าเรียกใช้ได้จากภายนอกทันที: หลายฟังก์ชันเป็น internal/member handler และมี precondition

**ผลหลัก:** มีตัวผู้เล่นและ simulation ฝั่ง Server จริง คือ `GLChar` จึงไม่จำเป็นต้องเปิด Client.exe ต่อ AI ในสถาปัตยกรรมเป้าหมาย แต่ระบบปัจจุบันยังไม่มี lifecycle แบบไม่มี connection ที่พร้อมใช้งาน การสร้างตัวละคร, Client ID/Gaea ID, Agent mirror, ready/land-in และการ save/logout ผูกกันอยู่ ต้องแยก transport และ identity อย่างมีขอบเขตก่อน

ชื่อ `AIPlayerManager`, `AIPlayerController`, `AIPerception`, `AICombatController`, `AIWorldSnapshot` และ command adapter ในเอกสารนี้เป็น **ข้อเสนอใหม่ ไม่ใช่ class/function ที่พบว่ามีอยู่แล้ว**

## 1. Project structure

หลักฐาน: [RanOnline.sln](D:/srcuf/RanOnline.sln), [Lib_Client.vcproj](D:/srcuf/Lib_Client/Lib_Client.vcproj:1140)

| กลุ่ม | พาธ | Class/function และหน้าที่ที่ตรวจพบ |
|---|---|---|
| Field process | `D:\srcuf\ServerField\ServerField.cpp` | `WinMain`, `cmdStartOrStop` สร้าง `CFieldServer` และเรียก `Start` |
| Transport/server infrastructure | `D:\srcuf\Lib_Network` | `CFieldServer`, `CAgentServer`, `CLoginServer`, `CSessionServer`; message queues, client manager, DB jobs |
| World/player simulation | `D:\srcuf\Lib_Client\G-Logic` | `GLGaeaServer::FrameMove`, `GLLandMan::FrameMove`, `GLChar::FrameMove`, `GLCrow::FrameMove` |
| Agent game services | `D:\srcuf\Lib_Client\G-Logic\GLAgentServer.cpp` | `GLAgentServer::CreatePC`, `FrameMove`, `DropOutPC` |
| Engine/navigation | `D:\srcuf\Lib_Engine\NaviMesh` | `Actor::GotoLocation`, `Actor::Update`, `NavigationMesh::BuildNavigationPath` |
| Real client | `D:\srcuf\GameClient`, `D:\srcuf\Lib_ClientUI` | solution project `MiniA`; `GLCharacter` และ `GLCharClient` เป็น representation ฝั่ง client |
| Other processes/tools | `D:\srcuf\ServerAgent`, `ServerLogin`, `ServerSession`, `GMTool`, `Editor*`, `GameEmulator`, `GameViewer` | executable/tool projects แยกกัน ไม่ใช่ชื่อแทน Field player |
| Data/build/support | `D:\srcuf\SQL`, `=Include`, `=Library`, `=Lua`, `=TbbLib`, `_Build`, `_RBuildData`, `_bin`, `_Package` | schema/support/build/package; ไม่เปลี่ยนสิ่งเหล่านี้ใน Phase 0 |

ชื่อไลบรารี `Lib_Client` ทำให้เข้าใจผิดได้: มันมี **server game logic ด้วย** ข้อมูลใน `.vcproj` อ้าง `G-Logic\GLChar.cpp`, `GLGaeaServer.cpp`, `GLAgentServer.cpp` จริง ไม่ใช้ไฟล์ `D:\srcuf\GLChar.cpp` ที่วางหลวมอยู่ root เป็นหลักฐานแทนไฟล์ที่ compile

ยังไม่พบ class `AIPlayer` หรือ server-side bot lifecycle สำเร็จรูปจากการค้นใน `Lib_Client`, `Lib_Network`, `GameEmulator`; ไม่ได้สรุปจากชื่อ GameEmulator ว่าใช้แทน AI manager ได้

## 2. GameServer entry point

แหล่งหลัก:

- [ServerField.cpp](D:/srcuf/ServerField/ServerField.cpp:114): `cmdStartOrStop` สร้าง `CFieldServer` และเรียก `Start()`
- [s_CFieldServer.cpp](D:/srcuf/Lib_Network/s_CFieldServer.cpp:216): `CFieldServer::Start` เริ่ม configuration, IOCP, message/client manager, DB manager, worker/update/listen threads และเชื่อม Session
- [DxServerInstance.cpp](D:/srcuf/Lib_Client/DxServerInstance.cpp:303): `DxFieldInstance::FrameMove` ส่งต่อไป `GLGaeaServer::FrameMove`
- [s_CFieldServerThread.cpp](D:/srcuf/Lib_Network/s_CFieldServerThread.cpp:218): `CFieldServer::Update` ประมวลผลข้อความ ก่อนอัปเดตโลก และ flush ส่งข้อความ
- [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1954): `GLGaeaServer::FrameMove` ดูแล reserved removal, map/instant map และระบบโลก

เส้นทาง simulation:

```text
CFieldServer::Start
  → DxFieldInstance::Create → GLGaeaServer::Create
  → update thread: RecvMsgProcess
  → DxFieldInstance::FrameMove
  → GLGaeaServer::FrameMove
  → FrameMoveLandMan / FrameMoveInstantMap
  → GLLandMan::FrameMove → GLChar::FrameMove / GLCrow::FrameMove
  → SendClientFinal
```

Field ส่ง NULL graphics device เข้า field instance ได้ใน startup ที่ตรวจ จึงมีหลักฐานว่า simulation ไม่ต้องอาศัยหน้าต่าง render ต่อผู้เล่น แต่ยังต้องโหลดข้อมูลเกม/animation timing/navigation ที่ logic ใช้

`FrameMoveLandMan` ปัจจุบันวน map แบบ sequential; สาขา `tbb::parallel_for` ในฟังก์ชันนี้ถูก comment ไว้ อย่าตีความการมี option TBB ว่าทุก map ทำงาน parallel อยู่ และอย่าสรุปว่าทั้ง process ไม่มี worker thread

## 3. Player class

| Representation | แหล่ง | หลักฐานความสัมพันธ์ |
|---|---|---|
| Field player | [GLChar.h](D:/srcuf/Lib_Client/G-Logic/GLChar.h:60) | `GLChar : public GLCHARLOGIC, public GLACTOR`; `GLGaeaServer::CreatePC` สร้างและเก็บตัวนี้; `GLChar::FrameMove` ขยับ/ต่อสู้จริง |
| Shared character logic/data | [GLogixExPC.cpp](D:/srcuf/Lib_Client/G-Logic/GLogixExPC.cpp:1394) | `GLCHARLOGIC::CALCDAMAGE`, `CHECHSKILL`, `ACCOUNTSKILL`, HP/MP/SP, skills/equipment logic |
| Agent player mirror | [GLCharAG.h](D:/srcuf/Lib_Client/G-Logic/GLCharAG.h:7) | `GLCharAG : public GLCHARAG_DATA`; `GLAgentServer::CreatePC` และ social handlers ใช้ตัวนี้ |
| Local client player | [GLCharacter.h](D:/srcuf/Lib_Client/G-Logic/GLCharacter.h:144) | `GLCharacter : public GLCHARLOGIC, public GLCOPY`; ไม่ใช่วัตถุที่ `CreatePC` ฝั่ง Field คืน |
| Other player on client | [GLCharClient.h](D:/srcuf/Lib_Client/G-Logic/GLCharClient.h:34) | `GLCharClient : public GLCOPY`; รับข้อมูลและแสดงผู้เล่นอื่น |
| Monster/NPC on Field | [GLCrow.h](D:/srcuf/Lib_Client/G-Logic/GLCrow.h:31) | `GLCrow : public GLCROWLOGIC, public GLACTOR`; มี `FrameMove`, `ReceiveDamage` |

ควรให้ controller ควบคุม `GLChar` จริง เพื่อใช้ inventory, skills, damage, rewards, replication เดิม ไม่เปลี่ยน `GLCrow` ให้แค่หน้าตาเหมือนผู้เล่นแล้วหวังว่าจะได้สิทธิ์ Party/Guild/PK เท่าผู้เล่น

## 4. Player lifecycle

เส้นทางปกติที่ตรวจพบ (ลูกศรแสดงลำดับเชิงระบบ มี DB/message queue คั่น ไม่ใช่ direct call ทุกคู่):

```text
Login service: version/server list
 → Agent account authentication + client-manager identity
 → เลือก character / CAgentServer::MsgGameJoin
 → CGetChaInfoAndJoin::Execute (DB → Agent data)
 → CAgentServer::MsgAgentReqJoin → GLAgentServer::CreatePC
 → join Field / bind client identity
 → CGetChaInfoAndJoinField::Execute (DB → SCHARDATA2)
 → internal SNETJOIN2FIELDSERVER → CFieldServer::MsgFieldReqJoin
 → GLGaeaServer::CreatePC → GLChar::CreateChar → DropPC
 → RequestLandIn → GLChar::GetViewAround → GLLandMan::RegistChar
 → GLChar::MsgReady clears EM_ACT_WAITING
 → command handling + FrameMove
 → ReserveDropOutPC → ClearReservedDropOutPC
 → save character/vehicle/pets as applicable → DropOutPC → release
```

แหล่งยืนยัน:

- [s_CLoginServerMsg.cpp](D:/srcuf/Lib_Network/s_CLoginServerMsg.cpp:12): `CLoginServer::MsgProcess`, `MsgVersion`, `MsgSndGameSvrInfo`; ไม่ใช่จุดเดียวที่ทำ authentication ทั้งหมด
- [s_CAgentServerMsgLogin.cpp](D:/srcuf/Lib_Network/s_CAgentServerMsgLogin.cpp:588): `CAgentServer::MsgLogIn`, `MsgLogInBack`; ตรวจ packet/account state, encryption/CRC/channel ตามเส้นทางที่ใช้งาน
- [s_CAgentServerMsg.cpp](D:/srcuf/Lib_Network/s_CAgentServerMsg.cpp:714): `MsgGameJoin` ตรวจ `IsAccountPass` และ GameGuard ตาม config ก่อน queue `CGetChaInfoAndJoin`
- [s_CDbActionGame.cpp](D:/srcuf/Lib_Network/s_CDbActionGame.cpp:371): `CGetChaInfoAndJoin::Execute`; และ `CGetChaInfoAndJoinField::Execute` โหลด character/inventory แล้ว queue join
- [s_CFieldServerMsg.cpp](D:/srcuf/Lib_Network/s_CFieldServerMsg.cpp:324): `MsgFieldReqJoin` ตรวจ loaded user ตรงกับ client manager และใช้ Gaea ID ที่ manager จัดไว้
- [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1619): `ReserveDropOutPC`, `ClearReservedDropOutPC`, `SaveCharDB`, `DropOutPC`

ข้อสังเกตสำคัญ: [CSessionServer::MsgGameJoinOK](D:/srcuf/Lib_Network/s_CSessionServerMsg.cpp:695) มี body ส่วนอัปเดต roster/DB ถูก comment ไว้ ไม่ควรยกข้อความใน comment มาอ้างว่าเป็นขั้นตอน active ปัจจุบัน Session ยังมี server registry, channel info และ routing จาก `MsgProcess`, `MsgServerInfo`, `MsgServerChannelInfo`

## 5. Spawn flow

แหล่ง: [GLGaeaServer::CreatePC](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:588), [GLChar::CreateChar](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:489), [DropPC](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1472), [GetViewAround](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:903), [RequestLandIn](D:/srcuf/Lib_Client/G-Logic/GLGaeaServerMsg.cpp:1330), [MsgReady](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:195)

`CreatePC(PCHARDATA2, dwClientID, dwGaeaID, ...)` ต้องมีข้อมูลตัวละครจริงตามรูปแบบ ไม่มี socket pointer ใน signature แต่ต้องมี logical identity ถูกต้อง:

- Gaea ID ต้องอยู่ในขอบเขต `m_dwMaxClient`; Client ID ต้องอยู่ในขอบเขต `m_dwMaxClient*2`
- ตรวจ slot ซ้ำ, ชื่อซ้ำ, ClientID map ซ้ำ และ user ที่ยังรอ DB save
- `NEW_CHAR` → `SetGLGaeaServer` → หา map/gate/ตำแหน่ง → `CreateChar`
- `CreateChar` ตั้งข้อมูล/nav/equipment และ `EM_ACT_WAITING`
- `DropPC` เพิ่ม `m_PCArray`, global/map lists, name/client/persistent-character-ID lookup
- ตอน `DropPC` ยังไม่ได้ลง spatial cell เสร็จ: `RequestLandIn` → `GetViewAround` เรียก `RegistChar` และตั้ง `EM_GETVA_AFTER`
- `MsgReady` ปลด waiting; `IsValidBody` ไม่ยอมให้ waiting เป็นตัวพร้อมทำงาน

ดังนั้นแค่ `new GLChar` หรือ `CreatePC` ไม่เพียงพอให้ AI ปรากฏและเล่นได้ครบ ห้ามแก้ด้วยการส่ง Client ID=0/GAEAID_NULL หรือใช้ ID ของผู้เล่นจริง ต้องมี allocator และ activate/deactivate lifecycle ที่พิสูจน์ได้ก่อน

## 6. Movement flow

แหล่ง: [GLCharMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:203) (`MsgMoveState`, `MsgGoto`), [GLChar.cpp](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:715) (`SetPosition`, `SetNavi`, `TurnAction`, `GetMoveVelo`, `FrameMove`), [actor.cpp](D:/srcuf/Lib_Engine/NaviMesh/actor.cpp:418) (`Actor::GotoLocation`, `Update`, `SetPosition`)

```text
SNETPC_GOTO → MsgGoto
 → ตรวจ body/stun/death/market/ตำแหน่งและเงื่อนไข action
 → TurnAction(GLAT_MOVE) → Actor::GotoLocation
 → NavigationMesh collision / LineOfSightTest / BuildNavigationPath
 → SNETPC_GOTO_BRD
 → GLChar::FrameMove → Actor::Update(dt) → m_vPos / m_vDir
```

Client ส่ง intent และ position ประกอบ แต่ Server มี path movement และ authoritative position update ด้วย `MsgGoto` มี correction เมื่อระยะ client/server เกินเกณฑ์ และ `Actor::GotoLocation` แบบปลาย ray ใช้ collision หา destination/cell ก่อนสร้าง path

`SetPosition` ตั้งตำแหน่ง/หยุด actor เหมาะกับ relocation ไม่ใช่ทางลัดเดินปกติ `TurnAction` และ `m_actorMove.Stop()` หยุด action/path; direction อัปเดตจาก next position ภายใน `FrameMove` ไม่จำเป็นให้ AI หมุนโมเดลเอง

Hook ที่เสนอ: แยก validated move intent จาก `MsgGoto`; คงข้อจำกัดความเร็ว, nav, broadcast และ server tick เดิม ห้ามเรียก `Actor::Update` ซ้ำจาก AI เพราะจะเดินสองรอบต่อ tick ห้าม pathfind ทุก frame โดยไม่มี budget

## 7. Combat flow

แหล่ง: [GLChar::MsgAttack](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:493), [GLChar::AttackProcess](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:2868), [GLCHARLOGIC::CALCDAMAGE](D:/srcuf/Lib_Client/G-Logic/GLogixExPC.cpp:1394), [GLChar::DamageProc](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:2612), [GLChar::ReceiveDamage](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:1929)

```text
SNETPC_ATTACK → MsgAttack
 → IsValidBody / peace-zone / GetTarget / range / IsReActionable / PK rules
 → weapon + animation/division validation
 → BEGIN_ATTACK / PreStrikeProc → TurnAction(GLAT_ATTACK) → ATTACK_BRD
 → FrameMove → AttackProcess → strike timing + target/LOS checks
 → GLCHARLOGIC::CALCDAMAGE → DamageProc → ToDamage
 → target GLACTOR::ReceiveDamage → HP mutation / attacker attribution
 → ATTACK_DAMAGE / ATTACK_DAMAGE_BRD → death/reward logic
```

`GetTarget` อยู่ [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1340): เลือกตาม `STARGETID`/`CROW_PC`, `CROW_MOB`, `CROW_NPC` ฯลฯ และ branch PC ตรวจ map ตรงกัน แต่การ resolve ได้ **ไม่เท่ากับมองเห็นหรือโจมตีได้**

`AttackProcess` ใช้ animation strike keys และเช็ค LOS ตอนเกิด hit ใน source ปัจจุบัน; ไม่ใช่หัก HP ทันทีเมื่อ packet ถึง `DamageProc` ยังมี low-SP/PK modifiers, state blow และ broadcasts จึงห้ามให้ AI เรียก `ReceiveDamage` หรือแก้ HP เป้าหมายโดยตรง

`MsgAttackCancel` ยกเลิก/แจ้ง action; controller ต้อง handle เป้าหมายหาย/ตาย/หลุดระยะด้วยผลจาก validation ไม่ฝืนทับ state

## 8. Skill flow

แหล่ง:

- [GLSkill.h](D:/srcuf/Lib_Client/G-Logic/GLSkill.h:70): `GLSkillMan::GetData`, `LoadFile`; `SNATIVEID` แยก Main/Sub ID
- [GLCharSkillMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharSkillMsg.cpp:359): `GLChar::MsgReqSkill`, helper `IsSkillTargetInRange`
- [GLogixExPC.cpp](D:/srcuf/Lib_Client/G-Logic/GLogixExPC.cpp:3988): `GLCHARLOGIC::CHECHSKILL` (สะกดตาม source), `ACCOUNTSKILL`; [UPDATESKILLDELAY](D:/srcuf/Lib_Client/G-Logic/GLogixExPC.cpp:3796)
- [GLChar.cpp](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:3100): `SkillProc`, `SkillProcess`, `VAR_BODY_POINT`, `STATEBLOW`
- [GLLandMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLLandMan.cpp:2838): `RegSkillAct`, `RegSkillActEx`, `UpdateSkillAct`, `DoSkillAct`, `DoSkillActEx`

Flow: `MsgReqSkill` ตรวจ skill data/learned skill, body, peace zone, equipped items, resources, cooldown, target count, target range/LOS และ hostility → เก็บ targets/active skill → `PreStrikeProc` → `TurnAction(GLAT_SKILL)` → `ACCOUNTSKILL` → cast feedback/broadcast → `SkillProcess` รอ strike → `SkillProc` คำนวณ damage/effects และส่งเข้า land skill actions → `DoSkillAct` เปลี่ยน HP/MP/SP; `DoSkillActEx` ประมวลผลผลประกอบ รวม cure และ `STATEBLOW`

รายละเอียดสำคัญ:

- `CHECHSKILL` ใช้ `m_ExpSkills` และ `m_SKILLDELAY` ตรวจเรียนแล้ว/ติด delay, weapon/ammunition, HP/MP/SP/CP, prohibit flags
- `ACCOUNTSKILL` คิด delay ผ่าน `GLOGICEX::SKILLDELAY`, state factor, `APPLY_MSGDELAY` และลง `m_SKILLDELAY` พร้อมบัญชีทรัพยากร; `UPDATESKILLDELAY` ลดเวลา/ลบรายการหมดอายุ
- `MsgReqSkill` อนุญาตกรณี NOTSP บางส่วนในเส้นทาง low-SP จึงไม่ควรสร้าง validator ใหม่ที่ตีความทุก non-OK เหมือนกัน
- Buff/debuff อยู่ใน skill effect/state structures เช่น `SSKILLACTEX`, `SSTATEBLOW`; `GLLandMan::DoSkillActEx` เรียก `RECEIVE_SKILLFACT` และส่ง `SNETPC_SKILLHOLD_BRD` สำหรับผล skill ค้าง รวมทั้ง `CURE_STATEBLOW`/`STATEBLOW` สำหรับสถานะ ไม่ควรตั้ง flag ตรงแล้วข้าม lifetime/replication
- ปัจจุบัน `SkillProcess` มี delayed-impact test 0.30 วินาทีสำหรับ enemy ranged/magic และคอมเมนต์ lock target at cast; ไม่ควรสมมติว่า normal attack กับ skill เช็ค range/เวลาเหมือนกันทุกจุด
- แม้ไม่มี Client.exe ก็ยังต้องมี animation timing tables ฝั่ง Server ที่ skill ใช้ หากตารางว่างบาง path จะไม่ execute

AICombatController ควรเลือก skill ที่ตัวเองเรียนและมีทรัพยากร แล้วเข้าทาง validated command เดิม ไม่เรียก `SkillProc` โดยตรงเพราะจะข้าม cast/cooldown/resource setup

## 9. Item/Potion flow รวม Inventory, Loot, EXP

แหล่งหลัก: [GLCharInvenMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharInvenMsg.cpp:5001), [GLCharEx.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:2117), [GLLandMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLLandMan.cpp:440)

### Potion

`GLChar::MsgReqInvenDrug` คือเส้นทางใช้ยาใน inventory ที่ตรวจจริง:

1. ตรวจ body และ item ที่ช่อง inventory
2. `CheckCoolTime`, ประเภทยา, duel recovery limit, PK restrictions, prohibit potion และ map block HP potion
3. ตรวจ HP/MP/SP ว่าเต็มหรือไม่ แล้วใช้ผลฟื้นฟูแบบจำนวน/เปอร์เซ็นต์ หรือ cure state
4. `DoDrugInvenItem` หักจำนวน/ลบ item, ตั้ง item cooldown/activity/log และส่ง inventory update
5. `MsgSendUpdateState` แจ้งค่าปัจจุบัน

**`DoDrugInvenItem` ที่บรรทัด 27 ไม่ใช่ UsePotion ครบวงจร** มันจัดการการใช้สิ้นเปลือง/สถานะไอเท็ม ไม่ทำ healing แทน `MsgReqInvenDrug` การเรียกเดี่ยว ๆ อาจเสียยาโดยไม่ฟื้น HP

มี `GLChar::AutoPotionReaction` ใน [GLCharMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:5483) เป็น server automatic potion path อยู่แล้ว แต่ใช้ auto-system config/quickslot/threshold และเงื่อนไขของมัน ไม่ใช่ generic AI API และยังไม่ควรถือว่าครอบคลุมกฎทุกข้อของ manual potion เท่ากัน

ข้อเสนอ `UsePotion` ในอนาคต: แยก core จาก `MsgReqInvenDrug` ให้ player request และ AI ใช้ร่วมกัน คง validation → effect → consume → cooldown → update ลำดับเดิม ไม่ต้องสร้าง packet ปลอมเมื่อแยก adapter แล้ว

### Inventory / drop / loot

`m_cInventory` เป็นข้อมูลของตัวละคร; `MsgReqFieldToInven` บรรทัด 1189 resolve dropped item ใน map และตรวจ body/distance/item conditions ก่อนส่งเข้า inventory ตรวจ `IsTakeItem(m_dwPartyID,m_dwGaeaID)` เพื่อสิทธิ์เก็บ และมี `GLPARTY_FIELD::DOITEM_ALLOT` สำหรับการแบ่งของ ส่วน `IsInsertToInven`, `InsertToInven`, `InsertPileItem`, `DeletePileItem` จัดการพื้นที่/กอง/ย้ายรายการ

`GLLandMan::DropGenItem`, `DropItem`, `RequestGenItemFieldFB` สร้าง world drop โดยมี hold group/hold ID และข้อมูล item generation; ไม่ควรทำฟาร์มโดยเพิ่มไอเท็มเอง เพราะจะข้ามสิทธิ์ loot, capacity, party distribution และ audit ทางเศรษฐกิจ การ implement ต้องทดสอบ ownership/expiry/party modes ใน pickup path ครบ ไม่ได้ยืนยันความถูกต้องทุก branch จาก Phase 0 นี้

### EXP / Level

`GLChar::CalculateReceveExp`, `ReceiveExp`, `ReceivePartyExp`, `ReceiveKillExp`, `ReceiveAttackExp` อยู่ `GLCharEx.cpp` ใช้ target/party และ rate เดิมก่อนปรับ `m_sExperience` ส่วน `GLCHARLOGIC::LEVLEUP` อยู่ [GLogixExPC.cpp](D:/srcuf/Lib_Client/G-Logic/GLogixExPC.cpp:3539) เป็น level-up logic (สะกดตาม source)

Farm จึงควรประกอบด้วยมองเห็น → เดิน → ต่อสู้ → death/reward เดิม → pickup เดิม ไม่เรียก ReceiveExp หรือสร้าง item เพื่อให้ดูเหมือนตีสำเร็จ ต้องตกลงว่า AI มีสิทธิ์นำเงิน/ไอเท็ม/EXP เข้าระบบจริงหรือไม่ก่อนเปิดใช้

## 10. Death / Resurrection / Respawn

แหล่ง: [GLChar::DoFalling](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:6328), [GLCharMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:980), [GLGaeaServer::RequestReBirth](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1824), [GLAgentServerMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLAgentServerMsg.cpp:1350)

HP เปลี่ยนผ่าน `ReceiveDamage`/`VAR_BODY_POINT`; `FrameMove` และบาง damage paths เรียก `DoFalling` เมื่อเงื่อนไขตายถึง `DoFalling` มี duel outcome/reward/attacker attribution ไม่ใช่เพียงเล่น animation

`MsgReqReBirth` ตรวจ `EM_ACT_DIE` และ death timer → `DoReBirth2StartMap` → `RequestReBirth` → recover/action reset/EXP penalty, pet/summon/vehicle handling → feedback ไป Agent

`RequestReBirth` resolve map/gate → `SaveLastCall` → `ResetViewAround` → ถอน map/spatial nodes → `SetNavi` ตำแหน่งใหม่ → ใส่ map list ใหม่; การ `RegistChar` ถูกเลื่อนไป `RequestLandIn` อีกครั้ง เช่นเดียวกับ login ไม่ใช่แค่ตั้ง HP แล้วจบ

มี `MsgReqRevive`, `DoRevive2Skill` สำหรับการฟื้นด้วย item/skill และ `PVPTyrannyRevive`, `PVPEmperiumRevive` ใน `GLChar.cpp` สำหรับ event paths ส่วน Agent มี `MsgReqReBirth`, `MsgReBirthOutFb`, `MsgReqReBirthFB` รองรับ routing/ย้าย Field

AI ต้องมี state dead/waiting/relocating และรอ activate สำเร็จ ห้าม bypass death timer/EXP penalty และห้ามส่งคำสั่งเก่าหลังย้าย map หรือ slot ถูก reuse

## 11. Map / Field / NPC และ Event systems

แหล่ง: [GLLandMan.h](D:/srcuf/Lib_Client/G-Logic/GLLandMan.h:262), [GLLandMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLLandMan.cpp:2435), [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:1931), [GLCrow.cpp](D:/srcuf/Lib_Client/G-Logic/GLCrow.cpp:1234)

`GLGaeaServer` ถือ maps; `GLLandMan : GLLevelFile` ถือ navigation, gates, spatial tree, player/crow/drop lists และ delayed skill actions `FrameMove` ของ map อัปเดต actors ส่วน `GLCrow` เป็น monster/NPC ที่ resolve ผ่าน map `GetCrow`; การเป็น NPC ไม่ใช่สิทธิ์ให้โจมตีอัตโนมัติ ต้องผ่าน target/action rules

Environment snapshot ควรใช้ map identity, ตำแหน่ง self และ flags ที่เกี่ยวข้อง เช่น `IsPeaceZone`, `IsFreePK`, club/event map flags; safe zone ไม่ควรสรุปจาก map ID เพียงอย่างเดียวเมื่อ actor/state มีข้อจำกัดเพิ่มเติม

Event integration ที่พบจริง:

| ระบบ | File / class / function | ความเชื่อมโยง |
|---|---|---|
| Club War | [GLCharClubMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharClubMsg.cpp:539), `GLChar::MsgClubCDCertify`; [GLGuidance.cpp](D:/srcuf/Lib_Client/G-Logic/GLGuidance.cpp), `GLGuidanceFieldMan` | handler ตรวจ/เรียก `CheckCertify`, `DoCertify`; ใช้ guild, map, character ID และเงื่อนไขกิจกรรม |
| Tyranny | [GLPVPTyrannyField.cpp](D:/srcuf/Lib_Client/G-Logic/GLPVPTyrannyField.cpp:490), `GLPVPTyrannyField::TowerCapture`; `GLCrow::TyrannyResetTower` | tower/ฝ่าย school และตัวละครใช้ `PVPTyrannyRevive` |
| EMP | [GLPVPEmperiumField.cpp](D:/srcuf/Lib_Client/G-Logic/GLPVPEmperiumField.cpp:513), `GLPVPEmperiumField::EmperiumCapture` | reject CLUB_NULL/ไม่อยู่ battle; ส่ง `SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE` ไป Agent |
| EMP Agent | [GLPVPEmperiumAgentEmperium.cpp](D:/srcuf/Lib_Client/G-Logic/GLPVPEmperiumAgentEmperium.cpp:28), `GLPVPEmperiumAgent::EmperiumCapture`; `GLPVPEmperiumAgent::FrameMove` | ownership/event state ไม่จบที่ local tower ใน Field |

`GLCrow.cpp` มีการเรียก EMP capture จาก damage logic ดังนั้น AI ควรตี tower ด้วย combat เดิม ไม่เรียก `EmperiumCapture` เพื่อยึดเสาเอง ความสามารถเล่นกิจกรรมครบยังต้อง audit registration/team/transfer/rewards เพิ่มรายกิจกรรม

## 12. Nearby entity lookup และ WorldSnapshot แบบไม่โกง

แหล่ง: [GLLandMan::DetectPC](D:/srcuf/Lib_Client/G-Logic/GLLandMan.cpp:1778), `DetectCROW` บรรทัด 1845, [GLChar::UpdateViewAround](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:1486), `IsInViewAround` บรรทัด 1429, [GLChar::IsVisibleDetect](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:745), [MsgSendUpdateState](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:46)

`DetectPC` ค้น spatial nodes, คิดระยะ, sort และจำกัดจำนวน แต่ **ไม่กรอง invisible/GM/hostility/LOS ให้ครบ** ผลเป็น pointer ไป scratch vectors ของ map (`m_vTempPC`, `m_vDetectPC`; crow มี buffer ของมัน) ซึ่งถูกล้างเมื่อค้นครั้งถัดไป ห้ามส่ง pointer/vector นี้ให้ async AI ใช้ต่อ

`UpdateViewAround` branch PC ที่อ่านเช็คพื้นที่/Client ID และเก็บ `m_arrayFieldPC` โดยไม่มี `IsVisibleDetect` ใน branch นั้น จึงห้ามใช้ membership ของ view เป็นหลักฐานเดียวว่า AI มองเห็นตัวล่องหนได้อย่างยุติธรรม อีกทั้งมี GM camera range พิเศษ ห้ามนำมาใช้กับ AI

`IsVisibleDetect` คืน false สำหรับ `EM_REQ_VISIBLENONE`/`EM_REQ_VISIBLEOFF` และพิจารณา `m_bINVISIBLE` กับสิทธิ์ receiver; AI ต้องใช้สิทธิ์ธรรมดาและตรวจร่วมกับ range/map/LOS นี่เป็นข้อเสนอ filter เพิ่ม ไม่ใช่การรับรองว่าผู้เล่นจริงและ server visibility ทุก branch ตรงกันแล้ว

| Snapshot ที่เสนอ | แหล่งภายใน | ขอบเขตที่อนุญาต |
|---|---|---|
| Self | `GLChar` / `GLCHARLOGIC`: `m_sHP`, `m_sMP`, `m_sSP`, level/class, `m_vPos`, `m_TargetID` | ค่าส่วนตัวของ AI รวม inventory/learned skills/cooldowns ของตัวเอง |
| Nearby player | `DetectPC` + `GLChar` identity/position + visibility filter | runtime ID/name/ตำแหน่งที่เห็น, ระยะคำนวณ, public guild/party relation; ไม่ copy ทั้ง GLChar |
| HP ผู้เล่นอื่น | `MsgSendUpdateState` แยก own, party, confront/view messages | เปิดเฉพาะเท่าที่ผู้รับมีสิทธิ์เห็น; ถ้ายังพิสูจน์ UI visibility ไม่ครบ ให้ unknown หรือระดับ/เปอร์เซ็นต์ ไม่อ่าน exact HP ทุกคน |
| Monster/NPC | `DetectCROW`, `GetCrow`, `GLCrow`/`GLACTOR` | identity/type/position ที่มองเห็นและข้อมูล HP ที่ UI แสดงได้; ไม่เปิด aggro/hidden plan ทั้งหมด |
| Environment | `GLLandMan`, event controllers | map/safe/PvP context และ state ที่ประกาศผู้เล่น; ไม่ส่ง hidden timers/secret registrations/ตำแหน่งศัตรูทั่วโลก |

Snapshot ต้องเป็น immutable value copy มี tick/time, map, entity generation token (เสนอใหม่), entity cap และข้อมูลหมดอายุได้ Last-seen memory เก็บเวลา/ความไม่แน่นอน ห้ามอัปเดตศัตรูที่หายจากสายตาด้วยข้อมูล server ลับ

ก่อน execute intent ต้อง resolve entity และ revalidate อีกครั้ง การเห็นเมื่อ snapshot สร้างไม่รับประกันว่ายังอยู่/ยังเห็นเมื่อสั่งโจมตี

## 13. Party system

แหล่ง: [GLAgentServerMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLAgentServerMsg.cpp:2092) (`MsgPartyLure`, `MsgPartyLureTarAns`, `MsgPartySecede`, `MsgPartyDissolve`), [GLParty.cpp](D:/srcuf/Lib_Client/G-Logic/GLParty.cpp:74) (`GLPARTY::ADDMEMBER`, `DELMEMBER`), [GLPartyFieldMan.cpp](D:/srcuf/Lib_Client/G-Logic/GLPartyFieldMan.cpp:148) (`MsgPartyFNew`, `MsgPartyAdd`, `MsgPartyDel`, `MsgProcess`), [GLPartyField.cpp](D:/srcuf/Lib_Client/G-Logic/GLPartyField.cpp:103) (`GLPARTY_FIELD::ADDMEMBER`)

Agent เป็นเจ้าของ invitation/membership: acceptance ตรวจ master/target, invitation record, answer, party capacity/options ก่อน `m_cPartyMan.NewParty`/`ADDMEMBER`; สร้าง `SNET_PARTY_FNEW` และ `SENDTOALLCHANNEL` ให้ Field mirror สมาชิก

Field ใช้ `GLPARTY_FIELD`/`GLPartyFieldMan` กับ EXP/loot/HP updates และ map membership ดังนั้นตั้ง `GLChar::m_dwPartyID` อย่างเดียวไม่สร้าง party ที่ถูกต้อง AI ต้องมี Agent representation และรับ invitation/ตอบรับผ่าน policy เดิมก่อนจะใช้กับผู้เล่นจริงได้ครบ

## 14. Guild system

แหล่ง: [GLCharClubMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharClubMsg.cpp:217) (`GLChar::MsgClubMemberReq`, `MsgClubMemberAns`, `MsgClubNew`, `MsgClubCDCertify`), [GLCharAGClub.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharAGClub.cpp:14) (`GLCharAG::MsgClubMemberReqAgt`, `MsgClubMemberDel`, `MsgClubMemberSecede`), [GLClubMan.h](D:/srcuf/Lib_Client/G-Logic/GLClubMan.h:268) (`GLCLUB`, `GLClubMan`)

Agent membership handler ตรวจผู้ขอ, join-block time, guild battle, authority, สมาชิกซ้ำ/เต็ม ก่อน `GLCLUB::AddMember`, เปลี่ยน Agent guild ID, queue `CAddClubMember` ไป DB และ broadcast `SNET_CLUB_MEMBER_ADD_2FLD`

Guild จึงผูก persistent CharID, DB, Agent, Field และ event ownership เปลี่ยน `m_dwGuild` อย่างเดียวไม่ครบและเสี่ยงทำข้อมูลสมาชิกเพี้ยน v0.1 ควรปิดการสร้าง/แก้ guild จริงจน identity/persistence policy ผ่านการทดสอบ

## 15. PvP / PK

แหล่ง: [GLCharMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:493) (`MsgAttack`), [GLCharSkillMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharSkillMsg.cpp:359) (`MsgReqSkill`), [GLChar.cpp](D:/srcuf/Lib_Client/G-Logic/GLChar.cpp:6328) (`DoFalling`, `DamageProc`, `PKIncreaseScore`, `PKIncreaseDeath`, `ClubBattleSetPoint`)

Normal attack/skill ตรวจ peace zone, target reaction, duel/confront, immunity, school/club/event conditions หลาย branch ก่อนอนุญาตและปรับผล PK `DoFalling` มี reward/duel consequences; server มี ranking และ killer attribution ที่เกี่ยวข้องด้วย

ข้อเสนอ relation ใน snapshot ควรเป็นผล policy เช่น friendly/hostile/attack-not-allowed/unknown ไม่ใช่ `guild != self.guild` แล้วถือเป็นศัตรูทั้งหมด การเลือกเป้าและการ execute ต้องตรวจสิทธิ์แยกกัน และ **ห้าม AI ข้าม validator เพราะเป็น server-origin**

ต้องทดสอบคะแนน PK/EMP/Tyranny, loot และ guild consequences เพื่อไม่ให้ AI เป็นช่องปั๊มรางวัล ก่อนเปิด PvP จริง

## 16. Chat system

แหล่ง: [GLAgentServer::ChatMsgProc](D:/srcuf/Lib_Client/G-Logic/GLAgentServerMsg.cpp:366), [GLGaeaServer::ChatMsgProc](D:/srcuf/Lib_Client/G-Logic/GLGaeaServerMsg.cpp:221), [GLChar::SendMsgViewAround](D:/srcuf/Lib_Client/G-Logic/GLCharEx.cpp:1382), [s_NetGlobal.h](D:/srcuf/Lib_Network/s_NetGlobal.h:5169)

| Channel | Flow จริง |
|---|---|
| Normal | Agent ตรวจ block/rate state → `SENDTOFIELD` → Field `ChatMsgProc` ตรวจอีกครั้ง → `NET_CHAT_FB` → `SendMsgViewAround` |
| Party | Agent resolve `GLCharAG`/party → `SENDTOPARTY` |
| Guild | Agent resolve `GLCLUB`, วนสมาชิก online และตรวจ guild ตรง → `SENDTOCLIENT` |
| Whisper | Agent name lookup, friend/block rules → `NET_CHAT_FB` ถึง target; Field มี local private branch แต่ใช้แทน cross-field Agent path ไม่ได้ |
| Global/system | `NET_CHAT_CTRL_FB`; global branch มี GM privilege check; `GLAgentServer::MsgServerGeneralChat`, `CSessionServer::MsgSndChatGlobal` เป็น server-generated paths |

`NET_CHAT`, `NET_CHAT_FB`, `NET_CHAT_CTRL_FB` อยู่ `s_NetGlobal.h` ข้อเสนอ `SendChat` สำหรับ AI ต้องผูกกับชื่อ/identity ของ AI และผ่าน block/rate/channel/party/guild rules เดิม ไม่ใช้ GM global เพื่อเลียนแบบ normal chat

การอ่านแชต AI ต้อง hook เฉพาะข้อความที่ผ่านการเลือกผู้รับแล้วและส่งถึง AI นั้น ไม่ดัก queue กลางแล้วเห็น whisper/party ทุกคน ต้องมี inbound event delivery แทน client socket ที่ไม่มีอยู่ Personality/Memory ภายหลังรับเฉพาะข้อความที่ได้รับจริง พร้อมจำกัดข้อมูลส่วนบุคคลและการเก็บประวัติ

## 17. Network architecture

แหล่ง: [s_CFieldServerMsg.cpp](D:/srcuf/Lib_Network/s_CFieldServerMsg.cpp:21) (`CFieldServer::MsgProcess`), [GLGaeaServerMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServerMsg.cpp:105) (`SENDTOCLIENT`, `SENDTOCLIENT_ONMAP`, `MsgProcess`), [GLCharMsg.cpp](D:/srcuf/Lib_Client/G-Logic/GLCharMsg.cpp:4563) (player dispatch), [s_NetGlobal.h](D:/srcuf/Lib_Network/s_NetGlobal.h:2916) (`NET_MSG_GENERIC`)

Field socket/message queue → client-manager mapping `GetSlotFieldAgent`/Gaea ID → `GLGaeaServer::MsgProcess` → player/map subsystem handler แยกจาก Agent social/auth routing และ Session server/channel routing

| Intent/ผล | ตัวอย่างข้อมูลจริง | Handler |
|---|---|---|
| Move | `SNETPC_GOTO`, `SNETPC_GOTO_BRD` | `GLChar::MsgGoto` |
| Attack | `SNETPC_ATTACK`, `SNETPC_ATTACK_DAMAGE`, `SNETPC_ATTACK_DAMAGE_BRD` | `MsgAttack`, `DamageProc` |
| Skill | `SNETPC_REQ_SKILL`, `SNETPC_REQ_SKILL_BRD` | `MsgReqSkill`, skill action pipeline |
| Potion | inventory-drug request, inventory/state updates | `MsgReqInvenDrug` |
| Respawn | `SNETPC_REQ_REBIRTH`, `SNETPC_REQ_REBIRTH_FB` | Field/Agent rebirth handlers |
| Spawn/view | `ReqNetMsg_Drop`, view registration/removal | `GetViewAround`, `UpdateViewAround`, `ResetViewAround` |
| Chat | `NET_CHAT`, `NET_CHAT_FB` | Agent/Field `ChatMsgProc` |

Outbound ไม่ได้ผ่าน wrapper เดียวทุกจุด: `SENDTOCLIENT_ONMAP` เรียก `m_pMsgServer->SendClient` โดยตรง ขณะที่ `GLGaeaServer::SENDTOCLIENT` มี side effect ของ money update ส่ง rich ranking ไป Agent ด้วย การเปลี่ยน wrapper เป็น no-op สำหรับ AI โดยไม่แยก side effect อาจทำข้อมูลเกมตกหล่น

`SNETJOIN2FIELDSERVER` ที่ส่งจาก DB worker มี pointer ของ `SCHARDATA2` เป็น internal queue message ไม่ใช่ packet ที่ควรให้ external AI/network สร้างหรือ serialize ใช้เอง

Phase 0 ไม่แก้ protocol ในอนาคตเป้าหมายคือ local typed commands ใช้ core ร่วมกับ packet handlers; การเพิ่ม Agent identity bridge อาจต้องแก้ internal routing จึงยังรับรองไม่ได้ว่าจะไม่ต้องแตะ inter-server protocol เลย

## 18. Session dependency และคำตอบเรื่องไม่มี Client connection

หลักฐานร่วม: `CreatePC`/`DropPC`/`DropOutPC` ใน [GLGaeaServer.cpp](D:/srcuf/Lib_Client/G-Logic/GLGaeaServer.cpp:588), `MsgFieldReqJoin` ใน [s_CFieldServerMsg.cpp](D:/srcuf/Lib_Network/s_CFieldServerMsg.cpp:324), `CloseClient` ใน [s_CFieldServer.cpp](D:/srcuf/Lib_Network/s_CFieldServer.cpp:499), Agent mirror/social sections 4, 13, 14, 16

| Dependency | ความหมายต่อ AI |
|---|---|
| Runtime GaeaID | ใช้ array indexes, target IDs, party; ต้องไม่ชน reserved/real player และไม่ reuse กับงานค้าง |
| ClientID | ใช้ send route, duplicate checks, Agent field mapping; ไม่ใช่ optional แบบตั้งศูนย์ได้ |
| UserID / CharID / name | lookup, duplicate guard, DB save, damage logs, guild membership; ต้องมี policy แยกจาก account จริง |
| Agent `GLCharAG` | party/guild/whisper/map transfer ต้องพึ่งข้อมูลนี้ |
| Ready/land-in | ตัวละครต้อง activate แม้ไม่มี client มาส่ง ready; ต้อง preserve registration order |
| Heartbeat/disconnect | physical connection lifecycle ปัจจุบันทำให้ reserve dropout; AI ต้องเป็น local endpoint ที่ explicit ไม่ใช่ปิด heartbeat ของคนจริง |
| Persistence | `ClearReservedDropOutPC` save DB/vehicle/pets และ cleanup; ห้ามใช้ user ปลอมกับ save path จริงโดยไม่ออกแบบ |

**คำตอบ:** ตัว `GLChar` สามารถเป็นฐานของผู้เล่นที่ไม่มี Client.exe ได้ เพราะมี movement/combat/tick ฝั่ง Server จริง แต่ **ยังไม่มี safe supported no-connection creation path ที่พิสูจน์ว่าใช้ได้ทันทีใน Source นี้** `CreatePC` ไม่รับ socket pointer เป็นสัญญาณที่ดี ไม่ใช่หลักฐานว่าปลด session สำเร็จแล้ว

ห้ามแก้ด้วยปิด authentication/GameGuard/CRC/heartbeat ทั้งระบบ, ตั้ง `m_pMsgServer=NULL`, ใช้ client slot คนอื่น หรือ skip cleanup การทำ local AI endpoint ต้องแยกจาก physical session และแยก network sends ออกจาก gameplay side effects

## 19. Architecture / Hook proposal: Server-side AI Player v0.1

ส่วนนี้เป็น **ข้อเสนอ ยังไม่มีการเพิ่ม class/function เหล่านี้**

```text
Real client → existing packet handlers ─┐
                                      ├→ shared validated game commands → GLChar
AIPlayerController → bounded intents ──┘                                  │
     ↑                                                                    ↓
AIPerception → immutable AIWorldSnapshot          existing tick / damage / replication
     ↑
authorized world observations + addressed chat/events

AIPlayerManager → identity / lifecycle / budgets / cancellation
AICombatController → combat decisions (not damage authority)
```

| Proposed component | หน้าที่ | Hook candidates ใน Source จริง |
|---|---|---|
| `AIPlayerManager` | จัด local identities, controllers, spawn/despawn, budgets, generation token, cancellation | `GLGaeaServer::CreatePC`, `DropPC`, `ClearReservedDropOutPC`, `DropOutPC`; ต้อง refactor creation/persistence policy ก่อน ไม่เรียกข้าม preconditions |
| `AIPlayerController` | state machine: idle/move/combat/loot/dead; personality/team intent | bounded phase บน simulation thread ใน `GLGaeaServer::FrameMove` ก่อน/ระหว่าง map updates ตาม ownership ที่ตกลง; `GLLandMan::FrameMove` ถ้าต้องจัด per-map scheduler |
| `AIPerception` | spatial query + visibility/LOS + permissions filter | `GLLandMan::DetectPC`, `DetectCROW`, `GLChar::IsVisibleDetect`, view tracking; copy results ทันที |
| `AIWorldSnapshot` | value-only self/visible entities/environment/messages + timestamp | build จาก filtered data เท่านั้น ไม่มี `GLChar*`, map pointer, enemy inventory/cooldowns |
| `AICombatController` | เลือก target/skill/retreat/potion ตามข้อมูลตัวเอง | shared command boundary ที่แยกจาก `MsgAttack`, `MsgReqSkill`, `MsgReqInvenDrug`; คง `AttackProcess`/`SkillProcess` เดิม |
| Local endpoint / command adapter (เสนอเพิ่ม) | แยก controller origin จาก socket, route replies/events/social identity | `CFieldServer::MsgProcess`, `GLGaeaServer::SENDTOCLIENT`, direct sends, `GLAgentServer::CreatePC` และ social routing; ไม่สร้าง external fake join packets |

ลำดับแนะนำหลังอนุมัติ Phase ถัดไป:

1. กำหนด identity/persistence policy ให้ชัดก่อน: temporary isolated test actor หรือ persistent approved character; ห้ามตัดสินใจแทนแล้วเขียน DB
2. แยก local control endpoint และ validated commands โดยยังให้ client เดิมใช้ logic เดิม ทดสอบ real player regression
3. AI หนึ่งตัวใน test map: spawn → visible → ready → walk/stop → basic attack → death → respawn → clean despawn
4. เพิ่ม skill/potion/loot โดยตรวจผลและ economy; จึงเพิ่ม Agent mirror/party/chat/guild และ event integration ภายหลัง
5. จำกัด v0.1 ให้ deterministic state machine ไม่มี LLM ใน hit loop; ใช้กฎ retreat/heal/target selection ที่ตรวจสอบได้

Personality/Memory/team tactics เป็นชั้นตัดสินใจ ไม่ใช่สิทธิ์อ่านโลกทั้งหมด เพื่อน/ศัตรูจำจากเหตุการณ์ที่รับรู้เอง มี TTL/last seen ความมั่นใจ; การล่อ/ดัก/อ้อมต้องอาศัย nav กับข้อมูลที่มี ไม่รู้ตำแหน่งหลังสิ่งกีดขวางจาก global lookup

External AI/LLM ภายหลังต้อง async ผ่าน snapshot/intent queue เท่านั้น ไม่รอ HTTP บน Field tick ไม่ส่ง pointers/credentials/account identifiers/hidden state ออกไป คำตอบต้องถูกตรวจ allowed actions, identity, map, expiry, cooldown/range อีกครั้ง และมี fallback เมื่อ timeout แชตผู้เล่นถือเป็น untrusted data ไม่ใช่คำสั่งข้าม permission

## 20. Risks / สิ่งที่ต้องพิสูจน์ก่อน implement

หลักฐานหลัก: lifecycle/send ใน `GLGaeaServer.cpp`/`GLGaeaServerMsg.cpp`, spatial scratch ใน `GLLandMan::DetectPC`, strike logic ใน `GLChar::AttackProcess`/`SkillProcess`, Agent party/guild handlers และ DB jobs ที่อ้างข้างต้น

| Risk | ผลกระทบ | แนวทาง/เกณฑ์ทดสอบที่เสนอ |
|---|---|---|
| ID/slot collision | คุม/ส่งข้อมูลผิดคน, duplicate logout, memory corruption | allocator + endpoint ownership + generation token; ทดสอบ reconnect/slot reuse |
| Spawn ไม่ครบ land-in/ready | AI มีใน list แต่คนไม่เห็น/ทำอะไรไม่ได้ | ตรวจ global list, spatial cell, view broadcasts, waiting flags และ cleanup หลังล้มเหลว |
| Persistence ผิด policy | save ทับตัวจริง/สร้างข้อมูลปน, item/เงินผิด | explicit persistence policy; ห้ามใช้ DB ID สมมติ; isolated tests ก่อน |
| Transport no-op มี side effect | ranking/Agent/gameplay updates หาย | inventory outbound/direct send audit; แยก delivery กับ domain side effect |
| Social แค่ Field | invite/whisper/guild/transfer พัง | Agent mirror และ membership lifecycle consistency |
| Invisible/HP/private data leak | AI โกง | visibility + recipient permission filtering; test GM invisibility, skill invisibility, out of sight, private chat |
| Shared scratch / pointers | stale entity/use-after-free, cross-thread access | immutable copies, owner-thread query, re-resolve before command |
| Bypass validated action | โจมตีไกล/ยาฟรี/cooldownผิด | shared validator, compare AI vs player outcomes for same state |
| Duplicate updates | เดิน/โจมตีเร็วสองเท่า | AI ตัดสินใจเท่านั้น; existing simulation อัปเดต actor หนึ่งครั้ง |
| CPU และ bandwidth | tick lag, view/broadcast เพิ่ม | stagger perception/pathfind/decisions, entity caps; benchmark ไม่เดาจำนวน AI ที่รับได้ |
| Animation/data mismatch | ยืนเฉย/skill ไม่ออก | ใช้ animation timing/game data รุ่นเดียวกับ Field; ตรวจไม่มี dependency บน render ต่อ actor |
| Map transfer/death | list ค้าง/คำสั่งข้ามโลก | invalidate pending intents; activate/re-register และ cleanup idempotent |
| Economy/PvP farming | ปั๊ม EXP เงิน item rank/event reward | whitelist test participation; กำหนด reward rules ก่อน production |
| External LLM | latency/cost/privacy/prompt injection | async, timeout, limited schema, authorized observations, safe fallback |

ยัง **ไม่ได้** benchmark CPU/RAM, load test, ทดสอบ live spawn แบบไม่มี connection, ตรวจทุก compile-time regional branch, หรือรับรอง event registration/rewards ทุกกรณี จึงยังไม่ให้ตัวเลขจำนวน AI สูงสุดหรือคำรับรองว่าแค่เพิ่ม controller ก็ใช้ได้ทั้งหมด

Coverage checklist: Game/Field entry (1–2), Login/Session (4,17–18), Player/Spawn/Login/Logout (3–5), Map/Movement/Position (6,11), Monster/NPC/Target (7,11–12), Normal/Skill/Cooldown/Damage/HP MP SP (7–9), Potion/Inventory/Drop/Loot/EXP Level (9), Death/Respawn (10), Party/Guild/PvP (13–15), Chat (16), Events (11,15), Network/client commands/server broadcasts (17), AI architecture/fairness/risks (12,18–20)

## SERVER-SIDE AI PLAYER FEASIBILITY:

**PARTIALLY FEASIBLE**

มี `GLChar` และ server navigation/combat/skills/items/death simulation ใช้งานอยู่จริง จึงมีฐานสำหรับ AI Player โดยไม่เปิด Client.exe ต่อ AI และไม่จำเป็นต้องเขียน combat engine ใหม่

แต่ `CreatePC` ยังบังคับ logical client/Gaea identity; spawn ต้องผ่าน land-in/ready; removal ผูก DB save; Party/Guild/Chat/transfer พึ่ง Agent; outbound มี gameplay side effects และ perception ยังไม่ใช่ fair snapshot API ดังนั้น **ยังไม่พร้อมสร้าง no-connection player อย่างปลอดภัยแบบ drop-in**

v0.1 มีทางทำได้ด้วยการแยก identity/transport/lifecycle และ validated command boundaries อย่างเจาะจง เริ่ม isolated single-map AI ก่อน social/events/LLM เต็มรูปแบบ ข้อสรุปนี้มาจาก static source evidence ไม่ใช่ผลรันต้นแบบ และ Phase 0 นี้ยังไม่ได้ทำการเปลี่ยนแปลงดังกล่าว
