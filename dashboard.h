#ifndef DASH_BOARD_H
#define DASH_BOARD_H

#include "main.h"

extern state_t state;
extern char time_str[9];
extern unsigned int gear_pos;
extern unsigned int speed;
extern char *gear_option[];

void dash_board_disp();

#endif