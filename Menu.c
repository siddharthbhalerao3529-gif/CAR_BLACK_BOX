#include "Menu.h"
#include "clcd.h"
#include "mkp.h"

/* Global variables for menu control */
unsigned char key_menu = 0;
unsigned int pointer = 0;
unsigned int count = 0;  /* Menu selection index */

/* Menu options array - defined in main.c */
extern char *menu_option[];

void menu_opt_disp(void)
{
    if (state != menu)
    {
        count = 0;  /* Reset menu position when leaving menu */
        return;
    }

    key_menu = read_matrix_keypad(STATE_CHANGE);

    /* Menu navigation */
    if (key_menu == 1 && count > 0)
    {
        count--;
    }
    else if (key_menu == 2 && count < TOTAL_OPTIONS - 1)
    {
        count++;
    }
    else if (key_menu == 12)  /* Back to dashboard */
    {
        state = dash_board;
        count = 0;  /* Reset for next time */
        clcd_clear();
        return;
    }
    else if (key_menu == 11)  /* Select option */
    {
        clcd_clear();  /* Clear before state change */
        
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
        
        pointer = 0;  /* Reset pointer for new state */
        return;
    }

    clcd_clear();

    /* Display two menu options at a time */
    unsigned char top_index = (count == TOTAL_OPTIONS - 1) ? count - 1 : count;

    clcd_print(menu_option[top_index], LINE1(2));
    clcd_print(menu_option[top_index + 1], LINE2(2));

    /* Show selection arrow */
    if (count == top_index)
        clcd_print("->", LINE1(0));
    else
        clcd_print("->", LINE2(0));
}