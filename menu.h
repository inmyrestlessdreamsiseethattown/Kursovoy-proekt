#ifndef MENU_H
#define MENU_H

#include "reactor_control.h"

void clear_input_buffer(void);
int read_double(const char* prompt, double* out_value);
Settings create_default_settings(void);
void run_manual_mode(ControlParams params);
Settings configure_settings(Settings current_settings);

#endif