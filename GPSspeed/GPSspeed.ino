#include <TinyGPS++.h>
#include <HardwareSerial.h>

// สร้าง Object สำหรับ TinyGPS++ และ HardwareSerial
TinyGPSPlus gps;
HardwareSerial SerialGPS(2); // ใช้ UART2 (GPIO 16, 17)

// UBX Command: ตั้งค่า Update Rate เป็น 10Hz (100ms)
const unsigned char ubxRate10Hz[] PROGMEM = { 0x06, 0x08, 0x06, 0x00, 100, 0x00, 0x01, 0x00, 0x01, 0x00 };

// ฟังก์ชันส่งคำสั่ง UBX (Binary Protocol)
void sendUBX(const unsigned char *progmemBytes, size_t len) {
  SerialGPS.write(0xB5); // SYNC1
  SerialGPS.write(0x62); // SYNC2

  uint8_t a = 0, b = 0;
  while (len-- > 0) {
    uint8_t c = pgm_read_byte(progmemBytes++);
    a += c;
    b += a;
    SerialGPS.write(c);
  }
  SerialGPS.write(a); // CHECKSUM A
  SerialGPS.write(b); // CHECKSUM B
}

void setupGpsModule() {
  // 1. เริ่มต้นที่ Baud rate มาตรฐานของ M8N (9600)
  SerialGPS.begin(9600, SERIAL_8N1, 16, 17); 
  delay(1000);

  // 2. สั่งเปลี่ยน Baud rate ภายในตัว GPS เป็น 115200
  Serial.println("Changing GPS Baud rate to 115200...");
  SerialGPS.print("$PUBX,41,1,0003,0003,115200,0*1C\r\n");
  SerialGPS.flush();
  delay(100);

  // 3. ปิด Serial2 เดิม และเปิดใหม่ที่ 115200
  SerialGPS.end();
  SerialGPS.begin(115200, SERIAL_8N1, 16, 17);
  delay(500);

  // 4. ส่งคำสั่ง UBX เพื่อตั้งค่าเป็น 10Hz
  Serial.println("Setting Update Rate to 10Hz...");
  sendUBX(ubxRate10Hz, sizeof(ubxRate10Hz));
  delay(100);

  // 5. Disable NMEA sentences ที่ไม่จำเป็น (ลดโหลด Serial)
  Serial.println("Disabling unnecessary NMEA sentences...");
  SerialGPS.print("$PUBX,40,GLL,0,0,0,0*5C\r\n"); // ปิด GLL
  SerialGPS.print("$PUBX,40,GSA,0,0,0,0*4E\r\n"); // ปิด GSA
  SerialGPS.print("$PUBX,40,GSV,0,0,0,0*59\r\n"); // ปิด GSV
  SerialGPS.print("$PUBX,40,VTG,0,0,0,0*5E\r\n"); // ปิด VTG
  
  Serial.println("GPS Configuration Done.");
}

String dateFromGPS() {
  if (gps.date.isValid() && gps.time.isValid()) {
    char buffer[32];
    // จัดรูปแบบ YYYYMMDD_HHMMSSCC (CC = Centiseconds)
    sprintf(buffer, "%04d%02d%02d_%02d%02d%02d%02d", 
            gps.date.year(), gps.date.month(), gps.date.day(),
            gps.time.hour(), gps.time.minute(), gps.time.second(), gps.time.centisecond());
    return String(buffer);
  }
  return "WAITING_FOR_FIX";
}

void setup() {
  Serial.begin(115200);
  setupGpsModule();
  Serial.println("System Ready!");
}

void loop() {
  // อ่านข้อมูลจาก GPS ตลอดเวลา
  while (SerialGPS.available() > 0) {
    gps.encode(SerialGPS.read());
  }

  // แสดงผลข้อมูลทุกๆ 100ms (ตามความเร็ว GPS)
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 200) { 
    if (gps.location.isUpdated()) {
      Serial.print("Time: ");
      Serial.print(dateFromGPS());
      Serial.print(" | Lat: ");
      Serial.print(gps.location.lat(), 6);
      Serial.print(" | Lon: ");
      Serial.print(gps.location.lng(), 6);
      Serial.print(" | Speed: ");
      Serial.print(gps.speed.kmph());
      Serial.println(" km/h");
      Serial.print(gps.satellites.value());
      Serial.println(" Sat");
    }
    lastUpdate = millis();
  }
}