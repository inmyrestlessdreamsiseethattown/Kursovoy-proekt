#include <math.h>

#include "reactor_control.h"

/**
 * Проверяет, находится ли расход азота X в заданном допустимом диапазоне.
 * @param flow_rate расход азота, л/мин
 * @param params структура с параметрами контроля (x_min и x_max)
 * @return 1, если значение допустимо, иначе 0
 */
int is_valid_flow(double flow_rate, ControlParams params)
{
    if ((flow_rate < params.x_min) || (flow_rate > params.x_max))
    {
        return 0;
    }

    return 1;
}

/**
 * Вычисляет нормированный показатель Q по кусочной формуле.
 * @param flow_rate расход азота X, л/мин
 * @return вычисленное значение показателя Q
 */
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

/**
 * Выполняет оперативный контроль абсолютного отклонения |Q - Q0| > dQ.
 * @param indicator_value вычисленное значение показателя Q
 * @param params структура с параметрами контроля (q0 и dq)
 * @return состояние процесса (STATE_NORMAL или STATE_ALARM)
 */
ProcessState check_process_state(double indicator_value, ControlParams params)
{
    if (fabs(indicator_value - params.q0) > params.dq)
    {
        return STATE_ALARM;
    }

    return STATE_NORMAL;
}

/**
 * Выполняет чистый расчёт показателя Q и определяет состояние процесса (без вывода).
 * @param flow_rate расход азота X, л/мин
 * @param params параметры оперативного контроля
 * @return структура Measurement с X, Q и состоянием процесса
 */
Measurement evaluate_measurement(double flow_rate, ControlParams params)
{
    Measurement result;

    result.flow_rate = flow_rate;
    result.indicator_value = compute_indicator(flow_rate);
    result.state = check_process_state(result.indicator_value, params);

    return result;
}

/**
 * Преобразует код состояния процесса в текстовую строку.
 * @param process_state состояние процесса (ProcessState)
 * @return строка "ТРЕВОГА" или "НОРМА"
 */
const char* get_state_name(ProcessState process_state)
{
    switch (process_state)
    {
    case STATE_ALARM:
        return "ТРЕВОГА";
    case STATE_NORMAL:
    default:
        return "НОРМА";
    }
}

/**
 * Преобразует код состояния программы в текстовую строку.
 * @param program_state состояние программы (ProgramState)
 * @return текстовое описание состояния программы
 */
const char* get_program_state_name(ProgramState program_state)
{
    switch (program_state)
    {
    case PROG_INIT:
        return "ИНИЦИАЛИЗАЦИЯ";
    case PROG_RUN:
        return "РАБОТА";
    case PROG_STOP:
    default:
        return "КОНЕЦ (ОСТАНОВ)";
    }
}