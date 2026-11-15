from pathlib import Path
import json, subprocess, sys
root=Path(r'F:\srcuf64bit')
path=root/'Tools/GMConsoleThai.json'
doc=json.loads(path.read_text(encoding='utf-8'))
doc['strings'].update({
 'CountLabel':'จำนวน AI', 'PartySizeLabel':'สมาชิก/ตี้',
 'MapMainLabel':'แมพหลัก', 'MapSubLabel':'แมพย่อย',
 'LeaderLabel':'หัวหน้า (ID)', 'RadiusLabel':'รัศมีล่า',
 'PartyButton':'จัดปาร์ตี้', 'GuildButton':'สร้างกิลด์',
 'PvpButton':'สู้ฝ่ายศัตรู', 'TowerButton':'ตี Tower',
 'CrystalButton':'ตี Crystal', 'ObjectiveButton':'ตีเป้ากิจกรรม',
 'EventStopButton':'หยุดรบ AI', 'ControlStatusButton':'สถานะควบคุม',
 'GuildStatusButton':'สถานะกิลด์',
 'ParameterError':'กรุณาใส่ %s เป็นตัวเลข %u ถึง %u',
 'Preset06':'ตั้งร้านค้า', 'Preset07':'ปล่อย AFK', 'Preset08':'หยุดล่าในแมพ',
 'HelpButtons':'กรอกค่าที่ต้องการ เลือกปุ่ม แล้วกด รันคำสั่ง หรือ Enter (CharacterName ให้เปลี่ยนเป็นชื่อผู้เล่น)',
 'HelpParty':'จัดปาร์ตี้: ระบุจำนวน AI และสมาชิก/ตี้ 2-8 คน ใช้เฉพาะ AI ที่พร้อมในแมพ ไม่รื้อปาร์ตี้เดิม',
 'HelpGuild':'สร้างกิลด์: ระบุ ID หัวหน้า AI ที่เป็นหัวหน้าปาร์ตี้ ใช้เงินและเงื่อนไขกิลด์เดิม ชื่อกิลด์ตั้งให้อัตโนมัติ | ตรวจด้วย /ranlife_guild_status ID',
 'HelpEvents':'กิจกรรม: ระบุจำนวน AI และแมพ เลือกสู้ฝ่ายศัตรูรวมผู้เล่นจริง หรือตี Tower/Crystal ตามกติกาและเวลาของกิจกรรม',
 'ControlUsage':'ตรวจจำนวน AI, สมาชิก/ตี้, ID หัวหน้า และเลขแมพตามวิธีใช้คำสั่ง',
 'RequestSent':'ส่งคำสั่ง AI แล้ว โปรดรอผลตอบกลับจากเซิร์ฟเวอร์'
})
path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
subprocess.run([sys.executable,str(root/'Tools/GenerateGMConsoleThai.py')],check=True)
