#include "dashboard.h"
#include "clcd.h"

/* External variables from main.c */
extern char time_str[9];
extern unsigned int gear_pos;
extern unsigned int speed;
extern char *gear_option[];

void dash_board_disp()
{
    if (state != dash_board)
        return;
        
    clcd_print("TIME     GEAR SPD", LINE1(0));
    
    /* Display time (first 8 chars) */
    clcd_print(time_str, LINE2(0));
    
    /* Display gear */
    clcd_print(gear_option[gear_pos], LINE2(9));
    
    /* Display speed (2 digits) */
    if (speed > 99)
        speed = 99;
        
    clcd_putch((speed / 10) + '0', LINE2(14));
    clcd_putch((speed % 10) + '0', LINE2(15));
}