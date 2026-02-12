#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TJpg_Decoder.h>

// === CONFIG ======================
#define T_CS_PIN 21
const char* ssid = "OPPO";
const char* password = "0825680994";
const char* serverURL = "https://qr-server-test-8.onrender.com";
const float price_per_kwh = 2000.0;
const char* charger_id = "CHARGER01";


#define TFT_BL   32            // LED back-light control pin
#define TFT_BACKLIGHT_ON HIGH  // ระดับเปิดไฟ backlight

#define SERIAL2_RX 2   // GPIO2 ← RX จาก Arduino
#define SERIAL2_TX 4   // GPIO4 ← TX จาก Arduino
#define SERIAL2_BAUD 9600

// =================================

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define FONT_SIZE 1

#define TS_MINX 364
#define TS_MAXX 3836
#define TS_MINY 19
#define TS_MAXY 3747



// String lastMsg = "";

String cpState = "";    // รับสถานะ CP จาก Arduino
bool showButtons = false;  // แสดงเมนูเลือก kWh เมื่อพร้อม


String arduinoMsg = "";

TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen touchscreen(T_CS_PIN);


// bool isWaiting = false;
bool tftDrawCallback(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  tft.pushImage(x, y, w, h, bitmap);
  return true;
}

int mapX(int x) {
  return map(x, TS_MINX, TS_MAXX, 0, SCREEN_WIDTH);
}

int mapY(int y) {
  return map(y, TS_MINY, TS_MAXY,0, SCREEN_HEIGHT);
}

struct Button {
  int x, y, w, h;
  const char* label;
  float kwh;
};

Button buttons[] = {
  { 85, 50, 70, 40, "0.01 KWH", 0.01 },
  { 85, 95, 70, 40, "10 KWH", 10 },
  { 85, 140, 70, 40, "15 KWH", 15 },
  { 85, 185, 70, 40, "20 KWH", 20 },
  { 85, 230, 70, 40, "25 KWH", 25 }
};

const int NUM_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);

unsigned long lastTouchTime = 0;
const unsigned long sleepTimeout = 30000;  // 60 วินาที
bool screenSleeping = false;

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
}


void drawWaitingScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  tft.drawCentreString("Waiting for EV...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 20, FONT_SIZE + 1);

  if (cpState.length() > 0) {
    tft.drawCentreString("State: " + cpState, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 10, FONT_SIZE + 1);
  }
}

void drawButtons() {
  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  for (int i = 0; i < NUM_BUTTONS; i++) {
    tft.drawRect(buttons[i].x, buttons[i].y, buttons[i].w, buttons[i].h, TFT_BLACK);
    tft.drawCentreString(buttons[i].label, buttons[i].x + buttons[i].w / 2, buttons[i].y + buttons[i].h / 2 - (FONT_SIZE * 4), FONT_SIZE);
  }
}

// ปุ่มย้อนกลับ
void drawCancelButton() {
  int btnW = 100;
  int btnH = 30;
  int btnX = (SCREEN_WIDTH - btnW) / 2;
  int btnY = SCREEN_HEIGHT - btnH - 10;

  tft.fillRect(btnX, btnY, btnW, btnH, TFT_LIGHTGREY);
  tft.drawRect(btnX, btnY, btnW, btnH, TFT_BLACK);
  tft.setTextColor(TFT_BLACK, TFT_LIGHTGREY);
  tft.drawCentreString("Cancel", btnX + btnW / 2, btnY + btnH / 2 - (FONT_SIZE * 4), FONT_SIZE + 1);
}

void drawChargingCancelButton() {
  int btnW = 100;
  int btnH = 30;
  int btnX = (SCREEN_WIDTH - btnW) / 2;
  int btnY = SCREEN_HEIGHT - btnH - 10;

  tft.fillRect(btnX, btnY, btnW, btnH, TFT_WHITE);
  tft.drawRect(btnX, btnY, btnW, btnH, TFT_BLACK);
  tft.setTextColor(TFT_BLACK, TFT_ORANGE);
  tft.drawCentreString("Cancel", btnX + btnW / 2, btnY + btnH / 2 - (FONT_SIZE * 4), FONT_SIZE + 1);
}

// วาดภาพ QR Code จาก URL
void drawJpegFromURL(const char* url) {
  HTTPClient http;
  http.begin(url);
  http.setTimeout(10000); // 10 วินาที
  int httpCode = http.GET();

  if (httpCode == 200) {
    int len = http.getSize();
    WiFiClient* stream = http.getStreamPtr();

    if (len <= 0 || len > 30000) {
      tft.fillScreen(TFT_RED);
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("Image too big", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE);
      // tft.fillRect(...);
      http.end();
      return;
    }

    uint8_t* jpgData = (uint8_t*)malloc(len);
    if (!jpgData) {
      tft.fillScreen(TFT_RED);
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("Memory error", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE);
      http.end();
      return;
    }

    int index = 0;
    while (http.connected() && index < len) {
      if (stream->available()) {
        jpgData[index++] = stream->read();
      }
    }

    tft.fillScreen(TFT_WHITE);
    // TJpgDec.drawJpg(0, 0, jpgData, len);
    TJpgDec.drawJpg(20, 60, jpgData, len); // จัดกึ่งกลาง
    drawCancelButton();                    // ✅ วาดปุ่ม Cancel ใต้รูป


    free(jpgData);

  } else {
    tft.fillScreen(TFT_RED);
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawCentreString("Failed to load QR", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE);
  }

  http.end();
}

bool checkPaymentStatus(float selectedKwh) {
  String checkUrl = String(serverURL) + "/check-payment/" + charger_id;
  HTTPClient http;
  http.begin(checkUrl);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String response = http.getString();
    StaticJsonDocument<512> json;
    DeserializationError error = deserializeJson(json, response);

    if (!error && json["paid"] == true) {
      Serial.println("Payment confirmed!");
      tft.fillScreen(TFT_WHITE);
      tft.setTextColor(TFT_BLACK, TFT_WHITE);
      tft.drawCentreString("Payment Successful", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 15, FONT_SIZE + 1);
      tft.drawCentreString("Starting Charging...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 15, FONT_SIZE + 1);

      // 👉 ส่งค่า kWh ไปยัง Arduino ผ่าน Serial2
      Serial2.println(String(selectedKwh));

      delay(3000);  // แสดงข้อความ 3 วินาที

      // ===== เริ่ม realtime monitoring =====
      float energyStart = 0.0;
      float energyNow = 0.0;
      bool energyCaptured = false;

      String arduinoMsg = "";

      while (true) {
        while (Serial2.available()) {
          char c = Serial2.read();
          if (c == '\n') {
            Serial.println("Arduino: " + arduinoMsg);

            // แสดงข้อมูลแบบหลายบรรทัด
            tft.fillScreen(TFT_WHITE);
            tft.setTextColor(TFT_BLACK, TFT_WHITE);
            int startY = 40;
            int lineSpacing = 25;
            int fontSize = FONT_SIZE + 1;
            int currentLine = 0;
            int start = 0;

            while (start < arduinoMsg.length()) {
              int spaceIndex = arduinoMsg.indexOf(' ', start);
              if (spaceIndex == -1) spaceIndex = arduinoMsg.length();
              String field = arduinoMsg.substring(start, spaceIndex);

              if (field.startsWith("Energy:")) {
                String valStr = field.substring(7);
                energyNow = valStr.toFloat();
                if (!energyCaptured) {
                  energyStart = energyNow;
                  energyCaptured = true;
                }
                float energyUsed = energyNow - energyStart;
                tft.drawString("Energy: " + String(energyUsed, 3) + " kWh", 20, startY + currentLine * lineSpacing, fontSize);
              } else {
                tft.drawString(field, 20, startY + currentLine * lineSpacing, fontSize);
              }

              currentLine++;
              start = spaceIndex + 1;
            }

            drawChargingCancelButton();  // ✅ วาดปุ่ม Cancel หลังแสดงข้อมูล

            // ตรวจครบหรือยัง
            if (energyCaptured && (energyNow - energyStart) >= selectedKwh) {
              // tft.fillScreen(TFT_GREEN);
              // tft.setTextColor(TFT_WHITE, TFT_WHITE);
              // tft.drawCentreString("Charging Complete!", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE + 2);
              // delay(5000);
              arduinoMsg = "";
              drawButtons();  // กลับหน้าแรก
              http.end();
              return true;
            }

            arduinoMsg = "";
          } else {
            arduinoMsg += c;
          }
        }

        // ✅ ตรวจการกดปุ่ม Cancel ระหว่างชาร์จ
        if (touchscreen.touched()) {
          TS_Point p = touchscreen.getPoint();
          int tx = mapX(p.x);
          int ty = mapY(p.y);
          if (isCancelButtonTouched(tx, ty)) {
            Serial.println("Charging canceled by user");
            Serial2.println("CANCEL");  // แจ้ง Arduino ให้หยุด
            tft.fillScreen(TFT_WHITE);
            tft.setTextColor(TFT_RED, TFT_WHITE);
            tft.drawCentreString("Charging Canceled", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE + 1);
            delay(10000);
            drawButtons();  // กลับหน้าแรก
            lastTouchTime = millis();  // รีเซ็ตเวลา
            http.end();
            return true;
          }
        }

        delay(100);
      }

      // while (true) {
      //   while (Serial2.available()) {
      //     char c = Serial2.read();
      //     if (c == '\n') {
      //       Serial.println("Arduino: " + arduinoMsg);

      //       // แสดงข้อมูลหลายบรรทัดบนหน้าจอ
      //       tft.fillScreen(TFT_WHITE);
      //       tft.setTextColor(TFT_BLACK, TFT_WHITE);

      //       int startY = 40;
      //       int lineSpacing = 25;
      //       int fontSize = FONT_SIZE + 1;
      //       int currentLine = 0;

      //       int start = 0;
      //       while (start < arduinoMsg.length()) {
      //         int spaceIndex = arduinoMsg.indexOf(' ', start);
      //         if (spaceIndex == -1) spaceIndex = arduinoMsg.length();

      //         String field = arduinoMsg.substring(start, spaceIndex);
      //         // tft.drawString(field, 20, startY + currentLine * lineSpacing, fontSize);
      //         // currentLine++;

      //         // // 👉 ดึงค่าพลังงาน
      //         // if (field.startsWith("Energy:")) {
      //         //   String valStr = field.substring(7); // ตัดคำว่า "Energy:"
      //         //   energyNow = valStr.toFloat();
      //         //   if (!energyCaptured) {
      //         //     energyStart = energyNow;
      //         //     energyCaptured = true;
      //         //   }
      //         // }
      //         if (field.startsWith("Energy:")) {
      //           String valStr = field.substring(7); // "0.234"
      //           energyNow = valStr.toFloat();
      //           if (!energyCaptured) {
      //             energyStart = energyNow;
      //             energyCaptured = true;
      //           }
      //           float energyUsed = energyNow - energyStart;
      //           tft.drawString("Energy: " + String(energyUsed, 3) + " kWh", 20, startY + currentLine * lineSpacing, fontSize);
      //         } else {
      //           tft.drawString(field, 20, startY + currentLine * lineSpacing, fontSize);
      //         }
      //         currentLine++;

      //         start = spaceIndex + 1;
      //       }

      //       // ✅ ตรวจว่าได้ครบ kWh หรือยัง
      //       if (energyCaptured && (energyNow - energyStart) >= selectedKwh) {
      //         tft.fillScreen(TFT_GREEN);
      //         tft.setTextColor(TFT_WHITE, TFT_GREEN);
      //         tft.drawCentreString("Charging Complete!", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE + 2);
      //         delay(5000);
      //         drawButtons();  // กลับหน้าหลัก
      //         http.end();
      //         return true;
      //       }

      //       arduinoMsg = "";
      //     } else {
      //       arduinoMsg += c;
      //     }
      //   }

      //   delay(100);  // ลดภาระ CPU
      // }

    }
  }

  http.end();
  return false;
}

bool isCancelButtonTouched(int x, int y) {
  int btnW = 100;
  int btnH = 30;
  int btnX = (SCREEN_WIDTH - btnW) / 2;
  int btnY = SCREEN_HEIGHT - btnH - 10;
  return (x >= btnX && x <= btnX + btnW && y >= btnY && y <= btnY + btnH);
}

// เรียก Omise API เพื่อขอ QR Code
void requestQRCode(float kwh) {
  HTTPClient http;
  http.begin(serverURL + String("/create-qr"));
  http.addHeader("Content-Type", "application/json");
  StaticJsonDocument<256> doc;
  doc["kwh_requested"] = kwh;
  doc["price_per_kwh"] = price_per_kwh;
  doc["charger_id"] = charger_id;
  String requestBody;
  serializeJson(doc, requestBody);

  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.drawCentreString("Selected:", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 30, FONT_SIZE + 1);
  tft.drawCentreString(String(kwh, 1) + " kWh", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE + 2);

  delay(2000);  // แสดงให้ผู้ใช้เห็น 2 วินาที (หรือปรับตามต้องการ)
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_WHITE);
  tft.drawCentreString("Loading QR...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE);

  int httpCode = http.POST(requestBody);
  if (httpCode == 200) {
    String response = http.getString();
    StaticJsonDocument<512> json;
    DeserializationError error = deserializeJson(json, response);
    if (!error) {
      const char* qr_path = json["qr_image_url"];
      if (qr_path && strlen(qr_path) > 0) {
        String fullUrl = String(serverURL) + String(qr_path);
        drawJpegFromURL(fullUrl.c_str());

        // 🔁 เริ่ม polling รอชำระเงิน 1 นาที
          unsigned long startTime = millis();
          bool paymentDone = false;

          // while (millis() - startTime < 60000) {
          //     if (checkPaymentStatus(kwh)) {
          //     paymentDone = true;
          //     break;
          //   }
          //   delay(300);  // ไม่ให้ loop หนัก
          // }

          // if (!paymentDone) {
          //   Serial.println("Timeout: No payment received.");
          //   tft.fillScreen(TFT_WHITE);
          //   tft.setTextColor(TFT_RED, TFT_WHITE);
          //   tft.drawCentreString("Time Out", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10, FONT_SIZE + 1);
          //   tft.drawCentreString("No payment received", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 10, FONT_SIZE);
          //   delay(3000);  // แสดงข้อความ timeout 3 วินาที
          // }

          // drawButtons();  // กลับไปหน้าแรก

          while (millis() - startTime < 60000) {
            if (checkPaymentStatus(kwh)) {
              paymentDone = true;
              break;
            }

            if (touchscreen.touched()) {
              TS_Point p = touchscreen.getPoint();
              int tx = mapX(p.x);
              int ty = mapY(p.y);
              if (isCancelButtonTouched(tx, ty)) {
                Serial.println("User canceled");
                tft.fillScreen(TFT_WHITE);
                tft.setTextColor(TFT_RED, TFT_WHITE);
                tft.drawCentreString("Transaction Canceled", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, FONT_SIZE + 1);
                delay(5000);
                drawButtons();
                lastTouchTime = millis();  // ✅ ป้องกันจอดับหลังเสร็จ
                return;  // 🛑 ยกเลิกการ polling ทันที
              }
            }

            delay(300);
          }
      }
    }
  }

  http.end();
}


void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, SERIAL2_RX, SERIAL2_TX);  // เปิด RX, TX
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);  // เปิด backlight ตอนเริ่มต้น

  delay(1000);
  connectWiFi();
  tft.init();
  tft.setRotation(4);
  tft.invertDisplay(true);   // ลองเปลี่ยนเป็น false ถ้าไม่ถูก

  touchscreen.begin();
  touchscreen.setRotation(0);
  TJpgDec.setJpgScale(1);
  TJpgDec.setSwapBytes(true);
  TJpgDec.setCallback(tftDrawCallback);
  // drawButtons();
  drawWaitingScreen();

}

void enterSleep() {
  tft.writecommand(0x10);  // สั่งจอเข้าสลีป
  digitalWrite(TFT_BL, !TFT_BACKLIGHT_ON);  // ปิดไฟ backlight
  screenSleeping = true;
} 

// void wakeUp() {
//   tft.writecommand(0x11);  // สั่งจอตื่น
//   delay(120);
//   digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);  // เปิดไฟ backlight
//   screenSleeping = false;
//   drawButtons();
// }


void wakeUp() {
  tft.writecommand(0x11);  // สั่งจอตื่น
  delay(120);
  digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
  screenSleeping = false;

  // ✅ ตรวจว่า CP ยังอยู่ใน State C หรือไม่
  if (cpState == "State C") {
    drawButtons();
    showButtons = true;
  } else {
    drawWaitingScreen();
    showButtons = false;
  }
}

// void loop() {
//   // ======= Touchscreen detect =======
//   if (touchscreen.touched()) {
//     TS_Point p = touchscreen.getPoint();
//     int x = mapX(p.x);
//     int y = mapY(p.y);
//     Serial.printf("Touch at: %d, %d\n", x, y);

//     // รีเซ็ต timeout sleep
//     lastTouchTime = millis();

//     // หากจอกำลังหลับ → ปลุก
//     if (screenSleeping) {
//       tft.writecommand(0x11);  // Wake up
//       delay(120);
//       drawButtons();
//       screenSleeping = false;
//       return;  // ข้ามสัมผัสครั้งแรกหลังตื่น
//     }

//     // ตรวจสอบว่าแตะปุ่มไหน
//     for (int i = 0; i < NUM_BUTTONS; i++) {
//       if (x > buttons[i].x && x < buttons[i].x + buttons[i].w &&
//           y > buttons[i].y && y < buttons[i].y + buttons[i].h) {
//         requestQRCode(buttons[i].kwh);
//         break;
//       }
//     }

//     delay(300);  // ป้องกันสัมผัสซ้ำเร็วเกินไป
//   }

// static String arduinoMsg = "";
// while (Serial2.available()) {
//   char c = Serial2.read();
//   if (c == '\n') {
//     arduinoMsg.trim(); // ตัด whitespace ขึ้นบรรทัดใหม่ออก
//     Serial.println("Arduino says: " + arduinoMsg);

//     if (arduinoMsg == "DONE") {
//       Serial.println("Charging complete signal received");
//       drawButtons();  // กลับไปหน้าเลือก kWh
//     } else {
//       // แสดงข้อความอื่น ๆ จาก Arduino ถ้ามี
//       tft.fillScreen(TFT_BLACK);
//       tft.setTextColor(TFT_WHITE, TFT_BLACK);
//       tft.drawString(arduinoMsg, 10, 40, 2);
//       delay(3000);
//       drawButtons();
//     }
//     arduinoMsg = "";
//   } else {
//     arduinoMsg += c;
//   }
// }
//   // ======= Sleep หน้าจอถ้าไม่มีการสัมผัสนานเกิน 60 วิ =======
//   // Sleep หน้าจอถ้าไม่มีสัมผัสนานเกิน timeout
//     if (!screenSleeping && millis() - lastTouchTime > sleepTimeout) {
//     enterSleep();
//   }

//   // ตรวจปลุกเฉพาะกรณีสัมผัสจริงหลังจากหลับแล้ว
//   if (screenSleeping && touchscreen.touched()) {
//     TS_Point p = touchscreen.getPoint();  // อ่านค่าให้ clear touch
//     wakeUp();
//     delay(300);  // ป้องกันการสัมผัสซ้ำ
//     return;
//   }

// }


void loop() {
  // ======= Touchscreen detect =======
  if (touchscreen.touched()) {

    // หากจอหลับอยู่ → ปลุกและออกจาก loop ทันที
    if (screenSleeping) {
      TS_Point p = touchscreen.getPoint();  // เคลียร์สัมผัส
      wakeUp();
      lastTouchTime = millis();  // รีเซ็ต timer หลังปลุก
      delay(300);                // หน่วงเพื่อป้องกันการสัมผัสซ้ำ
      return;
    }

    TS_Point p = touchscreen.getPoint();
    int x = mapX(p.x);
    int y = mapY(p.y);
    Serial.printf("Touch at: %d, %d\n", x, y);

    lastTouchTime = millis();  // รีเซ็ต timeout sleep

    // ตรวจสอบว่าแตะปุ่มไหน
    for (int i = 0; i < NUM_BUTTONS; i++) {
      if (x > buttons[i].x && x < buttons[i].x + buttons[i].w &&
          y > buttons[i].y && y < buttons[i].y + buttons[i].h) {
        requestQRCode(buttons[i].kwh);
        break;
      }
    }

    delay(300);  // ป้องกันสัมผัสซ้ำเร็วเกินไป
  }

  // // ======= อ่าน Serial2 =======
  // static String arduinoMsg = "";
  // while (Serial2.available()) {
  //   char c = Serial2.read();
  //   if (c == '\n') {
  //     arduinoMsg.trim();
  //     Serial.println("Arduino says: " + arduinoMsg);

  //     if (arduinoMsg == "DONE") {
  //       Serial.println("Charging complete signal received");
  //       drawButtons();
  //     } else {
  //       tft.fillScreen(TFT_BLACK);
  //       tft.setTextColor(TFT_WHITE, TFT_BLACK);
  //       tft.drawString(arduinoMsg, 10, 40, 2);
  //       delay(3000);
  //       drawButtons();
  //     }
  //     arduinoMsg = "";
  //   } else {
  //     arduinoMsg += c;
  //   }
  // }
  // ======= อ่าน Serial2 =======
//   static String arduinoMsg = "";
//   while (Serial2.available()) {
//     char c = Serial2.read();
//     if (c == '\n') {
//       arduinoMsg.trim();
//       Serial.println("Arduino says: " + arduinoMsg);

//       if (arduinoMsg == "DONE") {
//         Serial.println("Charging complete signal received");
//         drawButtons();
//       } 
//       else if (arduinoMsg == "Charging canceled by user") {
//         // ✅ ข้ามการแสดงข้อความซ้ำบนจอ
//         Serial.println("Skip showing 'Charging canceled by user'");
//       } 
//       else if (arduinoMsg == "CANCELLED") {
//         Serial.println("Skip showing 'CANCELLED'");
//       }
//       else if (arduinoMsg == "Charging Complete") {
//   // ข้ามแสดงข้อความซ้ำ
//         Serial.println("Skip showing 'Charging Complete'");
//       }
//       else {
//         tft.fillScreen(TFT_WHITE);
//         tft.setTextColor(TFT_BLACK, TFT_WHITE);
//         tft.drawString(arduinoMsg, 10, 40, 2);
//         delay(500);
//         drawButtons();
//       }

//       arduinoMsg = "";
//     } else {
//       arduinoMsg += c;
//     }
//   }

//   // ======= Sleep หน้าจอถ้าไม่มีสัมผัสนานเกิน timeout =======
//   if (!screenSleeping && millis() - lastTouchTime > sleepTimeout) {
//     enterSleep();
//   }
// }
    static String arduinoMsg = "";
    while (Serial2.available()) {
      char c = Serial2.read();
      if (c == '\n') {
        arduinoMsg.trim();
        Serial.println("Arduino says: " + arduinoMsg);

        // ✅ ตรวจสถานะ CP
        // if (arduinoMsg.startsWith("CP:")) {
        //   cpState = arduinoMsg.substring(3);
        //   Serial.println("CP State = " + cpState);

        //   if (cpState == "State C" && !showButtons) {
        //     drawButtons();           // แสดงเมนูเลือก kWh
        //     showButtons = true;
        //   } else if (cpState != "State C" && showButtons) {
        //     drawWaitingScreen();     // รถถอด → กลับหน้ารอ
        //     showButtons = false;
        //   }
        // }

        // else if (arduinoMsg == "DONE") {
        //   Serial.println("Charging complete signal received");
        //   drawWaitingScreen();
        //   showButtons = false;
        // } else {
        //   // ข้อความอื่น
        //   tft.fillScreen(TFT_WHITE);
        //   tft.setTextColor(TFT_BLACK, TFT_WHITE);
        //   tft.drawString(arduinoMsg, 10, 40, 2);
        //   delay(500);
        //   drawWaitingScreen();
        //   showButtons = false;
        // }
        if (arduinoMsg.startsWith("CP:")) {
          String newState = arduinoMsg.substring(3);
          if (newState != cpState) {
            cpState = newState;
            Serial.println("CP State = " + cpState);

            if (cpState == "State C") {
              drawButtons();
              showButtons = true;
            } else {
              drawWaitingScreen();  // ✅ เรียกทุกครั้งเมื่อไม่ใช่ State C
              showButtons = false;
            }
          }
        }
      //     cpState = arduinoMsg.substring(3);
      //     Serial.println("CP State = " + cpState);

      //   if (cpState == "State C" && !showButtons) {
      //     drawButtons();
      //     showButtons = true;
      //   } else if (cpState != "State C" && showButtons) {
      //     drawWaitingScreen();
      //     showButtons = false;
      //   }
      // }

      // ✅ ข้ามการแสดงข้อความบางประเภท
      else if (
        arduinoMsg == "DONE" ||
        arduinoMsg == "CANCELLED" ||
        arduinoMsg == "Charging Complete" ||
        arduinoMsg == "Charging canceled by user"
      ) {
        Serial.println("Skip showing message: " + arduinoMsg);

        lastTouchTime = millis();  // ป้องกันสลีปหลังจบการชาร์จ
        // ไม่ทำอะไรต่อ
      }

      // ✅ แสดงข้อความทั่วไปบนหน้าจอ
      else {
        tft.fillScreen(TFT_WHITE);
        tft.setTextColor(TFT_BLACK, TFT_WHITE);
        tft.drawString(arduinoMsg, 10, 40, 2);
        delay(500);
        drawWaitingScreen();
        showButtons = false;
      }

        arduinoMsg = "";
      } else {
        arduinoMsg += c;
      }
    }
// ======= Sleep หน้าจอถ้าไม่มีสัมผัสนานเกิน timeout =======
if (!screenSleeping && millis() - lastTouchTime > sleepTimeout) {
  enterSleep();
}

// ======= ตรวจปลุกเมื่อมีการสัมผัส =======
// if (screenSleeping && touchscreen.touched()) {
//   TS_Point p = touchscreen.getPoint();  // อ่านค่าเพื่อ clear touch
//   wakeUp();
//   delay(300);  // หน่วงกันสัมผัสซ้ำ
//   return;
// }
// ======= ตรวจปลุกเมื่อมีการสัมผัส =======
if (screenSleeping && touchscreen.touched()) {
  TS_Point p = touchscreen.getPoint();  // อ่านค่าเพื่อ clear touch
  wakeUp();
  lastTouchTime = millis();  // ✅ รีเซ็ตเวลา
  delay(300);  // หน่วงกันสัมผัสซ้ำ

  // ✅ รอจนกว่าจะปล่อยมือออกจากจอก่อนจะเริ่มทำงานใหม่
  while (touchscreen.touched()) {
    delay(10);
  }

  return;
}

}


