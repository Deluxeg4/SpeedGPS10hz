#include <HardwareSerial.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <TinyGPS++.h>

/* ================= OLED ================= */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(
  U8G2_R0,
  U8X8_PIN_NONE
);

/* ================= DRAGY DATA ================= */
float dragTimes[6]  = {0,0,0,0,0,0};
float dragSpeeds[6] = {0,0,0,0,0,0};
float totalDist = 0;
unsigned long startTime = 0;
bool isRacing = false;
bool raceFinished = false;

/* ================= GPS ================= */
TinyGPSPlus gps;
HardwareSerial SerialGPS(2);
const float targets[] = {18.28, 100.0, 201.0, 402.0, 600.0, 1000.0};

/* ================= BUTTON ================= */
const int button1 = 25;
const int button2 = 33;

bool lastBtn1 = LOW;
bool lastBtn2 = LOW;
unsigned long lastBtnTime = 0;
const unsigned long debounceDelay = 180;

/* ================= MENU ================= */
int menu = 0;
bool inSubMenu = false;

/* ================= STATUS ================= */
float currentSpeed = 0;
int currentSat = 0;

char spinner[] = "/-\\|";
byte spin1 = 0;
byte spin2 = 0;

/* ================= UBX 10Hz ================= */
const unsigned char ubxRate10Hz[] PROGMEM = {
  0x06,0x08,0x06,0x00,
  100,0x00,1,0,1,0
};

void sendUBX(const unsigned char *p, size_t len){
  SerialGPS.write(0xB5);
  SerialGPS.write(0x62);
  uint8_t a=0,b=0;
  while(len--){
    uint8_t c=pgm_read_byte(p++);
    a+=c; b+=a;
    SerialGPS.write(c);
  }
  SerialGPS.write(a);
  SerialGPS.write(b);
}

void setupGps(){
  SerialGPS.begin(9600, SERIAL_8N1, 16, 17);
  delay(1000);
  SerialGPS.print("$PUBX,41,1,0003,0003,115200,0*1C\r\n");
  delay(200);
  SerialGPS.end();
  SerialGPS.begin(115200, SERIAL_8N1, 16, 17);
  delay(500);
  sendUBX(ubxRate10Hz, sizeof(ubxRate10Hz));
}

/* ================= SETUP ================= */
void setup(){
  Serial.begin(115200);

  pinMode(button1, INPUT);   // ใช้ INPUT + R 10k
  pinMode(button2, INPUT);

  Wire.begin();
  u8g2.begin();
  setupGps();
}

/* ================= BUTTON HANDLER ================= */
void handleButtons(){
  bool btn1 = digitalRead(button1);
  bool btn2 = digitalRead(button2);

  if (millis() - lastBtnTime > debounceDelay) {

    if (lastBtn1 == LOW && btn1 == HIGH) {
      lastBtnTime = millis();

      if (!inSubMenu) {
        menu = (menu + 1) % 3;
      }
      else if (menu == 1) {
        for (int i = 0; i < 6; i++) {
          dragTimes[i] = 0;
          dragSpeeds[i] = 0;
        }
        totalDist = 0;
        isRacing = false;
        raceFinished = false;
      }
    }

    if (lastBtn2 == LOW && btn2 == HIGH) {
      lastBtnTime = millis();
      inSubMenu = !inSubMenu;
    }
  }

  lastBtn1 = btn1;
  lastBtn2 = btn2;
}

/* ================= LOOP ================= */
void loop(){

  while (SerialGPS.available()){
    gps.encode(SerialGPS.read());
    spin2 = (spin2 + 1) % 4;
  }

  if (gps.speed.isValid())
    currentSpeed = gps.speed.kmph();

  if (gps.satellites.isValid())
    currentSat = gps.satellites.value();

  if (currentSat < 3) {
    loadingRadar();
    return;
  }

  handleButtons();

  if (!inSubMenu) {
    showMenu(menu);
  } else {
    selectMenu(menu);
  }
}

/* ================= MENU SELECT ================= */
void selectMenu(int m) {
  if (m == 0) Menu1();
  else if (m == 1) Menu2();
}

/* ================= LOADING RADAR ================= */
void loadingRadar() {
  static int angle = 0;

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(12, 10, "Searching satellite");

  int cx = 64;
  int cy = 40;

  u8g2.drawCircle(cx, cy, 8);
  u8g2.drawCircle(cx, cy, 16);
  u8g2.drawCircle(cx, cy, 24);

  float rad = angle * DEG_TO_RAD;
  u8g2.drawLine(cx, cy, cx + cos(rad) * 24, cy + sin(rad) * 24);

  u8g2.setCursor(0, 62);
  u8g2.print("SAT: ");
  u8g2.print(currentSat);

  u8g2.sendBuffer();
  angle = (angle + 6) % 360;
}

/* ================= SHOW MENU (เดิม) ================= */
void showMenu(int m) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);

  if (m == 0) u8g2.drawFrame(20, 3, 88, 14);
  else if (m == 1) u8g2.drawFrame(20, 23, 88, 14);
  else if (m == 2) u8g2.drawFrame(20, 45, 88, 14);

  u8g2.drawStr(30, 13, "Speedometer");
  u8g2.drawStr(46, 33, "Dragy");
  u8g2.drawStr(41, 55, "Webshow");

  u8g2.sendBuffer();
}

/* ================= SPEEDOMETER (เดิม) ================= */
void Menu1() {
  spin1 = (spin1 + 1) % 4;

  u8g2.clearBuffer();

  // ===== Spinner + SAT =====
  u8g2.setFont(u8g2_font_logisoso18_tf);
  u8g2.drawStr(0, 18, String(spinner[spin1]).c_str());
  u8g2.drawStr(14, 18, String(spinner[spin2]).c_str());

  u8g2.setCursor(30, 18);
  u8g2.print(currentSat);

  // ===== เวลา =====
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setCursor(81, 10);

  if (gps.time.isValid()) {
    int hh = gps.time.hour() + 7;
    if (hh >= 24) hh -= 24;
    int mm = gps.time.minute();

    if (hh < 10) u8g2.print("0");
    u8g2.print(hh);
    u8g2.print(":");
    if (mm < 10) u8g2.print("0");
    u8g2.print(mm);
  } else {
    u8g2.print("NO DATA");
  }

  // ===== ความเร็ว =====
  u8g2.setFont(u8g2_font_logisoso38_tn);
  u8g2.setCursor(5, 62);
  u8g2.print(currentSpeed, 1);

  // ===== หน่วย =====
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setCursor(96, 22);
  u8g2.print("km/h");

  u8g2.sendBuffer();
}


/* ================= DRAGY (เดิม) ================= */
void Menu2() {

  u8g2.clearBuffer();   // ✅ ต้องอยู่บนสุด

  /* ===== Header ===== */
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(5, 9,  "dist");
  u8g2.drawStr(47, 9, "time");
  u8g2.drawStr(93, 9, "speed");

  /* ===== เส้นตาราง ===== */
  u8g2.drawLine(0, 11, 127, 11);
  u8g2.drawLine(38, 0, 38, 63);
  u8g2.drawLine(85, 0, 85, 63);

  /* ===== Logic Dragy ===== */
  if (currentSpeed > 3.0 && !isRacing && !raceFinished) {
    isRacing = true;
    startTime = millis();
    totalDist = 0;
  }

  if (isRacing) {
    totalDist += (currentSpeed / 3.6) * 0.1;

    for (int i = 0; i < 6; i++) {
      if (totalDist >= targets[i] && dragTimes[i] == 0) {
        dragTimes[i] = (millis() - startTime) / 1000.0;
        dragSpeeds[i] = currentSpeed;
      }
    }

    if (dragTimes[5] > 0) isRacing = false;
  }

  /* ===== ตารางข้อมูล ===== */
  u8g2.setFont(u8g2_font_4x6_tr);
  const char* labels[] = {"60ft","100m","201m","402m","600m","1000m"};

  for (int i = 0; i < 6; i++) {
    int y = 19 + (i * 8.5);
    u8g2.drawStr(7, y, labels[i]);

    u8g2.setCursor(50, y);
    u8g2.print(dragTimes[i], 1);

    u8g2.setCursor(98, y);
    u8g2.print((int)dragSpeeds[i]);
  }

  u8g2.sendBuffer();   // ✅ ส่งทีเดียว
}
