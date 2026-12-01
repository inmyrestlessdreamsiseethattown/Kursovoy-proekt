#ifndef REACTOR_CONTROL_H
#define REACTOR_CONTROL_H

#define FLOW_MIN 5.0
#define FLOW_MAX 70.0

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

#define STATE_NORMAL 0
#define STATE_ALARM 1

int is_valid_flow(double flow_rate);
double compute_indicator(double flow_rate);
int check_process_state(double indicator_value,
    double base_value,
    double allowed_deviation);
const char* get_state_name(int process_state);

#endif
