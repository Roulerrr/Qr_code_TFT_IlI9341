#include <PZEM004Tv30.h>

PZEM004Tv30 pzem(11, 12);  // RX, TX

const int relayPin = 7;
const int cpPin = A0;

float target_kwh = 0.0;
bool charging = false;
float energy_start = 0.0;

unsigned long chargingStartTime = 0;
const unsigned long maxChargingTime = 4UL * 60UL * 60UL * 1000UL;  // 4 ชั่วโมง

String cpState = "UNKNOWN";

float getCPVoltage() {
  int analogVal = analogRead(cpPin);
  float v = analogVal * (5.0 / 1023.0);
  return v * ((47.0 + 10.0) / 10.0);  // Divider: R1=47k, R2=10k
}

String detectCPState(float v) {
  if (v >= 11.5 && v <= 12.5)
    return "State A";
  else if (v >= 8.5 && v <= 9.5)
    return "State B";
  else if (v >= 5.0 && v <= 6.9)
    return "State C";
  else if (v >= 2.5 && v <= 3.5)
    return "State D";
  else
    return "State E";
}

void setup() {
  Serial.begin(9600);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);
}

void loop() {
  float cpVoltage = getCPVoltage();
  String newCPState = detectCPState(cpVoltage);

  // ถ้า CP state เปลี่ยน ส่งข้อความแจ้ง Serial
  if (newCPState != cpState) {
    cpState = newCPState;
    Serial.println("CP:" + cpState);  // ส่งสถานะให้ ESP32 หรืออุปกรณ์อื่น
  }

  // อ่านข้อมูลจาก Serial (รับ target kWh หรือ CANCEL)
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input == "CANCEL") {
      if (charging) {
        charging = false;
        digitalWrite(relayPin, LOW);
        Serial.println("CANCELLED");
        Serial.println("Charging canceled by user");
        target_kwh = 0.0;
        energy_start = 0.0;
        chargingStartTime = 0;
      }
    } else {
      target_kwh = input.toFloat();
      Serial.println("SETKWH:" + input);
    }
  }

  // เริ่มชาร์จเมื่อ CP อยู่ใน State C และมี target kWh กำหนด
  if (cpState == "State C") {
    if (!charging && target_kwh > 0) {
      charging = true;
      energy_start = pzem.energy();
      chargingStartTime = millis();
      digitalWrite(relayPin, HIGH);
      Serial.println("START CHARGING");
    }
  } else {
    // ถ้า CP ไม่ใช่ State C ขณะชาร์จ ให้หยุดชาร์จทันที
    if (charging) {
      charging = false;
      digitalWrite(relayPin, LOW);
      Serial.println("STOP CHARGING - CP not in State C");
    }
  }

  // ขณะกำลังชาร์จ อ่านค่า PZEM และตรวจสอบสถานะชาร์จ
  if (charging) {
      float voltage = pzem.voltage();
      float current = pzem.current();
      float power   = pzem.power();
      float energy  = pzem.energy();
      float freq    = pzem.frequency();
      float pf      = pzem.pf();

      // ตรวจสอบความผิดพลาดของเซนเซอร์
      if (voltage <= 0 || current < 0) {
        Serial.println("Error reading sensor");
        charging = false;
        digitalWrite(relayPin, LOW);
        Serial.println("STOP");
        return;  // ออกจาก loop() ชั่วคราวเพื่อป้องกัน loop ถัดไปทำงานผิด
      }

      // แสดงข้อมูลสรุปทาง Serial
      String msg = "Voltage:" + String(voltage, 1) + "V "
                + "Current:" + String(current, 2) + "A "
                + "Power:" + String(power, 1) + "W "
                + "Energy:" + String(energy, 3) + "kWh "
                + "Frequency:" + String(freq, 1) + "Hz "
                + "PF:" + String(pf, 2);
      Serial.println(msg);

      // ตรวจสอบว่าชาร์จครบหรือเกิน target แล้วหรือยัง
      if ((energy - energy_start) >= target_kwh) {
        charging = false;
        digitalWrite(relayPin, LOW);
        Serial.println("DONE");
        Serial.println("Charging Complete");
        target_kwh = 0.0;
        energy_start = 0.0;
        chargingStartTime = 0;
      } 
      // ตรวจสอบ timeout ชาร์จเกินเวลาที่กำหนด
      else if (millis() - chargingStartTime > maxChargingTime) {
        charging = false;
        digitalWrite(relayPin, LOW);
        Serial.println("TIMEOUT");
        Serial.println("Charging Timeout");
        target_kwh = 0.0;
        energy_start = 0.0;
        chargingStartTime = 0;
      }
  }

  delay(1000);  // หน่วงเวลา 1 วินาที เพื่ออ่านค่า CP และ PZEM ไม่ถี่เกินไป
}

