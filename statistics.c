#include <stdio.h>

#include "statistics.h"

/**
 * Находит минимум, максимум и их индексы на интервале Q[16..27].
 * @param q_values массив накопленных значений показателя Q
 * @param count количество элементов в массиве q_values
 * @return структура StatsResult с результатами поиска
 */
StatsResult compute_statistics(const double* q_values, int count)
{
    StatsResult result = { 0, 0.0, -1, 0.0, -1 };
    int end_index;
    int i;

    if ((q_values == NULL) || (count <= STATS_START_INDEX))
    {
        return result;
    }

    end_index = (count - 1 < STATS_END_INDEX) ? (count - 1) : STATS_END_INDEX;

    result.found = 1;
    result.min_value = q_values[STATS_START_INDEX];
    result.min_index = STATS_START_INDEX;
    result.max_value = q_values[STATS_START_INDEX];
    result.max_index = STATS_START_INDEX;

    for (i = STATS_START_INDEX + 1; i <= end_index; i++)
    {
        if (q_values[i] < result.min_value)
        {
            result.min_value = q_values[i];
            result.min_index = i;
        }
        if (q_values[i] > result.max_value)
        {
            result.max_value = q_values[i];
            result.max_index = i;
        }
    }

    return result;
}

/**
 * Выводит результаты статистического анализа интервала Q[16..27] на экран.
 * @param result структура с вычисленной статистикой
 */
void print_statistics(StatsResult result)
{
    printf("\n--- Статистический анализ интервала Q[%d..%d] ---\n",
        STATS_START_INDEX, STATS_END_INDEX);

    if (!result.found)
    {
        printf("Недостаточно данных: требуется более %d корректных записей.\n",
            STATS_START_INDEX);
        return;
    }

    printf("Минимум:  Q[%d] = %.2f\n", result.min_index, result.min_value);
    printf("Максимум: Q[%d] = %.2f\n", result.max_index, result.max_value);
}