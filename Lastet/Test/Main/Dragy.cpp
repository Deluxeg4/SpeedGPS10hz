#include "Dragy.h"
#include "Menu.h"
#include <Arduino.h>

void dragyInit() {}

void dragyLoop() {
  if (currentMenu != MENU_DRAGY) return;

  // ใส่ logic 0-100 / 0-200 / 400m
  // ใช้ GPS speed + timer
}
