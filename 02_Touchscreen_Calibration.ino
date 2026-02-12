//>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> 02_Touchscreen_Calibration
//---------------------------------------- Including Libraries.
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
//---------------------------------------- 

// Defines the T_CS Touchscreen PIN.
#define T_CS_PIN    21 //--> T_CS

// Defines the width and height of the screen, also the font size.
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320
#define FONT_SIZE 2

// Declaring the "TFT_eSPI" object as "tft".
TFT_eSPI tft = TFT_eSPI();

// Declaring the "XPT2046_Touchscreen" object as "touchscreen" and its settings.
XPT2046_Touchscreen touchscreen(T_CS_PIN);



//________________________________________________________________________________ VOID SETUP()
void setup() {
  // put your setup code here, to run once:

  Serial.begin(115200);
  Serial.println();
  delay(3000);

  // Start the SPI for the touchscreen and init the touchscreen.
  touchscreen.begin();

  // Set the Touchscreen rotation in landscape mode.
  // Note: in some displays, the touchscreen might be upside down, so you might need to set the rotation to 2. "touchscreen.setRotation(2);"
  touchscreen.setRotation(1);

  tft.init();
  tft.setRotation(1);

  // Clear the screen before writing to it
  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  
  // Set X and Y coordinates for center of display
  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 2;

  tft.drawCentreString("Hello, world!", centerX, 30, FONT_SIZE);
  tft.drawCentreString("Touch screen to test", centerX, centerY, FONT_SIZE);
}
//________________________________________________________________________________ 



//________________________________________________________________________________ VOID LOOP()
void loop() {
  // put your main code here, to run repeatedly:

  // Checks if Touchscreen was touched, and prints X, Y and Pressure (Z) info on the TFT display and Serial Monitor.
  if (touchscreen.touched()) {
    // Get Touchscreen points
    TS_Point p = touchscreen.getPoint();

    //---------------------------------------- Print Touchscreen info about X, Y and Pressure (Z) on the Serial Monitor.
    Serial.print("p.x = ");
    Serial.print(p.x);
    Serial.print(" | p.y = ");
    Serial.print(p.y);
    Serial.print(" | Pressure = ");
    Serial.println(p.z);
    //----------------------------------------
    
    //---------------------------------------- Print Touchscreen info about X, Y and Pressure (Z) on the TFT Display.
    // Clear TFT screen
    tft.fillScreen(TFT_WHITE);
    tft.setTextColor(TFT_BLACK, TFT_WHITE);
  
    int centerX = SCREEN_WIDTH / 2;
    int textY = 80;
   
    String tempText = "p.x = " + String(p.x);
    tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);
  
    textY += 20;
    tempText = "p.y = " + String(p.y);
    tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);
  
    textY += 20;
    tempText = "Pressure = " + String(p.z);
    tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);
    //----------------------------------------

    delay(50);
  }
}
//________________________________________________________________________________ 
//<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<





// #include <SPI.h>
// #include <TFT_eSPI.h>
// #include <XPT2046_Touchscreen.h>

// #define T_CS_PIN    13 // T_CS

// #define SCREEN_WIDTH  240
// #define SCREEN_HEIGHT 320
// #define FONT_SIZE     2

// // ค่าคาลิเบรตที่ได้จากการแตะ 4 มุมหน้าจอ
// #define TS_MINX 364
// #define TS_MAXX 3836
// #define TS_MINY 19
// #define TS_MAXY 3747

// TFT_eSPI tft = TFT_eSPI();
// XPT2046_Touchscreen touchscreen(T_CS_PIN);

// int mapX(int x) {
//   return map(x, TS_MINX, TS_MAXX, 0, SCREEN_WIDTH);
// }

// int mapY(int y) {
//   // แกน Y ของจอ TFT และ Touchscreen ตรงข้ามกัน ต้องสลับค่าบน-ล่าง
//   return map(y, TS_MINY, TS_MAXY, SCREEN_HEIGHT, 0);
// }

// void setup() {
//   Serial.begin(115200);
//   delay(3000);

//   touchscreen.begin();
//   touchscreen.setRotation(0);

//   tft.init();
//   tft.setRotation(0);
//   tft.fillScreen(TFT_WHITE);
//   tft.setTextColor(TFT_BLACK, TFT_WHITE);

//   tft.drawCentreString("Touch screen to test", SCREEN_WIDTH/2, 30, FONT_SIZE);

//   // วาดปุ่มเป็นสี่เหลี่ยมง่ายๆ ตำแหน่ง (70,130) ขนาด 100x50
//   tft.drawRect(70, 130, 100, 50, TFT_BLACK);
//   tft.drawCentreString("Press Me", 120, 150, FONT_SIZE);
// }

// void loop() {
//   if (touchscreen.touched()) {
//     TS_Point p = touchscreen.getPoint();

//     int x = mapX(p.x);
//     int y = mapY(p.y);

//     Serial.printf("Touch at: %d, %d\n", x, y);

//     if (x > 70 && x < 170 && y > 130 && y < 180) {
//       tft.fillScreen(TFT_WHITE);
//       tft.setTextColor(TFT_BLACK, TFT_WHITE);
//       tft.drawCentreString("Hello", SCREEN_WIDTH/2, SCREEN_HEIGHT/2, FONT_SIZE);
//       delay(1000);

//       // กลับไปแสดงหน้าจอเมนูเดิม
//       tft.fillScreen(TFT_WHITE);
//       tft.drawRect(70, 130, 100, 50, TFT_BLACK);
//       tft.drawCentreString("Press Me", 120, 150, FONT_SIZE);
//     }

//     delay(100);
//   }
// }



// #include <SPI.h>
// #include <TFT_eSPI.h>
// #include <XPT2046_Touchscreen.h>

// #define T_CS_PIN    13

// #define SCREEN_WIDTH  240
// #define SCREEN_HEIGHT 320
// #define FONT_SIZE     2

// #define TS_MINX 364
// #define TS_MAXX 3836
// #define TS_MINY 19
// #define TS_MAXY 3747

// TFT_eSPI tft = TFT_eSPI();
// XPT2046_Touchscreen touchscreen(T_CS_PIN);

// int mapX(int x) {
//   return map(x, TS_MINX, TS_MAXX, 0, SCREEN_WIDTH);
// }

// int mapY(int y) {
//   return map(y, TS_MINY, TS_MAXY, SCREEN_HEIGHT, 0);
// }

// struct Button {
//   int x, y, w, h;
//   const char* label;
//   const char* msg;
// };

// Button buttons[] = {
//   { 20,  50, 80, 40, "Button 1", "Hello from Btn 1" },
//   { 130, 50, 80, 40, "Button 2", "Hello from Btn 2" },
//   { 75,  130, 90, 50, "Button 3", "Hello from Btn 3" }
// };

// // Button buttons[] = {
// //   { 10,  100, 70, 40, "Button 1", "Hello from Btn 1" },
// //   { 90,  100, 70, 40, "Button 2", "Hello from Btn 2" },
// //   { 170, 100, 70, 40, "Button 3", "Hello from Btn 3" }
// // };

// void drawButtons() {
//   tft.fillScreen(TFT_WHITE);
//   tft.setTextColor(TFT_BLACK, TFT_WHITE);
//   for (int i = 0; i < 3; i++) {
//     tft.drawRect(buttons[i].x, buttons[i].y, buttons[i].w, buttons[i].h, TFT_BLACK);
//     tft.drawCentreString(buttons[i].label, buttons[i].x + buttons[i].w/2, buttons[i].y + buttons[i].h/2 - 8, FONT_SIZE);
//   }
// }

// void setup() {
//   Serial.begin(115200);
//   delay(3000);

//   touchscreen.begin();
//   touchscreen.setRotation(0);

//   tft.init();
//   tft.setRotation(0);

//   drawButtons();
// }

// void loop() {
//   if (touchscreen.touched()) {
//     TS_Point p = touchscreen.getPoint();

//     int x = mapX(p.x);
//     int y = mapY(p.y);

//     Serial.printf("Touch at: %d, %d\n", x, y);

//     for (int i = 0; i < 3; i++) {
//       if (x > buttons[i].x && x < buttons[i].x + buttons[i].w &&
//           y > buttons[i].y && y < buttons[i].y + buttons[i].h) {

//         tft.fillScreen(TFT_WHITE);
//         tft.setTextColor(TFT_BLACK, TFT_WHITE);
//         tft.drawCentreString(buttons[i].msg, SCREEN_WIDTH/2, SCREEN_HEIGHT/2, FONT_SIZE);

//         delay(1500);
//         drawButtons();

//         break;
//       }
//     }
//     delay(100);
//   }
// }
