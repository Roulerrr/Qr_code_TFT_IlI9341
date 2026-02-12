# Qr-Server
# ESP32 TFT + CT Sensor & QR Code Project

โปรเจคนี้เป็นการพัฒนาแอปพลิเคชันบน **ESP32** โดยเชื่อมต่อกับ **TFT Display**  
เพื่อใช้แสดงข้อมูลจาก **CT Sensor (Current Transformer)** และการสร้าง/แสดงผล **QR Code**

## 📂 ไฟล์ในโปรเจค
- **esp32-tft-ili9341 (Omise Qr Code).ino**  
  ตัวอย่างการสร้างและแสดง QR Code บนจอ TFT
- **pzem-004t.ino**  
  ตัวอย่างการอ่านค่ากระแสไฟฟ้าผ่าน CT Sensor (เช่น SCT-013) และแสดงผลบนจอ TFT

## ✨ ฟีเจอร์
- อ่านค่ากระแสไฟฟ้าจาก CT Sensor  
- แสดงผลข้อมูลบนจอ TFT LCD  
- สร้างและแสดง QR Code บนจอ QR Code ได้จาก Omise
- โครงสร้างโค้ดอ่านง่าย เหมาะสำหรับการศึกษาและพัฒนาต่อยอด  

## 🛠️ ฮาร์ดแวร์ที่ใช้
- ESP32 Dev Board  
- จอ TFT (ILI9341 หรือ ST7789 ขึ้นกับการตั้งค่าในโค้ด)  
- CT Sensor (เช่น SCT-013)  
- อุปกรณ์เสริม: แหล่งจ่ายไฟ, สาย Jumper  

## 📦 ไลบรารีที่ต้องใช้
ติดตั้งผ่าน **Arduino IDE Library Manager** หรือ GitHub:
- `Adafruit_GFX.h`  
- `Adafruit_ILI9341.h` หรือ `Adafruit_ST7789.h`  
- `QRCode.h` (สำหรับ QR code)  
- `Wire.h`, `SPI.h`  
- `TFT.h` แก้ไข Driver ตาม ship หน้าจอที่ใช้งานใน TFT_User_setup.h หากไม่ตั้งค่าในไฟล์นี้จะเกิด error ของการแสดงผล
  
## 🚀 วิธีใช้งาน
1. ติดตั้ง **Arduino IDE** และเพิ่ม ESP32 Core  
2. เปิดไฟล์ `.ino` ที่ต้องการ (`QR2.ino` หรือ `CT_TEST3.ino`)  
3. เลือกบอร์ด ESP32 ที่ใช้งาน (เช่น **ESP32 Dev Module**)  
4. แก้ไขค่าพิน TFT และการตั้งค่าอื่น ๆ ตามการต่อจริง  
5. กด **Upload** เพื่อแฟลชโค้ดลงบอร์ด  
6. เปิด Serial Monitor หรือตรวจสอบผลลัพธ์บนจอ TFT  

## 📷 ตัวอย่างการทำงาน
- **esp32-tft-ili9341.ino (Omise Qr Code).ino**: แสดง QR Code บนจอ TFT  
- **pzem-004t.ino**: อ่านค่ากระแสจาก CT Sensor และแสดงผลบนจอ  

## โปรเจคนี้ต้องทำงานรวมกับ server ซึ่งจะอยู่ในโปรเจคชื่อว่า server_qr_code_js ##

## 📄 License
โปรเจคนี้เผยแพร่ภายใต้ MIT License  
สามารถนำไปใช้งาน ปรับแต่ง และพัฒนาต่อยอดได้อย่างอิสระ

