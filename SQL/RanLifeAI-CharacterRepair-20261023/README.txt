ชุดตรวจและเตรียมกู้ตัวละคร AI — 23 ตุลาคม 2026

เริ่มจากไฟล์ 01-Audit-CharacterLinks-ReadOnly.sql
- เลือก RanGame1 ใน SSMS แล้วรันทั้งไฟล์
- อ่านข้อมูลอย่างเดียว เขียนเฉพาะตารางชั่วคราว ไม่แก้ตัวละคร/บัญชี/lease
- ส่งตาราง LinkStatus/AICount และตัวอย่างแถวที่พบปัญหากลับมา

ความหมายที่สำคัญ
CHARACTER_ROW_MISSING = ไม่พบแถวตาม ChaNum และไม่พบ candidate จากเจ้าของ/ชื่อ
CHA_EXISTS_WRONG_OWNER_DO_NOT_ADOPT = ChaNum มีอยู่ แต่ UserNum เป็นของคนอื่น
EXPECTED_CHA_MISSING_OWNER_HAS_OTHER_CHA = มี UserNum นี้ แต่ตัวละครใช้ ChaNum อื่น
EXPECTED_CHA_MISSING_NAME_EXISTS_ELSEWHERE = พบเพียงชื่อคล้าย/ตรงภายใต้เลขอื่น
REAL_ACCOUNT_ID_COLLISION_DO_NOT_REPAIR = เลข AI ชนบัญชีจริง ต้องหยุดตรวจ
EXACT_LINK_OK = คู่เลข ชื่อ และสถานะที่ตรวจตรงกัน ไม่ใช่การรับรอง runtime

ไฟล์ 02-Restore-MissingAI-FromBackup.sql
เป็นสคริปต์เตรียมกู้เฉพาะแถว AI ที่หาย ไม่ใช่สคริปต์เปลี่ยนเจ้าของหรือสร้างใหม่
ค่าเริ่มต้น @Apply=0 เป็น Preview; ยังไม่ควรเปลี่ยนเป็น 1 จนกว่าจะตรวจแผน

ต้องมีฐานสำรองเดิมที่ restore แยกชื่อบน SQL instance เดียวกัน เช่น RanGame1_AI_Backup
ห้าม restore ฐานเก่าทับ RanGame1 หลัก ฐานต้นทางต้องเป็น full backup ที่มีข้อมูล
RanLifeAI, ChaInfo และ UserInven ของ AI เดิมครบ และตั้งฐานต้นทางเป็น READ_ONLY
สคริปต์นี้ไม่ restore ฐานข้อมูลหรือเปลี่ยน database options ให้เอง

ก่อน Preview ให้ระบุ @SourceGameDB เป็นชื่อฐานสำรอง และตรวจ @AccountDB ให้ตรงของจริง
หากยังไม่มีฐานสำรอง จะรายงาน SOURCE_BACKUP_DATABASE_REQUIRED โดยไม่เปลี่ยนข้อมูล
ถ้าสำรองเดิมไม่มีตัวละคร AI ด้วย ต้องแยกเตรียมสร้าง AI ใหม่อีกงานหนึ่ง ไม่ใช้ชื่อ
เพื่อยึดตัวละครเดิมหรือย้ายข้อมูลผู้เล่นมาสวมเป็น AI

สิ่งที่สคริปต์ 02 ยอมทำเมื่อผ่านทุก guard และอนุมัติ Apply แล้ว
- INSERT เฉพาะ ChaInfo ที่หาย โดย source registry และ source character ตรง UserNum/ChaNum/ชื่อ
- INSERT UserInven เดิมของ AI ที่ยังไม่มีปลายทาง พร้อมอุปกรณ์/สกิล/กระเป๋าในแถวต้นฉบับ
- จำกัดเลข AI 20000–20499 และ ChaNum=UserNum, server group 0, ไม่มีสังกัด guild
- คงบทบาท แมพ revision และ lease ใน RanLifeAI ปลายทางไว้เดิม

สิ่งที่ไม่ทำ
- ไม่ UPDATE/DELETE แถวผู้เล่นหรือ AI เดิม ไม่เปลี่ยน UserNum/ChaNum/ชื่อ
- ไม่ล้าง lease ไม่สร้างบัญชี ไม่รัน migration เก่าซ้ำ ไม่ DBCC RESEED
- ไม่เขียนทับคลังเดิมหรือรวมข้อมูลต่างช่วงเวลา
- ไม่ปิด trigger/constraint หรือแก้ foreign key อัตโนมัติ

ถ้ามีเลข/ชื่อ/คลังชน ข้อมูล source ไม่ตรง schema ต่าง trigger เปิดอยู่ หรือ incoming
foreign key จะรายงาน BLOCKED_NO_DATA_WRITTEN ต้องตรวจเฉพาะจุดก่อนปรับสคริปต์
กรณีเลขไม่ตรง จะแสดงแผนตรวจเท่านั้น ยังไม่มีคำสั่งย้ายเจ้าของให้โดยอัตโนมัติ

ก่อน Apply จริง ต้องปิด Session/Login/Agent/Field ทุกตัวและเครื่องมือสร้างบัญชี/ตัวละคร
ให้เซฟและออกจากเกมครบ สำรอง RanGame1/RanUser และตรวจว่าไม่มีผู้เล่นค้าง login
จากนั้นใส่จำนวนแถว Preview ที่ตรวจแล้วใน @ExpectedRestoreCount และยืนยัน flags ในไฟล์
ขั้นตอน Apply มี transaction; หากนับแถวหรือยืนยัน identity ไม่ตรง จะไม่ commit

IDENTITY: ถ้า ChaInfo ปัจจุบันยังไม่ถึงเลข AI การใส่ ID เดิมอาจทำให้เลขตัวละครที่สร้าง
ในอนาคตข้ามไปหลังเลขสูงสุดที่กู้ สคริปต์จะหยุดจนอนุมัติ @AllowIdentityAdvance=1
ไม่มีการเปลี่ยนเลขตัวละครเดิม และไม่มี DBCC reseed แต่แม้ transaction rollback
หลังเริ่ม explicit identity insert แล้ว ก็อาจเหลือช่องว่างของเลขลำดับได้ ห้าม reseed ย้อนเอง

ส่งผล Preview มาตรวจก่อน Apply และรันไฟล์ 01 กับ AuditRanLifeAI-Full-ReadOnly.sql ซ้ำ
หลัง Apply สำเร็จ ก่อนเปิดบริการเพื่อทดสอบ /ranlife_status

การตรวจในเครื่องทำงาน: ตรวจ syntax/โครงสร้างสคริปต์เท่านั้น ไม่ได้รันฐานจริง ไม่ได้ deploy
หรือรับรองว่ากู้ได้จริงโดยยังไม่เห็น source backup และข้อขัดแย้งจากผลตรวจ
