#ifndef VIEW_H
#define VIEW_H

#include "main.h"

#define MAX_LOGS 10
#define LOG_LENGTH 20
#define CLCD_LINE_CHARS 16
#define EEPROM_BASE 0x00

extern state_t state;  // Add this line
extern char log_table[MAX_LOGS][LOG_LENGTH];

void log_event(const char *log_entry);
void view_log_disp(void);
void clear_log_disp(void);
void set_log_disp(void);
void download_log_disp(void);

#endif