# Security review: Launcher Refresh

วันที่ตรวจ: 2026-10-13

## ขอบเขต

ตรวจแบบ static โดยไม่รัน launcher เดิมและไม่เชื่อมต่อ network:

- D:\ตัวเข้าเกม\LAUNCHER REFRESH
- D:\srcgs\SourceGS64bit\Source\AutoPatchMan
- D:\srcgs\SourceGS64bit\Source\RanLogic\RANPARAM.cpp
- D:\srcgs\Client EP9\launcher.exe
- จุดรับ argument ใน D:\srcuf\GameClient\GameClient.cpp

ไม่พบหลักฐานตรง ๆ ว่ามี backdoor ที่ตั้งใจซ่อนไว้ แต่ระบบ patch เดิมมอบความสามารถเทียบเท่า remote code execution ให้ผู้ควบคุม patch server อยู่แล้ว จึงต้องถือว่า endpoint/domain/key เดิมเป็นสิ่งไม่เชื่อถือ

## ผลตรวจสำคัญ

### Critical — WPF launcher เดิมดาวน์โหลดและเขียนไฟล์ตามคำสั่ง server

MainWindow.xaml.cs ดาวน์โหลด patchlist.txt ผ่าน URL ที่กำหนด แล้วใช้แต่ละบรรทัดประกอบกับ game directory และ File.WriteAllBytes โดยไม่มี hash หรือลายเซ็น

ผลกระทบ:

- ผู้ควบคุม server หรือผู้แทรกกลาง network เปลี่ยน MiniA.exe/DLL ได้
- ค่าแบบ rooted path หรือ .. สามารถหลุดออกนอก game directory
- launcher เดิมขอ Administrator จึงเพิ่มผลกระทบเป็นระดับเครื่อง

### Critical — srcgs patch protocol เป็น HTTP และ manifest ไม่ถูกลงลายเซ็น

- AutoPatchManDlgCtrl.cpp และ HttpThread.cpp เติม http:// หน้า patch host
- FileList.bin ระบุ SubPath, FileName และ MD5
- MD5 ช่วยตรวจความเสียหาย แต่ไม่ยืนยันผู้ส่ง เพราะ file list และไฟล์มาจาก channel เดียวกัน
- installer นำ SubPath มาสร้าง directory/ปลายทางและมีคำสั่งลบไฟล์ โดยไม่พบ canonical containment check

ผู้ควบคุม patch host จึงสามารถส่ง executable/DLL ใหม่ หรือพยายามใช้ path traversal และ archive extraction เพื่อเขียน/ลบไฟล์

### High — fallback กลับไปหา endpoint เก่า

RANPARAM.cpp มีค่า default:

- Login: 211.172.252.50:5001
- Patch host: patch.ran-online.co.kr

AutoPatchManDlg.cpp เรียก RANPARAM::LOAD(...) แต่ไม่ตรวจ return value หาก param.ini เสีย/หาย จึงมีโอกาสใช้ค่า default เก่า ผู้ที่ยังควบคุม IP/domain เดิมอาจได้รับ connection หรือควบคุม patch flow ได้

### High — executable และ ActiveX ไม่ได้เซ็น

ตรวจ Authenticode แล้ว:

- D:\srcgs\Client EP9\launcher.exe: NotSigned
- D:\srcgs\Client EP9\MinWebLauncher.ocx: NotSigned

launcher ฝัง browser/ActiveX สำหรับหน้า news/image และเปิด URL จาก config ทำให้ remote web content เพิ่ม attack surface โดยเฉพาะเมื่อใช้ IE control รุ่นเก่า

### High — self-update เดิมเพิ่ม supply-chain surface

source รองรับ launcherpatch.exe.cab/PatchPrime และรันโปรแกรมหลัง patch โดยไม่มี cryptographic signature ที่ผูกกับเจ้าของใหม่ หากใช้ channel เดิม ผู้ควบคุม server เดิมสามารถแทนที่ launcher ได้

### High — WPF launcher เดิม patch ซ้ำพร้อมกัน

MainWindow_Loaded ถูกผูกทั้งใน XAML และใน constructor ทำให้ event เดียวมีโอกาสรันสองครั้ง เกิด download/write ทับไฟล์เดียวกันพร้อมกัน และ auto-start ซ้ำ

### High — patch ล้มเหลวแต่ยังเปิดเกม

RunPatchAsync จับ exception แล้วไม่ส่งสถานะล้มเหลวกลับ caller จากนั้น caller เปิดปุ่ม Start และอาจ auto-start ต่อ ทำให้ client ครึ่งเก่า/ครึ่งใหม่ถูกเปิดใช้งาน

### Medium — argument ของ launcher เดิมไม่ตรง client ปัจจุบัน

WPF source ส่ง run_admin แต่ D:\srcuf\GameClient\GameClient.cpp ตรวจ app_run จึงถูกปฏิเสธด้วย “Please Use Launcher to Play!”

srcgs AutoPatchMan ส่ง /app_run ถูกแนวทาง แต่เลือก Game.exe เมื่อเป็น service provider GS จึงนำ EXE มาใช้กับ srcuf โดยตรงไม่ได้

### Medium — source เก็บ credential เก่าไว้ใน comment

AutoPatchMan\GlobalVariable.cpp มี FTP host/user/password เก่าใน comment แม้อาจเลิกใช้แล้ว แต่ควรถือว่า credential ถูกเปิดเผยและต้อง revoke/rotate ห้ามนำกลับมาใช้

### Medium — build ของ WPF source เดิมไม่สมบูรณ์

โปรเจกต์อ้าง logo.png, icon และ Resources\Banner1.jpg ถึง Banner5.jpg แต่ไฟล์ไม่มีอยู่จริง ทำให้ Release build ล้มเหลว

## ส่วนของ srcgs ที่นำมาใช้ได้

- flow ตรวจ version/file และแสดง progress
- แนวคิด repair/hash check แต่เปลี่ยนเป็น SHA-256
- ค่า option ของเกม หากย้ายเฉพาะ field ที่ client ปัจจุบันใช้จริง
- asset/UI ภายหลังตรวจ branding และสิทธิ์การใช้งาน
- argument app_run

## ส่วนที่ไม่ควรนำมาใช้ตรง ๆ

- launcher.exe binary เดิม
- HTTP downloader, MD5 และ FileList.bin ที่ไม่มี signature
- MinWebLauncher.ocx/embedded IE
- self-update CAB/PatchPrime
- fallback IP/domain และ URL จากเจ้าของเดิม
- VTC launcher libraries
- registry HKLM และการขอ Administrator ทั้งโปรแกรม
- การส่ง command line ของ launcher ต่อให้เกมโดยไม่กำหนด allowlist

## การแก้ใน Launcher Refresh

- ค่าเริ่มต้นไม่ติดต่อ network
- HTTPS เท่านั้น, ไม่ follow redirect
- RSA-SHA256 signed manifest โดย public key ฝังใน binary
- SHA-256 และขนาดต่อไฟล์
- canonical path containment, ปฏิเสธ rooted/UNC/ADS/.. /device names/reparse points
- จำกัดจำนวนและขนาดไฟล์
- ดาวน์โหลดเข้า staging ก่อน verify
- ติดตั้งแบบ replace พร้อม backup/rollback
- ป้องกัน manifest แก้ launcher/config/staging/backup
- ใช้ absolute path และเปิด update.exe โดยไม่ส่ง argument; ตัว Launcher เป็น asInvoker แต่อนุญาตให้ Windows แสดง UAC หาก manifest ของ update.exe ต้องยกระดับสิทธิ์
- single instance และไม่เปิดเกมเมื่อ patch ล้มเหลว

## สิ่งที่ยังต้องทำก่อน production

1. เจ้าของระบบสร้าง RSA key pair ใหม่แบบ offline
2. ฝัง public key และเก็บ private key นอก source/server
3. ตั้ง HTTPS patch origin ของเจ้าของใหม่
4. เพิ่ม code signing certificate สำหรับ launcher release
5. ทดสอบ integration กับ patch server และ client จริงใน staging
6. เพิ่ม server-side minimum client/protocol version เพื่อกัน client เก่าหรือ launcher ที่ถูกแก้
7. ตัดสินใจว่าจะย้าย game settings จาก srcgs หรือใช้ option.ini ของ srcuf โดยตรง
