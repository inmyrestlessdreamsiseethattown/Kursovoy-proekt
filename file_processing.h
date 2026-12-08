#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H

#include <stdio.h>
#include "reactor_control.h"

#define LINE_BUFFER_SIZE 256

#define STATUS_OK 0
#define ERROR_OPEN_INPUT -1
#define ERROR_OPEN_OUTPUT -2
#define ERROR_EMPTY_FILE -3
#define ERROR_NO_VALID_DATA -4

int open_streams(const char* input_filename,
    const char* output_filename,
    FILE** input_file,
    FILE** output_file,
    int* is_stdin);

ProcessState process_single_measurement(int line_number,
    double flow_rate,
    ControlParams params,
    FILE* output_file);

void print_summary(int valid_records,
    int alarm_records,
    const char* output_filename);

int process_data_file(const char* input_filename,
    const char* output_filename,
    ControlParams params);

#endif
