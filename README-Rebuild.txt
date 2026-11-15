ชุดประกอบซอร์สและบิลด์ใหม่บน F: — 24 ตุลาคม 2026

ตำแหน่งซอร์ส
F:\srcuf64bit

นี่คือชุดประกอบใหม่จาก D:\srcuf และหลักฐานประวัติ ไม่ใช่การกู้คืน
D:\srcuf64bit แบบครบทุกไฟล์ และยังพิสูจน์ไม่ได้ว่าตรงกับต้นฉบับที่ลบล่าสุดทุกไบต์
คัดลอกซอร์ส 12,463 ไฟล์ และเติมเฉพาะไฟล์จากประวัติที่ขาด 39 ไฟล์
ไม่ทับไฟล์ต้นฉบับบน D: ตรวจหลักฐาน SHA256 ของไฟล์ D: 94 รายการแล้วไม่เปลี่ยน
งานกู้ WinFR เดิมแยกต่างหาก ไม่ถูกหยุดหรือเริ่มใหม่โดยสคริปต์บิลด์นี้

บิลด์ใหม่ด้วย PowerShell
& 'F:\srcuf64bit\Build-Reconstructed.ps1' -Target Both

เฉพาะ Server ใช้ -Target Server; เฉพาะ Client ใช้ -Target Client
หากต้องการคอมไพล์ทุกไฟล์โดยไม่ Clean/ลบไฟล์ ใช้ -ForceCompile
สคริปต์ตรึง MSVC 14.50.35717 / v145 และปิด /Gm ของโปรเจกต์เก่า
ใช้ /MP4 ยกเว้นไฟล์ที่ใช้ COM #import ซึ่งคอมไพล์แบบ serial ตามข้อจำกัด MSVC
รายการยกเว้นอยู่ ReconstructionImportSerial.targets
Server เป็น x64; MiniA ยังคงเป็น x86
ทุก log อยู่ build-logs\verified-entry-* พร้อม build-results.json ระบุ exit code จริง
ผลใน log เก่าระหว่างประกอบอาจ FAIL; ให้ดูรอบล่าสุดที่บิลด์ทั้งชุดเสร็จ

ตำแหน่งผลบิลด์
Server: _Bin\x64\Release
Client: _Bin\Release
BugTrap.dll ของสองฝั่งเป็นคนละสถาปัตยกรรม ห้ามนำมาปนกัน
ชื่อ ServerAgent.exe ไม่มี _1

ไฟล์ Stage-ReconstructedArtifacts.ps1 ใช้จัด Candidate แยก Server-x64/Client-x86
และตรวจ PE/dependencies/SHA256 หลังบิลด์ผ่านเท่านั้น ไม่ใช่สคริปต์ deploy
ไม่คัดลอก .ini หรือ SQL และไม่มีการเปิด Server/Client ให้เชื่อมฐานข้อมูล
สคริปต์จัด Candidate ต้องใช้ PowerShell 7 แบบ 64-bit
ตรวจผล candidate-manifest.json และ dependency report ก่อนนำ Candidate ไปทดสอบ

สำคัญ: ห้ามรัน Tools\*.ps1 หรือ *.cmd จากประวัติแบบเหมารวม
หลายไฟล์ยังเก็บค่า D:\srcuf64bit หรือปลายทาง deployment เดิมไว้เป็นหลักฐาน
ให้ใช้ Build-Reconstructed.ps1 ด้านบนเป็นจุดเริ่มบิลด์ที่ผ่านการจำกัดขอบเขต F:
หากย้ายโฟลเดอร์ ต้องทบทวนตัวตรวจเส้นทางในสคริปต์และ Directory.Build.targets ก่อน

การตรวจที่ทำแยกจากเกมจริง
- Native character packet: ขนาด/offset และ fixture bytes ของ x86/x64 ตรงกัน
- Emperium: packet 8 ชนิดมีขนาดตรงกันระหว่าง x86/x64
- Crypto: ใช้ Rijndael จริงอ่าน period.ini version 9 ที่มีอยู่บน F: ผ่านทั้งสองฝั่ง
- zlib/Lua/LZO และ Minizip ZIP writer/reader: standalone roundtrip ผ่าน
- Offline policy, save-fence, mode wire, skill metadata/packet/adapters,
  F6 potions, pet-feed และ ranged supply: ใช้ production headers/helpers กับ test doubles
- การเทียบ SkillPacket กับ historical body เดิมทำไม่ได้เพราะ baseline ขาด
  negative control ส่วนนั้นเป็น synthetic เท่านั้น และไม่มี independent mirror ของซอร์สที่กู้

ข้อจำกัดที่ต้องทดสอบบนเซิร์ฟเวอร์ทดสอบก่อนใช้จริง
- ยังไม่ได้ทดสอบล็อกอิน/เลือกตัวละคร/เข้าแมพ/ดาเมจ/ของรางวัล/SQL จริง
- ยังไม่ได้ทดสอบ offline checkpoint, reconnect, final save, crash reconciliation จริง
- ชุดนี้ประกอบสภาพแวดล้อมบิลด์ ไม่ได้ยืนยันว่างาน AI ร้านค้า/เควส/ปาร์ตี้ทั้งหมดเสร็จ
- ไม่ได้เปลี่ยน schema หรือรัน SQL ในงานประกอบชุดบิลด์นี้

ข้อจำกัด x64 ที่คืนตามประวัติเดิม
- GameGuard Server SDK ที่มีเป็น x86 จึงปิด server authentication เฉพาะ x64
  ทำให้การป้องกัน anti-cheat ส่วนนี้ลดลง; ฝั่ง Win32 ไม่เปลี่ยน policy นี้
- server-only compatibility library ปิด audio/IJL screenshot และใช้ TBB serial/no-op wrapper
- DirectXFileCreate ใน compatibility layer คืน E_NOTIMPL; loader .x จริงยังต้องทดสอบ
- MiniA/BugTrap x86 ใช้ legacy archives ที่ไม่มี SafeSEH metadata จึงใช้ SAFESEH:NO
- การเทียบขนาด Emperium ไม่ใช่การตรวจ malformed packets ครบทุก receiver
  receiver เดิมบางแห่งยังสมมติว่าชื่อมี NUL และต้องตรวจ hardening เพิ่มแยกจากงานกู้บิลด์

ห้ามใช้ข้อความว่า “บิลด์ผ่าน” แทนผลทดสอบเกมจริงหรือแทนคำยืนยันว่ากู้ต้นฉบับได้ครบ
