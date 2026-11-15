# UFNet — กัน WPE ระดับโปรโตคอล (เปิดใช้จริงแล้ว)

UFNet เป็นชั้นเข้ารหัส **นอกสุด** ก่อน `send` / หลัง `recv` แบบ length-preserving
(ไม่เพิ่ม byte จึงไม่กระทบ framing เดิม) ใช้ **XTEA-CTR** keystream ผูกกับตำแหน่ง byte
→ WPE/rPE เห็นแค่ ciphertext, **replay ไม่ได้, แก้ byte = พังหลังถอดรหัส**

> client และ server ถูกบิลด์จาก `Lib_Network` ชุดเดียวกัน ตัวแปลง + key จึงตรงกันอัตโนมัติ

---

## ขอบเขต: เฉพาะช่อง "in-game" (FIELD)

เปิดเข้ารหัสเฉพาะคู่ **game client ↔ Field server** ซึ่งเป็นช่องที่ WPE ใช้โกง
แพ็กเก็ตในเกมจริง ส่วน Agent/Login/Board และลิงก์ระหว่างเซิร์ฟเวอร์ (inter-server)
ยังเป็น plaintext เพื่อความปลอดภัย/เรียบง่าย และจะ **ไม่ถูกแตะ** เด็ดขาด

จุดสกัด (เชื่อมไว้หมดแล้ว):

| ฝั่ง | จุด | ทำอะไร |
|------|-----|--------|
| Client | `CNetClient::ConnectServer` (สำเร็จ) | `UFNetActivate()` → key จาก byte 0 **เฉพาะ** `NET_STATE_FIELD` |
| Client | `SendNormal`/`Send` (หลัง append) | `UFNet_EncryptOut` (C→S) |
| Client | `Recv` (หลัง `::recv`) | `UFNet_DecryptIn` (S→C) |
| Field server | `CClientField::SetAcceptedClient` (slot = `NET_SLOT_CLIENT`) | `UFNet_SessionInitStatic` → key จาก byte 0 |
| Field server | `CClientManager::addRcvMsg` (gate `IsClientSlot`) | `UFNet_ServerRecv` (C→S decrypt) |
| Field server | `CClientManager::SendClient2` 2-arg (gate `IsClientSlot`) | `UFNet_ServerSend` (S→C encrypt) |

การ gate ด้วย `IsClientSlot()` (slot type `NET_SLOT_CLIENT`) ทำให้ slot สำรอง/inter-server
(เช่น session, ลิงก์ agent→field) ไม่ถูกเข้ารหัส → ไม่ desync

---

## คีย์ (static, จาก byte 0)

key 128-bit + nonce เป็นค่าคงที่คอมไพล์ใน `UFNet.h` (`UFNET_SK0..3`, `UFNET_SNONCE`)
ทั้งสองฝั่ง key จาก **byte แรกของ connection** → ไม่มี handshake กลาง stream ให้ desync

- C→S channel ใช้ค่าคงที่ `0xA5A5A5A5`, counter = `txPos`
- S→C channel ใช้ค่าคงที่ `0x5A5A5A5A`, counter = `rxPos`
- สองช่องคนละ keystream → กันสลับทิศ/สะท้อน

**เปลี่ยนคีย์ต่อ deployment:** แก้ `UFNET_SK0..3`/`UFNET_SNONCE` แล้ว rebuild
**ทั้ง client และทุก server พร้อมกัน** (เพราะลิงก์ Lib_Network ชุดเดียวกัน)

XTEA: 32 cycles, delta `0x9E3779B9`, key schedule มาตรฐาน, ทุกค่า unsigned 32-bit
little-endian (x86) — ดูรายละเอียดใน `UFNet.cpp`

---

## ปิด/เปิด

- `UFNET_ENABLE` ใน `UFNet.h` = **1 (เปิด)** ตั้ง 0 เพื่อบิลด์แบบไม่เข้ารหัส (kill switch)
- `UFNet_SelfTest()` ตรวจ roundtrip + ความต่อเนื่อง partial-send (ผ่านแล้ว)

---

## ⚠️ ต้องทดสอบบน staging ก่อน production

โค้ดถูกตรวจเชิงตรรกะ + ทดสอบ cipher แล้ว แต่ **ยังไม่ได้รันกับเซิร์ฟเวอร์จริง**
ก่อนเปิดบนเครื่อง live ให้:

1. rebuild **client + Field server (+ ทุก server)** จาก source ชุดนี้พร้อมกัน
2. ทดสอบ 1 แอคเคานต์: login → เข้าเกม (Field) → เดิน/ตี/ใช้ของ/เปลี่ยนแมพ/เทรด
   ดูว่าไม่หลุด ไม่ค้าง แพ็กเก็ตปกติ
3. ทดสอบหลายคนพร้อมกัน + เปลี่ยนแชนแนล/รีล็อก
4. ลองจับด้วย WPE: ต้องเห็นแต่ ciphertext และ replay/แก้ไม่ได้ผล
5. ถ้าผิดปกติ: ตั้ง `UFNET_ENABLE 0` rebuild = กลับสู่ plaintext ทันที

ถ้า Agent/Login game-client slot ถูกตั้ง `NET_SLOT_CLIENT` ในเวอร์ชันคุณ (ต่างจากที่ตรวจ)
ช่องนั้นจะถูกเข้ารหัสด้วย — ให้ดูผล staging แล้วปรับ gate ตามจริง
