/* Отключает предупреждения MSVC о стандартных функциях ввода-вывода */
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>

#include "file_processing.h"
#include "reactor_control.h"

/**
 * Открывает входной (файл или stdin) и выходной потоки с обработкой ошибок.
 * @param input_filename имя входного файла ("-" или пустая строка для stdin)
 * @param output_filename имя выходного файла
 * @param input_file указатель для сохранения дескриптора входного потока
 * @param output_file указатель для сохранения дескриптора выходного файла
 * @param is_stdin флаг: 1, если используется stdin, иначе 0
 * @return STATUS_OK при успехе или код ошибки (< 0)
 */
int open_streams(const char* input_filename,
    const char* output_filename,
    FILE** input_file,
    FILE** output_file,
    int* is_stdin)
{
    *is_stdin = 0;

    if ((input_filename[0] == '\0') || (strcmp(input_filename, "-") == 0))
    {
        *input_file = stdin;
        *is_stdin = 1;
    }
    else
    {
        *input_file = fopen(input_filename, "r");
        if (*input_file == NULL)
        {
            fprintf(stderr,
                "Ошибка: не удалось открыть входной файл '%s'.\n",
                input_filename);
            return ERROR_OPEN_INPUT;
        }
    }

    *output_file = fopen(output_filename, "w");
    if (*output_file == NULL)
    {
        fprintf(stderr,
            "Ошибка: не удалось создать выходной файл '%s'.\n",
            output_filename);
        if (!(*is_stdin))
        {
            fclose(*input_file);
        }
        return ERROR_OPEN_OUTPUT;
    }

    return STATUS_OK;
}

/**
 * Обрабатывает одно измерение: вычисляет Q, определяет состояние,
 * выводит результат на экран и записывает в выходной файл (если передан).
 * @param line_number номер строки в файле (0 для ручного режима)
 * @param flow_rate расход азота X, л/мин
 * @param params параметры оперативного контроля
 * @param output_file открытый выходной файл или NULL для ручного режима
 * @return состояние процесса (STATE_NORMAL или STATE_ALARM)
 */
ProcessState process_single_measurement(int line_number,
    double flow_rate,
    ControlParams params,
    FILE* output_file)
{
    double indicator_value = compute_indicator(flow_rate);
    ProcessState process_state = check_process_state(indicator_value, params);
    int should_print = (line_number == 0) ||
        (!params.alarms_only) ||
        (process_state == STATE_ALARM);

    if (should_print)
    {
        if (line_number > 0)
        {
            printf("Строка %d | ", line_number);
        }

        if (process_state == STATE_ALARM)
        {
            printf("X = %.2f | Q = %.2f | Состояние: %s (|Q - Q0| > %.2f)\n",
                flow_rate,
                indicator_value,
                get_state_name(process_state),
                params.dq);
        }
        else
        {
            printf("X = %.2f | Q = %.2f | Состояние: %s\n",
                flow_rate,
                indicator_value,
                get_state_name(process_state));
        }
    }

    if (output_file != NULL)
    {
        fprintf(output_file,
            "%d\t%.2f\t%.2f\t%s\n",
            line_number,
            flow_rate,
            indicator_value,
            get_state_name(process_state));
    }

    return process_state;
}

/**
 * Выводит итоговую сводку по результатам потоковой обработки.
 * @param valid_records количество корректно обработанных записей
 * @param alarm_records количество зафиксированных тревог
 * @param output_filename имя файла, в который сохранены результаты
 */
void print_summary(int valid_records,
    int alarm_records,
    const char* output_filename)
{
    printf("\nОбработка завершена. Обработано записей: %d, тревог: %d.\n",
        valid_records, alarm_records);
    printf("Результаты записаны в файл '%s'.\n", output_filename);
}

/**
 * Выполняет потоковое чтение показаний из файла или stdin, расчёт Q,
 * оперативный контроль и запись результатов в выходной файл.
 * @param input_filename имя входного файла ("-" или пустая строка для stdin)
 * @param output_filename имя выходного файла для записи отчёта
 * @param params параметры оперативного контроля
 * @return STATUS_OK при успехе или код ошибки (< 0)
 */
int process_data_file(const char* input_filename,
    const char* output_filename,
    ControlParams params)
{
    FILE* input_file = NULL;
    FILE* output_file = NULL;
    int is_stdin = 0;
    int open_status;
    char line_buffer[LINE_BUFFER_SIZE];
    double flow_rate;
    ProcessState process_state;
    int line_number = 0;
    int valid_records = 0;
    int alarm_records = 0;
    char extra_symbol;

    open_status = open_streams(input_filename,
        output_filename,
        &input_file,
        &output_file,
        &is_stdin);
    if (open_status != STATUS_OK)
    {
        return open_status;
    }

    if (is_stdin)
    {
        printf("\n--- Потоковая обработка из stdin ---\n");
        printf("Вводите значения X по одному в строке (завершение: Ctrl+Z и Enter):\n");
    }
    else
    {
        printf("\n--- Потоковая обработка файла '%s' ---\n", input_filename);
    }

    printf("Параметры: Q0 = %.2f, dQ = %.2f, X в [%.1f..%.1f], режим: %s\n\n",
        params.q0,
        params.dq,
        params.x_min,
        params.x_max,
        params.alarms_only ? "только тревоги" : "все записи");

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

        if (!is_valid_flow(flow_rate, params))
        {
            fprintf(stderr,
                "Строка %d: ошибка, X = %.2f вне диапазона [%.1f..%.1f].\n",
                line_number, flow_rate, params.x_min, params.x_max);
            continue;
        }

        process_state = process_single_measurement(line_number,
            flow_rate,
            params,
            output_file);
        valid_records++;

        if (process_state == STATE_ALARM)
        {
            alarm_records++;
        }
    }

    if (!is_stdin)
    {
        fclose(input_file);
    }
    fclose(output_file);

    if (line_number == 0)
    {
        fprintf(stderr, "Ошибка: входной поток пуст.\n");
        return ERROR_EMPTY_FILE;
    }

    if (valid_records == 0)
    {
        fprintf(stderr,
            "Предупреждение: во входном потоке нет ни одной корректной записи.\n");
        return ERROR_NO_VALID_DATA;
    }

    print_summary(valid_records, alarm_records, output_filename);

    return STATUS_OK;
}