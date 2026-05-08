#include <Arduino.h>
#include "Menu.h"

MenuState currentMenu = MENU_SHOW;

#define BTN_NEXT 25
#define BTN_OK   33

void menuInit() {
  pinMode(BTN_NEXT, INPUT);
  pinMode(BTN_OK, INPUT);
}

void menuLoop() {
  static unsigned long last = 0;
  if (millis() - last < 200) return;

  if (!digitalRead(BTN_NEXT)) {
    currentMenu = (MenuState)((currentMenu + 1) % 3);
    last = millis();
  }

  if (!digitalRead(BTN_OK)) {
    // ใช้ถ้าจะมี enter / reset
    last = millis();
  }
}
