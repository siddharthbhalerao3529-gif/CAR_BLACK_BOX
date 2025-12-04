# 1 "Menu.c"
# 1 "<built-in>" 1
# 1 "<built-in>" 3
# 285 "<built-in>" 3
# 1 "<command line>" 1
# 1 "<built-in>" 2
# 1 "C:/Program Files (x86)/Microchip/MPLABX/v5.35/packs/Microchip/PIC18Fxxxx_DFP/1.2.26/xc8\\pic\\include/language_support.h" 1 3
# 2 "<built-in>" 2
# 1 "Menu.c" 2
# 1 "./Menu.h" 1



# 1 "./main.h" 1



typedef enum {
    dash_board,
    menu,
    view_log,
    clear_log,
    set_log,
    download_log
} state_t;
# 5 "./Menu.h" 2



extern state_t state;
extern char *menu_option[];
extern unsigned char key_menu;
extern unsigned int pointer;
extern unsigned int count;

void menu_opt_disp();
# 2 "Menu.c" 2
# 1 "./clcd.h" 1
# 28 "./clcd.h"
void init_clcd(void);
void clcd_print(const unsigned char *data, unsigned char addr);
void clcd_putch(const unsigned char data, unsigned char addr);
void clcd_write(unsigned char bit_values, unsigned char control_bit);
void clcd_clear(void) ;
# 3 "Menu.c" 2
# 1 "./mkp.h" 1
# 17 "./mkp.h"
void init_matrix_keypad(void);
unsigned char read_matrix_keypad(unsigned char);
# 4 "Menu.c" 2


unsigned char key_menu = 0;
unsigned int pointer = 0;
unsigned int count = 0;


extern char *menu_option[];

void menu_opt_disp(void)
{
    if (state != menu)
    {
        count = 0;
        return;
    }

    key_menu = read_matrix_keypad(1);


    if (key_menu == 1 && count > 0)
    {
        count--;
    }
    else if (key_menu == 2 && count < 4 - 1)
    {
        count++;
    }
    else if (key_menu == 12)
    {
        state = dash_board;
        count = 0;
        clcd_clear();
        return;
    }
    else if (key_menu == 11)
    {
        clcd_clear();

        switch (count)
        {
            case 0:
                state = view_log;
                break;
            case 1:
                state = set_log;
                break;
            case 2:
                state = clear_log;
                break;
            case 3:
                state = download_log;
                break;
        }

        pointer = 0;
        return;
    }

    clcd_clear();


    unsigned char top_index = (count == 4 - 1) ? count - 1 : count;

    clcd_print(menu_option[top_index], (0x80 + (2)));
    clcd_print(menu_option[top_index + 1], (0xC0 + (2)));


    if (count == top_index)
        clcd_print("->", (0x80 + (0)));
    else
        clcd_print("->", (0xC0 + (0)));
}
