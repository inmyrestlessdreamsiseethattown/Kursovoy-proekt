#define _CRT_SECURE_NO_WARNINGS

#include <math.h>

#include "reactor_control.h"

int is_valid_flow(double flow_rate)
{
    if ((flow_rate < FLOW_MIN) || (flow_rate > FLOW_MAX))
    {
        return 0;
    }

    return 1;
}

double compute_indicator(double flow_rate)
{
    double difference;

    if (flow_rate < FLOW_LOW_BOUND)
    {
        difference = flow_rate - FLOW_LOW_BOUND;
        return (difference * difference) / INDICATOR_LOW_DIVISOR +
            INDICATOR_LOW_OFFSET;
    }
    else if (flow_rate <= FLOW_HIGH_BOUND)
    {
        return INDICATOR_MID_FACTOR * (flow_rate - FLOW_CENTER) +
            INDICATOR_MID_OFFSET;
    }
    else
    {
        return INDICATOR_HIGH_FACTOR *
            sqrt(flow_rate - FLOW_HIGH_BOUND + SQRT_SHIFT) +
            INDICATOR_HIGH_OFFSET;
    }
}

int check_process_state(double indicator_value,
    double base_value,
    double allowed_deviation)
{
    if (fabs(indicator_value - base_value) > allowed_deviation)
    {
        return STATE_ALARM;
    }

    return STATE_NORMAL;
}

const char* get_state_name(int process_state)
{
    if (process_state == STATE_ALARM)
    {
        return "ТРЕВОГА";
    }

    return "НОРМА";
}