#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H

#include "reactor_control.h"

#define LINE_BUFFER_SIZE 256

#define STATUS_OK 0
#define ERROR_OPEN_INPUT -1
#define ERROR_OPEN_OUTPUT -2
#define ERROR_EMPTY_FILE -3

int process_data_file(const char* input_filename,
    const char* output_filename,
    ControlParams params);

#endif
