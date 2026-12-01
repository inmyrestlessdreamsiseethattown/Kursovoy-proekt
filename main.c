#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <math.h>
#include <locale.h>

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

#define BASE_Q0 50.0
#define ALLOWED_DEVIATION 7.0

#define STATE_NORMAL 0
#define STATE_ALARM 1

#define TEST_NORMAL_X 32.50
#define TEST_BOUNDARY_X 34.83
#define TEST_ALARM_X 14.00

int read_flow_input(double* flow_rate);
int is_valid_flow(double flow_rate);
double compute_indicator(double flow_rate);
int check_process_state(double indicator_value);
void print_check_result(double flow_rate);
void run_control_tests(void);

int main(void)
{
    double flow_rate;

    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");

    printf("Курсовой проект. Вариант 33 (Этап КТ2)\n");
    printf("Мониторинг реактора: расход азота\n");
    printf("Контроль: Q0 = %.2f, допустимое отклонение dQ = %.2f\n\n",
        BASE_Q0, ALLOWED_DEVIATION);

    run_control_tests();

    printf("\n--- Ручная проверка ---\n");
    printf("Введите расход азота X (%.0f..%.0f л/мин): ",
        FLOW_MIN, FLOW_MAX);

    if (!read_flow_input(&flow_rate))
    {
        fprintf(stderr, "Ошибка: необходимо ввести число.\n");
        return 1;
    }

    if (!is_valid_flow(flow_rate))
    {
        fprintf(stderr,
            "Ошибка: X = %.2f вне допустимого диапазона [%.0f..%.0f].\n",
            flow_rate, FLOW_MIN, FLOW_MAX);
        return 1;
    }

    print_check_result(flow_rate);

    return 0;
}

int read_flow_input(double* flow_rate)
{
    return scanf("%lf", flow_rate) == 1;
}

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

int check_process_state(double indicator_value)
{
    if (fabs(indicator_value - BASE_Q0) > ALLOWED_DEVIATION)
    {
        return STATE_ALARM;
    }

    return STATE_NORMAL;
}

void print_check_result(double flow_rate)
{
    double indicator_value;
    int process_state;

    indicator_value = compute_indicator(flow_rate);
    process_state = check_process_state(indicator_value);

    printf("X = %.2f л/мин | Q = %.2f | ", flow_rate, indicator_value);

    if (process_state == STATE_ALARM)
    {
        printf("Состояние: ТРЕВОГА (|Q - Q0| > %.2f)\n",
            ALLOWED_DEVIATION);
    }
    else
    {
        printf("Состояние: НОРМА\n");
    }
}

void run_control_tests(void)
{
    printf("--- Автоматическая проверка 3 случаев ---\n");
    print_check_result(TEST_NORMAL_X);
    print_check_result(TEST_BOUNDARY_X);
    print_check_result(TEST_ALARM_X);
}