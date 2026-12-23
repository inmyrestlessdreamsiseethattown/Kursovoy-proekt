#ifndef REACTOR_CONTROL_H
#define REACTOR_CONTROL_H

#include "common.h"

#define FLOW_MIN_DEFAULT 5.0
#define FLOW_MAX_DEFAULT 70.0

#define FLOW_LOW_BOUND 20.0
#define FLOW_HIGH_BOUND 45.0
#define FLOW_CENTER 32.5

#define INDICATOR_LOW_OFFSET 10.0
#define INDICATOR_MID_OFFSET 50.0
#define INDICATOR_HIGH_OFFSET 60.0

#define INDICATOR_LOW_DIVISOR 6.0
#define INDICATOR_MID_FACTOR 3.0
#define INDICATOR_HIGH_FACTOR 2.0
#define SQRT_SHIFT 1.0

#define DEFAULT_BASE_Q0 50.0
#define DEFAULT_ALLOWED_DEVIATION 7.0

typedef enum
{
    STATE_NORMAL,
    STATE_ALARM
} ProcessState;

typedef enum
{
    PROG_INIT,
    PROG_RUN,
    PROG_STOP
} ProgramState;

typedef struct
{
    double q0;
    double dq;
    double x_min;
    double x_max;
    int alarms_only;
} ControlParams;

typedef struct
{
    ControlParams params;
    char output_filename[FILENAME_BUFFER_SIZE];
} Settings;

typedef struct
{
    double flow_rate;
    double indicator_value;
    ProcessState state;
} Measurement;

int is_valid_flow(double flow_rate, ControlParams params);
double compute_indicator(double flow_rate);
ProcessState check_process_state(double indicator_value, ControlParams params);
Measurement evaluate_measurement(double flow_rate, ControlParams params);
const char* get_state_name(ProcessState process_state);
const char* get_program_state_name(ProgramState program_state);

#endif