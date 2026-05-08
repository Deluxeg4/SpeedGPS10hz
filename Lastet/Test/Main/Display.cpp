#include "Display.h"
#include "Menu.h"
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <Arduino.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void displayInit() {
  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
}

void displayLoop() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (currentMenu == MENU_SHOW) {
    display.setTextSize(2);
    display.setCursor(0,0);
    display.print("SHOW");
  }
  else if (currentMenu == MENU_DRAGY) {
    display.setTextSize(2);
    display.setCursor(0,0);
    display.print("DRAGY");
  }
  else if (currentMenu == MENU_WEB) {
    display.setTextSize(2);
    display.setCursor(0,0);
    display.print("WEB");
  }

  display.display();
}
