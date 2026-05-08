#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* ================= OLED ================= */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

/* ================= GPS ================= */
TinyGPSPlus gps;
HardwareSerial SerialGPS(2); // RX=16 TX=17

float currentSpeed = 0;
int currentSat = 0;

/* ================= Spinner ================= */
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

/* ================= GPS SETUP ================= */
void setupGps(){
  SerialGPS.begin(9600, SERIAL_8N1, 16, 17);
  delay(1000);

  // เปลี่ยน baud เป็น 115200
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
  setupGps();

  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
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

  updateScreen();
  delay(100);
}

/* ================= SCREEN ================= */
void updateScreen() {
  spin1 = (spin1 + 1) % 4;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  /* ===== มุมซ้ายบน : Spinner + SAT ===== */
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(spinner[spin1]);

  display.setTextSize(2);
  display.setCursor(15, 0);
  display.print(spinner[spin2]);
  
  display.setTextSize(2);
  display.setCursor(30, 0);
  display.print(currentSat);

  display.setTextSize(1);
  display.setCursor(92, 0);

  if (gps.time.isValid()) {
    int hh = gps.time.hour() + 7;   // Thailand UTC+7
    if (hh >= 24) hh -= 24;

    if (hh < 10) display.print("0");
    display.print(hh);
    display.print(":");

    if (gps.time.minute() < 10) display.print("0");
    display.print(gps.time.minute());
  } else {
    display.setCursor(81, 0);
    display.print("NO DATA");
  }

  display.setTextSize(4);               
  display.setCursor(5, 28);          
  display.print(currentSpeed, 1);     
  

  display.setTextSize(1);
  display.setCursor(96, 10);
  display.print("km/h");

  display.display();
}

