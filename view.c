#include <xc.h>
#include <stdio.h>
#include <string.h>
#include "view.h"
#include "mkp.h"
#include "eeprom.h"
#include "clcd.h"
#include "ds1307.h"
#include "Menu.h"
#include "uart.h"

/* Log table - matches main.c */
char log_table[MAX_LOGS][LOG_LENGTH];

/* Store a full text log in RAM and EEPROM */
void log_event(const char *log_entry)
{
    unsigned char count = read_internal_eeprom(EEPROM_BASE);
    if (count == 0xFF) count = 0;

    /* Shift logs down (keep newest at index 0) */
    int limit = (count < MAX_LOGS) ? count : (MAX_LOGS - 1);
    for (int j = limit; j > 0; j--)
    {
        strncpy(log_table[j], log_table[j - 1], LOG_LENGTH);
    }

    /* Store new log */
    strncpy(log_table[0], log_entry, LOG_LENGTH - 1);
    log_table[0][LOG_LENGTH - 1] = '\0';

    if (count < MAX_LOGS) 
        count++;

    /* Save count in EEPROM */
    write_internal_eeprom(EEPROM_BASE, count);

    /* Save logs to EEPROM */
    for (unsigned char i = 0; i < count; i++)
    {
        unsigned short addr = EEPROM_BASE + 1 + (unsigned short)i * LOG_LENGTH;
        for (unsigned char b = 0; b < LOG_LENGTH; b++)
        {
            write_internal_eeprom(addr + b, (unsigned char)log_table[i][b]);
        }
    }
}

/* Print N characters on CLCD line */
static void clcd_printn(const char *str, unsigned char line, unsigned char len)
{
    unsigned char i;
    for (i = 0; i < len && str[i] != '\0'; i++)
        clcd_putch(str[i], line * 0x40 + i);
}

/* View logs on CLCD */
void view_log_disp(void)
{
    static unsigned char index = 0;
    unsigned char view_key;
    unsigned char total_logs = 0;

    if (state != view_log)
        return;

    /* Count valid logs */
    for (int i = 0; i < MAX_LOGS; i++)
    {
        if (log_table[i][0] != '\0')
            total_logs++;
        else
            break;
    }

    view_key = read_matrix_keypad(STATE_CHANGE);

    if (view_key == 1 && total_logs > 0)        /* Previous log */
    {
        index = (index == 0) ? total_logs - 1 : index - 1;
    }
    else if (view_key == 2 && total_logs > 0)   /* Next log */
    {
        index = (index + 1) % total_logs;
    }
    else if (view_key == 12)                    /* Exit */
    {
        state = menu;
        index = 0;  // Reset for next time
        clcd_clear();
        return;
    }

    clcd_clear();

    if (total_logs == 0)
    {
        clcd_print("NO DATA FOUND", LINE1(0));
        return;
    }

    /* Display current log on line 1 */
    clcd_printn(log_table[index], 0, CLCD_LINE_CHARS);
    
    /* Display next log on line 2 if available */
    if (total_logs > 1)
    {
        unsigned char next_index = (index + 1) % total_logs;
        clcd_printn(log_table[next_index], 1, CLCD_LINE_CHARS);
    }
}

/* Clear all logs */
void clear_log_disp(void)
{
    if (state != clear_log)
        return;

    unsigned char count = read_internal_eeprom(EEPROM_BASE);

    if (count == 0 || count == 0xFF)
    {
        clcd_print("NO DATA FOUND", LINE1(0));
        clcd_print("TO CLEAR", LINE2(0));
        
        /* Wait for any key and return to menu */
        while(read_matrix_keypad(STATE_CHANGE) == 0);
        state = menu;
        clcd_clear();
        return;
    }

    /* Reset count in EEPROM */
    write_internal_eeprom(EEPROM_BASE, 0);

    /* Clear log storage in EEPROM */
    for (unsigned short i = 0; i < MAX_LOGS * LOG_LENGTH; i++)
        write_internal_eeprom(EEPROM_BASE + 1 + i, 0xFF);

    /* Clear RAM copy */
    for (int i = 0; i < MAX_LOGS; i++)
        log_table[i][0] = '\0';

    clcd_clear();
    clcd_print("LOGS CLEARED", LINE1(0));
    clcd_print("SUCCESSFULLY", LINE2(0));
    
    /* Wait 2 seconds then return to menu */
    __delay_ms(2000);
    state = menu;
    clcd_clear();
}

/* Set time function - simplified version */
void set_log_disp(void)
{
    static unsigned char edit_mode = 0;
    static unsigned char edit_pos = 0;
    static unsigned char temp_hh, temp_mm, temp_ss;
    unsigned char key;

    if (state != set_log)
    {
        edit_mode = 0;
        edit_pos = 0;
        return;
    }

    key = read_matrix_keypad(STATE_CHANGE);

    if (!edit_mode)
    {
        clcd_print("SET TIME MODE", LINE1(0));
        clcd_print("PRESS 11 TO EDIT", LINE2(0));
        
        if (key == 11)  /* Enter edit mode */
        {
            edit_mode = 1;
            edit_pos = 0;
            temp_hh = 12;  /* Default time */
            temp_mm = 0;
            temp_ss = 0;
        }
        else if (key == 12)  /* Exit */
        {
            state = menu;
            clcd_clear();
        }
    }
    else
    {
        /* Simple time setting with hour only */
        char time_buf[9];
        snprintf(time_buf, 9, "%02d:%02d:%02d", temp_hh, temp_mm, temp_ss);
        
        clcd_print("SET TIME:", LINE1(0));
        clcd_print(time_buf, LINE2(0));
        
        if (edit_pos == 0)
            clcd_putch('^', LINE2(0));  /* Highlight hour */
        else if (edit_pos == 1)
            clcd_putch('^', LINE2(3)); /* Highlight minute */
            
        if (key == 1)  /* Increase */
        {
            if (edit_pos == 0 && temp_hh < 23) temp_hh++;
            else if (edit_pos == 1 && temp_mm < 59) temp_mm++;
        }
        else if (key == 2)  /* Decrease */
        {
            if (edit_pos == 0 && temp_hh > 0) temp_hh--;
            else if (edit_pos == 1 && temp_mm > 0) temp_mm--;
        }
        else if (key == 11)  /* Next field or save */
        {
            edit_pos++;
            if (edit_pos > 1)  /* Save and exit */
            {
                /* Write to RTC */
                unsigned char hour_bcd = ((temp_hh / 10) << 4) | (temp_hh % 10);
                unsigned char min_bcd = ((temp_mm / 10) << 4) | (temp_mm % 10);
                unsigned char sec_bcd = ((temp_ss / 10) << 4) | (temp_ss % 10);
                
                write_ds1307(HOUR_ADDR, hour_bcd | 0x40);  /* 12-hour format */
                write_ds1307(MIN_ADDR, min_bcd);
                write_ds1307(SEC_ADDR, sec_bcd & 0x7F);  /* Clear CH bit to start */
                
                clcd_clear();
                clcd_print("TIME SET!", LINE1(0));
                __delay_ms(1000);
                state = menu;
                edit_mode = 0;
            }
        }
        else if (key == 12)  /* Cancel */
        {
            edit_mode = 0;
            state = menu;
            clcd_clear();
        }
    }
}

/* Download logs over UART */
void download_log_disp(void)
{
    unsigned char count = read_internal_eeprom(EEPROM_BASE);

    if (state != download_log)
        return;

    clcd_clear();
    clcd_print("DOWNLOADING...", LINE1(0));
    
    puts("\r\n=== DOWNLOAD LOG START ===\r\n");

    if (count == 0xFF || count == 0)
    {
        puts("No logs found\r\n");
    }
    else
    {
        for (unsigned char row = 0; row < count; row++)
        {
            char buffer[LOG_LENGTH];
            unsigned short addr = EEPROM_BASE + 1 + row * LOG_LENGTH;
            
            for (unsigned char b = 0; b < LOG_LENGTH; b++)
            {
                buffer[b] = (char)read_internal_eeprom(addr + b);
            }
            buffer[LOG_LENGTH - 1] = '\0';
            
            /* Print via UART */
            char uart_msg[50];
            sprintf(uart_msg, "Log %d: %s\r\n", row + 1, buffer);
            puts(uart_msg);
        }
    }
    
    puts("=== DOWNLOAD COMPLETE ===\r\n");
    
    clcd_print("DOWNLOAD DONE", LINE1(0));
    clcd_print("PRESS 12 TO EXIT", LINE2(0));
    
    /* Wait for exit key */
    while(read_matrix_keypad(STATE_CHANGE) != 12);
    
    state = menu;
    clcd_clear();
}