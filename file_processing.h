#ifndef FILE_PROCESSING_H
#define FILE_PROCESSING_H
#include <stdio.h>
#include "reactor_control.h"
#define STATUS_OK 0
#define ERROR_OPEN_INPUT -1
#define ERROR_OPEN_OUTPUT -2
#define ERROR_EMPTY_FILE -3
#define ERROR_NO_VALID_DATA -4

typedef struct
{
    FILE* in;
    FILE* out;
    int is_stdin;
    int status;
} Streams;

Streams open_streams(const char* input_filename, const char* output_filename);

ProcessState process_single_measurement(int record_number,
    double flow_rate,
    ControlParams params,
    FILE* output_file);

int process_data_file(const char* input_filename, Settings settings);

#endif
