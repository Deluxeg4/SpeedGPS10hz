#ifndef MENU_H
#define MENU_H

enum MenuState {
  MENU_SHOW,
  MENU_DRAGY,
  MENU_WEB
};

extern MenuState currentMenu;

void menuInit();
void menuLoop();

#endif
