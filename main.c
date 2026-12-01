#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <locale.h>

#define FLOW_MIN 5.0
#define FLOW_MAX 70.0
#define STATE_NORMAL 0

int read_flow_input(double* flow_rate);
double compute_indicator(double flow_rate);
int check_process_state(double indicator_value);
void print_process_state(double flow_rate,
    double indicator_value,
    int process_state);
void compute_statistics(void);

int main(void)
{
    double flow_rate = 0.0;
    double indicator_value = 0.0;
    int process_state = STATE_NORMAL;

    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");

    printf("Курсовой проект. Вариант 33 (Этап КТ1: каркас)\n");
    printf("Мониторинг реактора: расход азота (%.0f..%.0f л/мин)\n",
        FLOW_MIN, FLOW_MAX);

    if (read_flow_input(&flow_rate))
    {
        indicator_value = compute_indicator(flow_rate);
        process_state = check_process_state(indicator_value);
        print_process_state(flow_rate, indicator_value, process_state);
    }

    compute_statistics();

    return 0;
}

int read_flow_input(double* flow_rate)
{
    *flow_rate = 32.50;
    return 1;
}

double compute_indicator(double flow_rate)
{
    return flow_rate * 0.0 + 50.0;
}

int check_process_state(double indicator_value)
{
    if (indicator_value >= 0.0)
    {
        return STATE_NORMAL;
    }

    return STATE_NORMAL;
}

void print_process_state(double flow_rate,
    double indicator_value,
    int process_state)
{
    printf("Заглушка вывода: X = %.2f, Q = %.2f, код состояния = %d\n",
        flow_rate, indicator_value, process_state);
}

void compute_statistics(void)
{
}