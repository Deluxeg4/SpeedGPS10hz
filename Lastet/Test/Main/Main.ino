#include "Menu.h"
#include "Display.h"
#include "Dragy.h"


void setup() {
  Serial.begin(115200);

  displayInit();
  menuInit();
  dragyInit();

}

void loop() {
  menuLoop();        // อ่านปุ่ม + เปลี่ยนเมนู
  displayLoop();     // วาดหน้าจอ
  dragyLoop();       // คำนวณ Drag

}
