# 1 "dashboard.c"
# 1 "<built-in>" 1
# 1 "<built-in>" 3
# 285 "<built-in>" 3
# 1 "<command line>" 1
# 1 "<built-in>" 2
# 1 "C:/Program Files (x86)/Microchip/MPLABX/v5.35/packs/Microchip/PIC18Fxxxx_DFP/1.2.26/xc8\\pic\\include/language_support.h" 1 3
# 2 "<built-in>" 2
# 1 "dashboard.c" 2
# 1 "./dashboard.h" 1



# 1 "./main.h" 1



typedef enum {
    dash_board,
    menu,
    view_log,
    clear_log,
    set_log,
    download_log
} state_t;
# 5 "./dashboard.h" 2

extern state_t state;
extern char time_str[9];
extern unsigned int gear_pos;
extern unsigned int speed;
extern char *gear_option[];

void dash_board_disp();
# 2 "dashboard.c" 2
# 1 "./clcd.h" 1
# 28 "./clcd.h"
void init_clcd(void);
void clcd_print(const unsigned char *data, unsigned char addr);
void clcd_putch(const unsigned char data, unsigned char addr);
void clcd_write(unsigned char bit_values, unsigned char control_bit);
void clcd_clear(void) ;
# 3 "dashboard.c" 2


extern char time_str[9];
extern unsigned int gear_pos;
extern unsigned int speed;
extern char *gear_option[];

void dash_board_disp()
{
    if (state != dash_board)
        return;

    clcd_print("TIME     GEAR SPD", (0x80 + (0)));


    clcd_print(time_str, (0xC0 + (0)));


    clcd_print(gear_option[gear_pos], (0xC0 + (9)));


    if (speed > 99)
        speed = 99;

    clcd_putch((speed / 10) + '0', (0xC0 + (14)));
    clcd_putch((speed % 10) + '0', (0xC0 + (15)));
}
