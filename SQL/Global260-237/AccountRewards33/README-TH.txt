AccountRewards33 / SQL Server 2005 / ฐานเกม RanGame1

รันด้วย SQLCMD -b -i หรือเปิด SQLCMD Mode ใน SSMS ก่อนรันทั้งไฟล์
ทุกไฟล์มี :ON ERROR EXIT เพื่อหยุดทันทีเมื่อ USE/schema guard/การติดตั้งผิดพลาด
ไม่เลือกเฉพาะ batch หลัง GO มารันข้าม guard

01-Install-AccountRewards.sql สร้างตารางและ stored procedure ใหม่ใน RanGame1 เท่านั้น
ตรวจ ChaInfo(ChaNum/UserNum/ChaLevel/ChaClass/ChaDeleted/ChaInven image) ก่อนติดตั้ง
ไม่แก้ schema ของ ChaInfo ไม่แตะ RanUser/RanShop/RanLog และไม่เปิดสิทธิ์ให้ public
ติดตั้งใหม่ Enabled=0 เสมอ; รันซ้ำรักษาค่า Enabled และ receipt เดิม
02-Enable-After-Verification.sql ใช้หลังติดตั้ง ServerField/ServerAgent ชุดที่ประสานกันแล้ว
03-Disable-New-Grants.sql ปิดเฉพาะการแจกใหม่ ไม่ล้างประวัติหรือ generation

dbo.UFAccountRewardClaim: หนึ่งสิทธิ์ต่อ (UserNum,RewardKey), RewardKey=195 หรือ260
Operation GUID ห้ามซ้ำกับสิทธิ์อื่น มี ChaNum/Generation/เวลาUTC/ภาพกระเป๋าก่อนหลังเต็มชุด
dbo.UFAccountRewardCharacter: ChaNum primary key, UserNum, Generation int>=0
dbo.UFAccountRewardSettings: ID=1, Enabled, SchemaVersion=1

sp_UFAccountReward(@UserNum int,@ChaNum int,@RewardKey int,@Operation uniqueidentifier,
 @Mode int,@Generation int,@Class int,@Before varbinary(max),@After varbinary(max))
คืนหนึ่งแถว Result,Generation เท่านั้น Mode0=commit, Mode1=status
Result0สำเร็จ,1ปิดระบบ,2เลเวลไม่ถึง,3บัญชีเคยรับแล้ว,4อาชีพไม่ถูกต้อง,
5กระเป๋าเต็ม(nativeตรวจ),6ติดงานอื่น,7ฐานข้อมูลผิดพลาด,8ไม่ทราบผล(nativeตรวจ),
9คำขอผิด,10ภาพกระเป๋าหรือgenerationไม่ตรง,11ยังไม่พบreceipt

Commit ตรวจสิทธิ์เจ้าของตัวละคร, ChaDeleted=0, เลเวล195/260, อาชีพเดิม10แบบ,
generation และภาพกระเป๋าก่อนหน้าตรงทุกไบต์/ความยาว แล้วอัปเดตเฉพาะ ChaInven
กับ generation และ receipt ใน transactionเดียวกัน; blobแต่ละชุดไม่เกิน16MiB
SQLไม่ถอดรหัสกระเป๋าหรือตัดสินรายการของ/ช่องว่าง: native serverต้องสร้างdraftที่ตรวจแล้ว
การใส่ของที่ถูกต้องและพื้นที่เพียงพอเป็นความรับผิดชอบของ trusted server ไม่ใช่ client

ใช้ Session applock UFRebirth.Character.<ChaNum> แบบเดียวกับ load/save/rebirth
และ Transaction applock UFAccountReward.Account.<UserNum> กันสองตัวละครรับพร้อมกัน
proc acquire/release เฉพาะ lock countของตน; callerต้องใช้ connectionเดิมถือ lockข้าม
โหลด/วางแผน/commit/อัปเดตสถานะในmemory และต้องไม่ครอบด้วย outer transaction
native SaveCharacterต้องบล็อก snapshotที่ generationเก่ากว่า ห้ามข้าม generation fence
ห้ามแก้ภาพกระเป๋าในmemoryหรือแจ้งสำเร็จก่อนมีผลcommitที่ยืนยันได้

เมื่อ timeout/หลุดระหว่างcommit ให้ถาม Mode1 ด้วย Operationเดิม ห้ามออกGUIDใหม่แล้วแจกซ้ำ
receiptเดิม+Operation/บัญชี/ตัวละคร/RewardKeyเดิมคืนผลสำเร็จกับ generationขณะแจกเดิม
แม้ปิดระบบหรือเลเวลเปลี่ยนแล้ว; อย่าใช้ generationในreceiptเก่าย้อนค่าปัจจุบันของตัวละคร
Operationอื่นของบัญชี/RewardKeyเดิมคืน AlreadyClaimed; GUIDชนข้ามidentityคืน InvalidRequest
statusที่ยังไม่มีreceiptคืน NotFound โดยไม่เปิดสิทธิ์แจกอัตโนมัติให้คำขอที่ผลยังไม่แน่นอน

ไฟล์ติดตั้งเหล่านี้ยังไม่ได้รันบน VPS ต้องสำรองฐานเกมและทดสอบชุด serverร่วมกันก่อนเปิดจริง
