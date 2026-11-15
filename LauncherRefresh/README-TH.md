# RAN Online Launcher Refresh

ตัวเข้าเกมใหม่สำหรับวางในโฟลเดอร์เดียวกับ update.exe โดยใช้ .NET Framework 4.8.1 และ WPF ตามแนวทางของ source เดิม แต่เปลี่ยนระบบอัปเดตให้ไม่เชื่อถือเซิร์ฟเวอร์โดยอัตโนมัติ

## สถานะปัจจุบัน

- Build แบบ Release ผ่าน
- เปิดโปรแกรมด้วย absolute path: update.exe โดยไม่ส่ง command-line argument
- Launcher เป็น asInvoker; หาก update.exe ขอ Administrator ผ่าน manifest Windows จะแสดง UAC เฉพาะตอนเปิด update.exe
- ตัว Launcher ไม่ขอสิทธิ์ Administrator; update.exe อาจแสดง UAC ตาม manifest ของตัวเอง
- ป้องกันเปิด launcher ซ้ำ
- ค่าเริ่มต้น PatchingEnabled=false จึงไม่ติดต่อเซิร์ฟเวอร์ใด
- ระบบ patch รองรับ HTTPS, RSA-SHA256 signed manifest, SHA-256 ต่อไฟล์, path containment, staging และ rollback
- ยังไม่พร้อมเปิด patch production จนกว่าจะกำหนด URL และฝัง public key

## สิ่งที่นำมาจาก source อ้างอิง

ตรวจเทียบกับ:

- D:\ตัวเข้าเกม\LAUNCHER REFRESH
- D:\srcgs\SourceGS64bit\Source\AutoPatchMan
- D:\srcuf\GameClient\GameClient.cpp

นำมาเฉพาะแนวคิด progress, auto-start, version/file manifest และการเปิดเกมผ่าน argument ของ launcher ส่วน HTTP/MD5, ActiveX/IE, self-update แบบ CAB, registry HKLM และ endpoint เดิมไม่ได้ถูกนำมาใช้

## Build

    & 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\MSBuild.exe' 'D:\srcuf\LauncherRefresh\LauncherRefresh.csproj' /t:Rebuild /p:Configuration=Release /v:minimal

ผลลัพธ์:

- bin\Release\RAN-Launcher.exe

วาง RAN-Launcher.exe ไว้ข้าง update.exe เมื่อต้องการทดสอบแบบไม่อัปเดต ค่าตั้งทั้งหมดถูก compile อยู่ใน EXE จึงไม่มีไฟล์ .config

## เปิดระบบอัปเดต production

1. Build Tools\PatchManifestTool\PatchManifestTool.csproj
2. สร้าง key pair บนเครื่อง offline:

       PatchManifestTool keygen PUBLIC.xml PRIVATE.xml

3. เก็บ PRIVATE.xml แบบ offline ห้ามใส่ source control และห้าม upload ไป patch server
4. นำเนื้อหา PUBLIC.xml ไปใส่ใน Core\LauncherTrust.cs แล้ว rebuild launcher
5. สร้าง text file ที่ระบุ relative path ของไฟล์ที่จะแจก หนึ่งไฟล์ต่อบรรทัด
6. สร้างและลงลายเซ็น manifest:

       PatchManifestTool build CLIENT_ROOT FILE_LIST.txt PRIVATE.xml manifest.xml manifest.xml.sig VERSION

7. Upload เฉพาะไฟล์ client, manifest.xml และ manifest.xml.sig ไป HTTPS origin ที่ควบคุมเอง
8. แก้ PatchBaseUrl และ PatchingEnabled ใน Core\LauncherSettings.cs แล้ว rebuild launcher
9. ทดสอบจาก staging environment ก่อนเผยแพร่

ตัวอย่าง manifest:

    <?xml version="1.0" encoding="utf-8"?>
    <PatchManifest Version="2026.10.13.1">
      <File Path="update.exe" Length="12345678" Sha256="64_HEX_CHARACTERS" />
      <File Path="Data/example.bin" Length="1234" Sha256="64_HEX_CHARACTERS" />
    </PatchManifest>

## ข้อจำกัดโดยตั้งใจ

- ไม่มี self-update ของ launcher ใน process เดียว เพื่อลดช่องทาง takeover
- ไม่มีคำสั่งลบไฟล์จาก server
- ไม่รับ redirect ระหว่างดาวน์โหลด patch
- ไม่รองรับ HTTP
- ไม่ใช้ MinWebLauncher.ocx หรือ embedded IE
- ตัวเลือกกราฟิกยังไม่ได้ย้ายจาก srcgs; ปุ่มการตั้งค่าปัจจุบันแสดงข้อมูลเท่านั้น
- นี่ไม่ใช่ระบบ anti-cheat และไม่สามารถป้องกันผู้ใช้ที่แก้ binary บนเครื่องตนเองได้ ฝั่ง server ต้องตรวจ client/protocol version เพิ่มเติม

อ่านผล audit ที่ SECURITY-REVIEW-TH.md
