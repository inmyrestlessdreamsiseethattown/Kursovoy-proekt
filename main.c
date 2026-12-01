#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <locale.h>

#include "reactor_control.h"
#include "file_processing.h"
#include "statistics.h"

#define FILENAME_BUFFER_SIZE 128
#define DEFAULT_OUTPUT_FILE "results.txt"

#define MENU_FILE_MODE 1
#define MENU_MANUAL_MODE 2
#define MENU_SETTINGS 3
#define MENU_EXIT 4

void clear_input_buffer(void);
void run_manual_mode(double base_value, double allowed_deviation);
void configure_control_parameters(double* base_value,
    double* allowed_deviation);

int main(void)
{
    double base_value = DEFAULT_BASE_Q0;
    double allowed_deviation = DEFAULT_ALLOWED_DEVIATION;
    int menu_choice = 0;
    char input_filename[FILENAME_BUFFER_SIZE];

    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C");

    printf("[Состояние программы: ИНИЦИАЛИЗАЦИЯ]\n");
    printf("Курсовой проект. Вариант 33\n");
    printf("Мониторинг реактора: расход азота\n");

    while (menu_choice != MENU_EXIT)
    {
        printf("\n[Состояние программы: РАБОТА]\n");
        printf("%d. Обработка данных из файла\n", MENU_FILE_MODE);
        printf("%d. Ручной ввод одного значения X\n", MENU_MANUAL_MODE);
        printf("%d. Настройка параметров контроля "
            "(Q0 = %.2f, dQ = %.2f)\n",
            MENU_SETTINGS, base_value, allowed_deviation);
        printf("%d. Выход\n", MENU_EXIT);
        printf("Выберите пункт меню: ");

        if (scanf("%d", &menu_choice) != 1)
        {
            fprintf(stderr,
                "Ошибка: введите номер пункта меню (%d-%d).\n",
                MENU_FILE_MODE, MENU_EXIT);
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        if (menu_choice == MENU_FILE_MODE)
        {
            printf("Введите имя входного файла (например, data.txt): ");
            if (scanf("%127s", input_filename) == 1)
            {
                clear_input_buffer();
                process_data_file(input_filename,
                    DEFAULT_OUTPUT_FILE,
                    base_value,
                    allowed_deviation);
            }
            else
            {
                fprintf(stderr, "Ошибка ввода имени файла.\n");
                clear_input_buffer();
            }
        }
        else if (menu_choice == MENU_MANUAL_MODE)
        {
            run_manual_mode(base_value, allowed_deviation);
        }
        else if (menu_choice == MENU_SETTINGS)
        {
            configure_control_parameters(&base_value, &allowed_deviation);
        }
        else if (menu_choice != MENU_EXIT)
        {
            printf("Неизвестный пункт меню.\n");
        }
    }

    compute_statistics();
    printf("\n[Состояние программы: КОНЕЦ (ОСТАНОВ)]\n");

    return 0;
}

void clear_input_buffer(void)
{
    int input_char;

    while ((input_char = getchar()) != '\n' && input_char != EOF)
    {
    }
}

void run_manual_mode(double base_value, double allowed_deviation)
{
    double flow_rate;
    double indicator_value;
    int process_state;

    printf("\nВведите расход азота X (%.0f..%.0f л/мин): ",
        FLOW_MIN, FLOW_MAX);

    if (scanf("%lf", &flow_rate) != 1)
    {
        fprintf(stderr, "Ошибка: необходимо ввести число.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (!is_valid_flow(flow_rate))
    {
        fprintf(stderr,
            "Ошибка: X вне допустимого диапазона [%.0f..%.0f].\n",
            FLOW_MIN, FLOW_MAX);
        return;
    }

    indicator_value = compute_indicator(flow_rate);
    process_state = check_process_state(indicator_value,
        base_value,
        allowed_deviation);

    printf("X = %.2f л/мин\n", flow_rate);
    printf("Q = %.2f\n", indicator_value);
    printf("Состояние: %s\n", get_state_name(process_state));
}

void configure_control_parameters(double* base_value,
    double* allowed_deviation)
{
    double new_base;
    double new_deviation;

    printf("\nТекущие параметры: Q0 = %.2f, dQ = %.2f\n",
        *base_value, *allowed_deviation);
    printf("Введите новое базовое значение Q0: ");

    if (scanf("%lf", &new_base) != 1)
    {
        fprintf(stderr, "Ошибка: некорректное значение Q0.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("Введите новое допустимое отклонение (> 0): ");

    if ((scanf("%lf", &new_deviation) != 1) || (new_deviation <= 0.0))
    {
        fprintf(stderr,
            "Ошибка: отклонение должно быть положительным числом.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    *base_value = new_base;
    *allowed_deviation = new_deviation;

    printf("Параметры успешно обновлены.\n");
}