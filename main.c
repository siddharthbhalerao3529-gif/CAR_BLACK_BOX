/*
 name - siddharth bhalerao
 date - 4-12-25
 description- Black Box is a vehicle data recorder that continuously captures and stores critical 
 *            operational parameters (time, speed, gear) during operation. Our system logs events (
 *            gear changes, collisions) to EEPROM memory for power-off survival with circular storage of
 *            last 10 logs. It features dashboard display, time setting, log viewing via LCD, and UART download 
 *            capability. The system halts upon collision detection while preserving crash data for forensic analysis
 *            and accident investigation purposes.
 */
#include <xc.h>
#include <stdio.h>
#include <string.h>

#include "uart.h"
#include "clcd.h"
#include "i2c.h"
#include "ds1307.h"
#include "mkp.h"
#include "adc.h"
#include "eeprom.h"
#include "main.h"
#include "dashboard.h"
#include "Menu.h"
#include "view.h"

/* Global variable definitions */
state_t state = dash_board;
state_t prev_state = dash_board;

int hh = 0, mm = 0, ss = 0;
unsigned char clock_reg[3];
unsigned int gear_pos = 0;
unsigned int prev_gear = 0;
unsigned int speed = 0;
char time_str[9] = "00:00:00";

#define SPEED_SCALE 10.33f
#define MAX_LOGS 10
#define EEPROM_BASE 0x10
#define LOG_LENGTH 20

/* RAM storage - matches view.c */
char log_table[MAX_LOGS][LOG_LENGTH];
char log_entry[LOG_LENGTH];

char *gear_option[] = {"N", "R", "0", "1", "2", "3", "4", "5", "C"};
char *menu_option[] = {
    "VIEW_LOG       ",
    "SET_TIME       ",
    "CLEAR_LOG      ",
    "DOWNLOAD_LOG   "
};

void init_config(void)
{
    init_i2c();
    init_ds1307();
    init_clcd();
    init_uart();
    init_matrix_keypad();
    init_adc();
}

/* Read RTC registers and build time string */
static void get_time(void)
{
    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    hh = ((clock_reg[0] >> 4) & 0x03) * 10 + (clock_reg[0] & 0x0F);
    mm = ((clock_reg[1] >> 4) & 0x07) * 10 + (clock_reg[1] & 0x0F);
    ss = ((clock_reg[2] >> 4) & 0x07) * 10 + (clock_reg[2] & 0x0F);

    time_str[0] = '0' + ((clock_reg[0] >> 4) & 0x03);
    time_str[1] = '0' + (clock_reg[0] & 0x0F);
    time_str[2] = ':';
    time_str[3] = '0' + ((clock_reg[1] >> 4) & 0x0F);
    time_str[4] = '0' + (clock_reg[1] & 0x0F);
    time_str[5] = ':';
    time_str[6] = '0' + ((clock_reg[2] >> 4) & 0x0F);
    time_str[7] = '0' + (clock_reg[2] & 0x0F);
    time_str[8] = '\0';
}

void main(void)
{
    unsigned short adc_value = 0;
    unsigned char key = 0;

    init_config();

    /* Load saved logs from EEPROM into RAM */
    unsigned char eeprom_count = read_internal_eeprom(EEPROM_BASE);
    
    /* Validate EEPROM count */
    if (eeprom_count == 0xFF) 
        eeprom_count = 0;
    
    if (eeprom_count > MAX_LOGS)
    {
        eeprom_count = 0;  // Corrupted count, reset
        write_internal_eeprom(EEPROM_BASE, 0);
    }

    /* Load logs from EEPROM if count is valid */
    if (eeprom_count > 0)
    {
        for (unsigned char i = 0; i < eeprom_count; i++)
        {
            unsigned short addr = EEPROM_BASE + 1 + i * LOG_LENGTH;
            for (unsigned char b = 0; b < LOG_LENGTH; b++)
            {
                log_table[i][b] = (char)read_internal_eeprom(addr + b);
            }
            log_table[i][LOG_LENGTH - 1] = '\0';
        }
    }
    
    /* Clear any remaining entries */
    for (unsigned char i = eeprom_count; i < MAX_LOGS; i++)
        log_table[i][0] = '\0';

    while (1)
    {
        adc_value = read_adc(CHANNEL4);
        speed = (unsigned int)((float)adc_value / SPEED_SCALE);
        
        if (speed > 99)
            speed = 99;

        get_time();

        if (state == dash_board)
        {
            key = read_matrix_keypad(STATE_CHANGE);

            if (key == 1 && gear_pos < 7)
            {
                gear_pos++;
            }
            else if (key == 2 && gear_pos > 0)
            {
                gear_pos--;
            }
            else if (key == 3) /* Accident collision */
            {
                speed = 0;
                snprintf(log_entry, LOG_LENGTH, "%02d:%02d:%02d %02d %s", 
                         hh, mm, ss, speed, gear_option[8]);
                log_event(log_entry);

                clcd_clear();
                clcd_print("COLLISION FOUND!", LINE1(0));
                clcd_print("SYSTEM HALTED", LINE2(0));
                
                while(1);
            }
            else if (key == 11) /* Menu button */
            {
                state = menu;
            }
        }

        if (prev_state != state)
        {
            clcd_clear();
            prev_state = state;
        }

        switch (state)
        {
            case dash_board:
                dash_board_disp();
                break;

            case menu:
                menu_opt_disp();
                break;

            case view_log:
                view_log_disp();
                break;

            case clear_log:
                clear_log_disp();
                break;

            case set_log:
                set_log_disp();
                break;

            case download_log:
                download_log_disp();
                break;

            default:
                state = dash_board;
                break;
        }

        /* Log gear changes */
        if (prev_gear != gear_pos)
        {
            snprintf(log_entry, LOG_LENGTH, "%02d:%02d:%02d %02d %s", 
                     hh, mm, ss, speed, gear_option[gear_pos]);
            log_event(log_entry);
            prev_gear = gear_pos;
        }
    }
}