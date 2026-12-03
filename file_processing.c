/* Отключает предупреждения MSVC о стандартных функциях ввода-вывода */
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>

#include "file_processing.h"
#include "reactor_control.h"

/**
 * Выполняет потоковое чтение показаний из файла или stdin, расчёт Q,
 * оперативный контроль и запись результатов в выходной файл.
 * @param input_filename имя входного файла ("-" или пустая строка для чтения из stdin)
 * @param output_filename имя выходного файла для записи отчёта
 * @param params параметры оперативного контроля (q0 и dq)
 * @return STATUS_OK при успехе или код ошибки (< 0)
 */
int process_data_file(const char* input_filename,
    const char* output_filename,
    ControlParams params)
{
    FILE* input_file;
    FILE* output_file;
    int is_stdin = 0;
    char line_buffer[LINE_BUFFER_SIZE];
    double flow_rate;
    double indicator_value;
    ProcessState process_state;
    int line_number = 0;
    int valid_records = 0;
    int alarm_records = 0;
    char extra_symbol;

    if ((input_filename[0] == '\0') || (strcmp(input_filename, "-") == 0))
    {
        input_file = stdin;
        is_stdin = 1;
    }
    else
    {
        input_file = fopen(input_filename, "r");
        if (input_file == NULL)
        {
            fprintf(stderr,
                "Ошибка: не удалось открыть входной файл '%s'.\n",
                input_filename);
            return ERROR_OPEN_INPUT;
        }
    }

    output_file = fopen(output_filename, "w");
    if (output_file == NULL)
    {
        fprintf(stderr,
            "Ошибка: не удалось создать выходной файл '%s'.\n",
            output_filename);
        if (!is_stdin)
        {
            fclose(input_file);
        }
        return ERROR_OPEN_OUTPUT;
    }

    if (is_stdin)
    {
        printf("\n--- Потоковая обработка из stdin ---\n");
        printf("Вводите значения X по одному в строке (для завершения: Ctrl+Z и Enter):\n");
    }
    else
    {
        printf("\n--- Потоковая обработка файла '%s' ---\n", input_filename);
    }

    printf("Параметры контроля: Q0 = %.2f, dQ = %.2f\n\n",
        params.q0, params.dq);

    fprintf(output_file,
        "Параметры контроля: Q0 = %.2f, dQ = %.2f\n",
        params.q0, params.dq);
    fprintf(output_file, "Строка\tX\tQ\tСостояние\n");

    while (fgets(line_buffer, sizeof(line_buffer), input_file) != NULL)
    {
        line_number++;

        if ((line_buffer[0] == '\n') ||
            (line_buffer[0] == '\r') ||
            (line_buffer[0] == '\0'))
        {
            continue;
        }

        if (sscanf(line_buffer, "%lf %c", &flow_rate, &extra_symbol) != 1)
        {
            fprintf(stderr,
                "Строка %d: ошибка чтения (некорректная запись).\n",
                line_number);
            continue;
        }

        if (!is_valid_flow(flow_rate))
        {
            fprintf(stderr,
                "Строка %d: ошибка, X = %.2f вне диапазона [%.0f..%.0f].\n",
                line_number, flow_rate, FLOW_MIN, FLOW_MAX);
            continue;
        }

        indicator_value = compute_indicator(flow_rate);
        process_state = check_process_state(indicator_value, params);
        valid_records++;

        if (process_state == STATE_ALARM)
        {
            alarm_records++;
            printf("Строка %d | X = %.2f | Q = %.2f | "
                "Состояние: %s (|Q - Q0| > %.2f)\n",
                line_number,
                flow_rate,
                indicator_value,
                get_state_name(process_state),
                params.dq);
        }
        else
        {
            printf("Строка %d | X = %.2f | Q = %.2f | Состояние: %s\n",
                line_number,
                flow_rate,
                indicator_value,
                get_state_name(process_state));
        }

        fprintf(output_file,
            "%d\t%.2f\t%.2f\t%s\n",
            line_number,
            flow_rate,
            indicator_value,
            get_state_name(process_state));
    }

    if (is_stdin)
    {
        clearerr(stdin);
    }

    if (line_number == 0)
    {
        fprintf(stderr, "Ошибка: входной поток пуст.\n");
        if (!is_stdin)
        {
            fclose(input_file);
        }
        fclose(output_file);
        return ERROR_EMPTY_FILE;
    }

    if (!is_stdin)
    {
        fclose(input_file);
    }
    fclose(output_file);

    printf("\nОбработка завершена. Обработано записей: %d, тревог: %d.\n",
        valid_records, alarm_records);
    printf("Результаты записаны в файл '%s'.\n", output_filename);

    return STATUS_OK;
}