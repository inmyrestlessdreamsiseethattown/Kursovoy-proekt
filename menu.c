#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>

#include "menu.h"
#include "file_processing.h"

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
 * Выводит приглашение и считывает одно вещественное число с проверкой.
 * @param prompt текст приглашения для пользователя
 * @param out_value указатель для записи считанного числа
 * @return 1 при успешном вводе, 0 при ошибке
 */
int read_double(const char* prompt, double* out_value)
{
    printf("%s", prompt);
    if (scanf("%lf", out_value) != 1)
    {
        fprintf(stderr, "Ошибка: необходимо ввести число.\n");
        clear_input_buffer();
        return 0;
    }
    clear_input_buffer();

    return 1;
}

/**
 * Создаёт структуру настроек со значениями по умолчанию.
 * @return структура Settings по умолчанию
 */
Settings create_default_settings(void)
{
    Settings defaults = {
        {
            DEFAULT_BASE_Q0,
            DEFAULT_ALLOWED_DEVIATION,
            FLOW_MIN_DEFAULT,
            FLOW_MAX_DEFAULT,
            0
        },
        DEFAULT_OUTPUT_FILE
    };

    return defaults;
}

/**
 * Запрашивает одно значение X с клавиатуры, выполняет расчёт и выводит результат.
 * @param params текущие параметры оперативного контроля
 */
void run_manual_mode(ControlParams params)
{
    double flow_rate;
    Measurement measurement;

    printf("\nДопустимый диапазон X: %.1f..%.1f л/мин\n",
        params.x_min, params.x_max);

    if (!read_double("Введите расход азота X: ", &flow_rate))
    {
        return;
    }

    if (!is_valid_flow(flow_rate, params))
    {
        fprintf(stderr,
            "Ошибка: X вне допустимого диапазона [%.1f..%.1f].\n",
            params.x_min, params.x_max);
        return;
    }

    measurement = evaluate_measurement(flow_rate, params);
    print_manual_measurement(measurement, params);
}

/**
 * Позволяет пользователю настроить Q0, dQ, диапазон X, режим вывода,
 * имя выходного файла или сбросить настройки к значениям по умолчанию.
 * @param current_settings текущие настройки программы
 * @return обновлённая структура Settings
 */
Settings configure_settings(Settings current_settings)
{
    Settings updated = current_settings;
    int sub_choice = 0;
    double val_a;
    double val_b;

    printf("\n--- Настройки ---\n");
    printf("1. Изменить Q0 и dQ\n");
    printf("2. Изменить допустимый диапазон X\n");
    printf("3. Переключить режим вывода (все записи / только тревоги)\n");
    printf("4. Изменить имя выходного файла\n");
    printf("5. Сбросить настройки к значениям по умолчанию\n");
    printf("6. Назад\n");
    printf("Выберите настройку: ");

    if (scanf("%d", &sub_choice) != 1)
    {
        fprintf(stderr, "Ошибка: введите номер настройки (1-6).\n");
        clear_input_buffer();
        return current_settings;
    }
    clear_input_buffer();

    if (sub_choice == 1)
    {
        if (!read_double("Введите новое Q0: ", &val_a))
        {
            return current_settings;
        }
        if (!read_double("Введите новое dQ (> 0): ", &val_b) ||
            (val_b <= 0.0))
        {
            fprintf(stderr, "Ошибка: dQ должно быть больше 0.\n");
            return current_settings;
        }
        updated.params.q0 = val_a;
        updated.params.dq = val_b;
        printf("Параметры Q0 и dQ обновлены.\n");
    }
    else if (sub_choice == 2)
    {
        if (!read_double("Введите минимальное X: ", &val_a))
        {
            return current_settings;
        }
        if (!read_double("Введите максимальное X: ", &val_b) ||
            (val_b <= val_a))
        {
            fprintf(stderr, "Ошибка: максимум должен быть больше минимума.\n");
            return current_settings;
        }
        updated.params.x_min = val_a;
        updated.params.x_max = val_b;
        printf("Диапазон X обновлён.\n");
    }
    else if (sub_choice == 3)
    {
        updated.params.alarms_only = !updated.params.alarms_only;
        printf("Режим вывода изменён на: %s.\n",
            updated.params.alarms_only ? "только тревоги" : "все записи");
    }
    else if (sub_choice == 4)
    {
        printf("Введите новое имя выходного файла (без пробелов): ");
        if (scanf("%127s", updated.output_filename) == 1)
        {
            clear_input_buffer();
            printf("Выходной файл изменён на '%s'.\n", updated.output_filename);
        }
        else
        {
            fprintf(stderr, "Ошибка ввода имени файла.\n");
            clear_input_buffer();
            return current_settings;
        }
    }
    else if (sub_choice == 5)
    {
        updated = create_default_settings();
        printf("Настройки сброшены к значениям по умолчанию.\n");
    }
    else if (sub_choice != 6)
    {
        fprintf(stderr, "Ошибка: неизвестный пункт настроек.\n");
    }

    return updated;
}