#ifndef MENU_H
#define MENU_H

#include "main.h"  // Add this line

#define TOTAL_OPTIONS 4

extern state_t state;  // Declare state here
extern char *menu_option[];
extern unsigned char key_menu;
extern unsigned int pointer;
extern unsigned int count;

void menu_opt_disp();

#endif