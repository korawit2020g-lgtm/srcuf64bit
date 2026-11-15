SQL ระบบ RanLife ที่กู้จากประวัติงานเดิม วันที่ 21 ตุลาคม 2026

คำแนะนำล่าสุด: ใช้ _Package/SQL-Current-AI-Offline-20261021-01/READ-FIRST-TH.txt
สำหรับฐานที่ใช้งาน /ranlife_hunt แล้ว ไม่ใช้ลำดับ M2/M5.2 หรือสคริปต์ Prepare-Current-Provisioning
ข้อความด้านล่างเกี่ยวกับการสร้างฐานใหม่เป็นประวัติ ไม่ใช่คำแนะนำให้นำไปรันบนฐานเดิม

แก้ไขคำแนะนำ: ไฟล์ในโฟลเดอร์นี้เป็นเอกสารประวัติ ไม่ใช่ชุดติดตั้งสำหรับฐานใหม่รุ่นปัจจุบัน
สำหรับปัญหา registry หาย ใช้ ../Install-Current-Registry.sql แทนลำดับ M2/M5.2/M5.10 ด้านล่าง
ไฟล์ใหม่นี้สร้าง schema ปัจจุบันรวม desired state แต่ยังไม่สร้างประชากรและไม่ reseed ChaInfo
การติดตั้งใหม่ไม่ต้องมี CharID 189 และไม่ต้องรัน maintenance migration M5.2 เพียงเพื่อสร้างตาราง

Migrate-RanLifeAI-Registry.sql และ Verify-RanLifeAI-Registry-ReadOnly.sql:
กู้เนื้อหาการเพิ่มไฟล์ครั้งท้ายจากแพ็ก M2-Integrated-20261018-002522
Migrate-RanLife-Identity20000.sql, Audit และ Verify ของ Identity20000:
กู้จากแพ็ก M5.2-Identity20000-25691018-200429 รวมแพตช์ตรวจ IDENTITY ที่เพิ่มภายหลัง
Migration-M510-DesiredState.sql: คัดลอกจาก Database/RanLife ในซอร์สปัจจุบัน และตรวจ hash ตรงกัน

ไฟล์เหล่านี้เป็นต้นฉบับต่างรุ่น ไม่ใช่ตัวติดตั้งใหม่ที่ออกแบบสำหรับฐานว่างทุกแบบ
ลำดับรุ่นเดิมคือ M2 Registry -> M5.2 Identity20000 -> M5.10 DesiredState
M2 ตรวจว่ามีตัวละครต้นแบบ CharID 189 และเริ่ม identity เดิมที่ 1500000000
M5.2 เปลี่ยนเป็น UserNum/ChaNum 20000-20499 และรองรับ TemplateChaNum=0
M5.2 เป็น maintenance migration ที่ปลดตัวละคร AI เดิม ลบ UserInven ของกลุ่ม AI เดิม
สร้าง registry ใหม่ และ reseed ChaInfo จึงต้องสำรอง RanGame1/RanUser และหยุด
Session/Login/Agent/Field รวมถึงการสร้างตัวละครก่อนทำตามคำแนะนำในสคริปต์
M5.2 ไม่ใช่สคริปต์สำหรับรันซ้ำบนประชากร AI ที่อยู่ในช่วง 20000-20499 แล้ว
M5.10 เพิ่มคอลัมน์จำบทบาท/แมพ ต้องมี registry อยู่ก่อนและหยุด Agent/Field

การกู้ไฟล์นี้ไม่ได้รัน SQL ไม่ได้เชื่อมฐานข้อมูล ไม่ได้ deploy และไม่ได้แก้ซอร์สเซิร์ฟเวอร์
ตรวจเนื้อหาและบริบทแพตช์ขณะกู้ไฟล์แล้ว ยังไม่ได้ยืนยันการรันบน SQL Server เครื่องเป้าหมาย
