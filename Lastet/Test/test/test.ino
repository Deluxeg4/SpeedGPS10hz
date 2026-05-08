#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define BTN_MODE 25
#define BTN_START 33

TinyGPSPlus gps;
HardwareSerial SerialGPS(2); 

float currentSpeed = 0;
int currentSat = 0;

enum Page { PAGE_NORMAL, PAGE_TIMER };
Page currentPage = PAGE_NORMAL;

bool startReq = false, countdown = false, running = false;
unsigned long cdStart, raceStart;
float time0_40 = 0, time40_80 = 0, time80_100 = 0;
unsigned long t40 = 0, t80 = 0;
int timerState = 0; 
unsigned long lastBtnPress = 0;

char spinner[] = "/-\\|";
byte spin1 = 0;
byte spin2 = 0;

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

void resetTimerOnly() {
  startReq = false; countdown = false; running = false;
  time0_40 = 0; time40_80 = 0; time80_100 = 0;
  t40 = 0; t80 = 0; timerState = 0; raceStart = 0;
}

void timerLogic() {
  if (startReq && !countdown && !running) {
    resetTimerOnly();
    cdStart = millis();
    countdown = true;
    startReq = false;
  }

  if (countdown) {
    unsigned long elapsedCD = millis() - cdStart;
    if (elapsedCD < 1000) timerState = 1;
    else if (elapsedCD < 2000) timerState = 2;
    else if (elapsedCD < 3000) timerState = 3;
    else { countdown = false; running = true; timerState = 4; }
  }

  if (running) {
    if (raceStart == 0 && currentSpeed > 2) raceStart = millis();
    if (raceStart > 0) {
      float currentElapsed = (millis() - raceStart) / 1000.0;
      if (currentSpeed >= 40 && time0_40 == 0) { time0_40 = currentElapsed; t40 = millis(); }
      if (currentSpeed >= 80 && time40_80 == 0 && t40 > 0) { time40_80 = (millis() - t40) / 1000.0; t80 = millis(); }
      if (currentSpeed >= 100 && time80_100 == 0 && t80 > 0) { time80_100 = (millis() - t80) / 1000.0; timerState = 5; running = false; }
    }
  }
}

void updateScreen() {
  spin1 = (spin1 + 1) % 4;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(spinner[spin1]);
  display.setCursor(15, 0);
  display.print(spinner[spin2]);
  display.setCursor(30, 0);
  display.print(currentSat);

  display.setTextSize(1);
  display.setCursor(92, 0);
  if (gps.time.isValid()) {
    int hh = gps.time.hour() + 7;
    if (hh >= 24) hh -= 24;
    if (hh < 10) display.print("0");
    display.print(hh); display.print(":");
    if (gps.time.minute() < 10) display.print("0");
    display.print(gps.time.minute());
  } else {
    display.setCursor(81, 0);
    display.print("NO DATA");
  }

  if (currentPage == PAGE_NORMAL) {
    display.setTextSize(4);
    display.setCursor(5, 28);          
    display.print(currentSpeed, 1);
    display.setTextSize(1);
    display.setCursor(96, 10);
    display.print("km/h");
  } 
  else {
    display.setTextSize(1);
    display.setCursor(0, 20);  display.printf("0-40   : %.2f s", time0_40);
    display.setCursor(0, 33);  display.printf("40-80  : %.2f s", time40_80);
    display.setCursor(0, 46);  display.printf("80-100 : %.2f s", time80_100);

    if (timerState >= 1 && timerState <= 3) {
      display.fillRect(90, 20, 35, 35, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(95, 32); 
      if(timerState==1) display.print("RDY");
      if(timerState==2) display.print("SET");
      if(timerState==3) display.print("GO!");
    } else {
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(95, 25); display.setTextSize(2); display.print((int)currentSpeed);
    }
  }
  display.display();
}

void setup(){
  Serial.begin(115200);
  pinMode(BTN_MODE, INPUT);
  pinMode(BTN_START, INPUT);

  setupGps();

  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
}

void loop(){
  while (SerialGPS.available()){
    if (gps.encode(SerialGPS.read())) {
      spin2 = (spin2 + 1) % 4;
    }
  }

  if (gps.speed.isValid()) currentSpeed = gps.speed.kmph();
  if (gps.satellites.isValid()) currentSat = gps.satellites.value();

  if (digitalRead(BTN_MODE) == HIGH && (millis() - lastBtnPress > 300)) {
    currentPage = (currentPage == PAGE_NORMAL) ? PAGE_TIMER : PAGE_NORMAL;
    lastBtnPress = millis();
  }
  if (digitalRead(BTN_START) == HIGH && currentPage == PAGE_TIMER && (millis() - lastBtnPress > 300)) {
    startReq = true;
    lastBtnPress = millis();
  }

  if (currentPage == PAGE_TIMER) timerLogic();
  
  updateScreen();
}