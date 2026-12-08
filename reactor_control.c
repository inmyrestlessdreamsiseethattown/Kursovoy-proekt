/* Отключает предупреждения MSVC о стандартных функциях ввода-вывода */
#define _CRT_SECURE_NO_WARNINGS

#include <math.h>

#include "reactor_control.h"

/**
 * Проверяет, находится ли расход азота X в заданном допустимом диапазоне.
 * @param flow_rate расход азота, л/мин
 * @param params структура с параметрами контроля (включая x_min и x_max)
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
 * Вычисляет нормированный показатель Q по кусочной формуле варианта 33.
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
 * Преобразует код состояния процесса в текстовую строку.
 * @param process_state состояние процесса (ProcessState)
 * @return строка "ТРЕВОГА" или "НОРМА"
 */
const char* get_state_name(ProcessState process_state)
{
    if (process_state == STATE_ALARM)
    {
        return "ТРЕВОГА";
    }

    return "НОРМА";
}

/**
 * Преобразует код состояния программы в текстовую строку.
 * @param program_state состояние программы (ProgramState)
 * @return текстовое описание состояния программы
 */
const char* get_program_state_name(ProgramState program_state)
{
    if (program_state == PROG_INIT)
    {
        return "ИНИЦИАЛИЗАЦИЯ";
    }
    else if (program_state == PROG_RUN)
    {
        return "РАБОТА";
    }

    return "КОНЕЦ (ОСТАНОВ)";
}