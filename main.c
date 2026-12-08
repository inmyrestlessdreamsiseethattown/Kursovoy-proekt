/* Отключает предупреждения MSVC о стандартных функциях ввода-вывода */
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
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
void run_manual_mode(ControlParams params);
ControlParams configure_control_parameters(ControlParams current_params,
    char* output_filename,
    size_t buffer_size);

int main(void)
{
    ControlParams params = {
        DEFAULT_BASE_Q0,
        DEFAULT_ALLOWED_DEVIATION,
        FLOW_MIN_DEFAULT,
        FLOW_MAX_DEFAULT,
        0
    };
    int menu_choice = 0;
    char input_filename[FILENAME_BUFFER_SIZE];
    char output_filename[FILENAME_BUFFER_SIZE] = DEFAULT_OUTPUT_FILE;

    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

    printf("[Состояние программы: %s]\n", get_program_state_name(PROG_INIT));
    printf("Курсовой проект. Вариант 33\n");
    printf("Мониторинг реактора: расход азота\n");

    while (menu_choice != MENU_EXIT)
    {
        printf("\n[Состояние программы: %s]\n", get_program_state_name(PROG_RUN));
        printf("%d. Обработка данных из файла (или stdin)\n", MENU_FILE_MODE);
        printf("%d. Ручной ввод одного значения X\n", MENU_MANUAL_MODE);
        printf("%d. Настройки (Q0=%.2f, dQ=%.2f, X=[%.1f..%.1f], вывод=%s, файл=%s)\n",
            MENU_SETTINGS,
            params.q0,
            params.dq,
            params.x_min,
            params.x_max,
            params.alarms_only ? "тревоги" : "все",
            output_filename);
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
            printf("Введите имя файла (например, data.txt) или '-' / Enter для stdin: ");
            if (fgets(input_filename, sizeof(input_filename), stdin) != NULL)
            {
                input_filename[strcspn(input_filename, "\r\n")] = '\0';
                process_data_file(input_filename, output_filename, params);
            }
            else
            {
                fprintf(stderr, "Ошибка ввода имени файла.\n");
            }
        }
        else if (menu_choice == MENU_MANUAL_MODE)
        {
            run_manual_mode(params);
        }
        else if (menu_choice == MENU_SETTINGS)
        {
            params = configure_control_parameters(params,
                output_filename,
                sizeof(output_filename));
        }
        else if (menu_choice != MENU_EXIT)
        {
            fprintf(stderr, "Ошибка: неизвестный пункт меню.\n");
        }
    }

    /* КТ4: compute_statistics (); */
    printf("\n[Состояние программы: %s]\n", get_program_state_name(PROG_STOP));

    return 0;
}

/**
 * Очищает буфер стандартного ввода до символа новой строки.
 */
void clear_input_buffer(void)
{
    int input_char;

    while ((input_char = getchar()) != '\n' && input_char != EOF)
    {
    }
}

/**
 * Запрашивает одно значение X с клавиатуры и вызывает обработку измерения.
 * @param params текущие параметры оперативного контроля
 */
void run_manual_mode(ControlParams params)
{
    double flow_rate;

    printf("\nВведите расход азота X (%.1f..%.1f л/мин): ",
        params.x_min, params.x_max);

    if (scanf("%lf", &flow_rate) != 1)
    {
        fprintf(stderr, "Ошибка: необходимо ввести число.\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    if (!is_valid_flow(flow_rate, params))
    {
        fprintf(stderr,
            "Ошибка: X вне допустимого диапазона [%.1f..%.1f].\n",
            params.x_min, params.x_max);
        return;
    }

    process_single_measurement(0, flow_rate, params, NULL);
}

/**
 * Позволяет пользователю настроить Q0, dQ, диапазон X, режим вывода и имя выходного файла.
 * @param current_params текущие параметры контроля
 * @param output_filename буфер с именем выходного файла
 * @param buffer_size размер буфера output_filename
 * @return обновлённая структура ControlParams
 */
ControlParams configure_control_parameters(ControlParams current_params,
    char* output_filename,
    size_t buffer_size)
{
    ControlParams updated = current_params;
    int sub_choice = 0;
    double val_a;
    double val_b;
    char new_name[FILENAME_BUFFER_SIZE];

    printf("\n--- Настройки ---\n");
    printf("1. Изменить Q0 и dQ\n");
    printf("2. Изменить допустимый диапазон X\n");
    printf("3. Переключить режим вывода (все записи / только тревоги)\n");
    printf("4. Изменить имя выходного файла\n");
    printf("5. Назад\n");
    printf("Выберите настройку: ");

    if (scanf("%d", &sub_choice) != 1)
    {
        fprintf(stderr, "Ошибка: введите номер настройки (1-5).\n");
        clear_input_buffer();
        return current_params;
    }
    clear_input_buffer();

    if (sub_choice == 1)
    {
        printf("Введите новое Q0: ");
        if (scanf("%lf", &val_a) != 1)
        {
            fprintf(stderr, "Ошибка: некорректное значение Q0.\n");
            clear_input_buffer();
            return current_params;
        }
        clear_input_buffer();

        printf("Введите новое dQ (> 0): ");
        if ((scanf("%lf", &val_b) != 1) || (val_b <= 0.0))
        {
            fprintf(stderr, "Ошибка: dQ должно быть больше 0.\n");
            clear_input_buffer();
            return current_params;
        }
        clear_input_buffer();

        updated.q0 = val_a;
        updated.dq = val_b;
        printf("Параметры Q0 и dQ обновлены.\n");
    }
    else if (sub_choice == 2)
    {
        printf("Введите минимальное X: ");
        if (scanf("%lf", &val_a) != 1)
        {
            fprintf(stderr, "Ошибка: некорректное значение.\n");
            clear_input_buffer();
            return current_params;
        }
        clear_input_buffer();

        printf("Введите максимальное X (> %.1f): ", val_a);
        if ((scanf("%lf", &val_b) != 1) || (val_b <= val_a))
        {
            fprintf(stderr, "Ошибка: максимум должен быть больше минимума.\n");
            clear_input_buffer();
            return current_params;
        }
        clear_input_buffer();

        updated.x_min = val_a;
        updated.x_max = val_b;
        printf("Диапазон X обновлён.\n");
    }
    else if (sub_choice == 3)
    {
        updated.alarms_only = !updated.alarms_only;
        printf("Режим вывода изменён на: %s.\n",
            updated.alarms_only ? "только тревоги" : "все записи");
    }
    else if (sub_choice == 4)
    {
        printf("Введите новое имя выходного файла: ");
        if (fgets(new_name, sizeof(new_name), stdin) != NULL)
        {
            new_name[strcspn(new_name, "\r\n")] = '\0';
            if ((new_name[0] != '\0') && (strlen(new_name) < buffer_size))
            {
                strcpy(output_filename, new_name);
                printf("Выходной файл изменён на '%s'.\n", output_filename);
            }
            else
            {
                fprintf(stderr, "Ошибка: некорректное имя файла.\n");
            }
        }
    }
    else if (sub_choice != 5)
    {
        fprintf(stderr, "Ошибка: неизвестный пункт настроек.\n");
    }

    return updated;
}