#include "common.h"
#include <stdio.h>
#include "file_processing.h"
#include "reactor_control.h"

/**
 * Открывает входной (файл или stdin) и выходной потоки с обработкой ошибок.
 * @param input_filename имя входного файла ("-" для чтения из stdin)
 * @param output_filename имя выходного файла
 * @return структура Streams с дескрипторами потоков и кодом статуса
 */
Streams open_streams(const char* input_filename, const char* output_filename)
{
    Streams streams = { NULL, NULL, 0, STATUS_OK };

    if ((input_filename[0] == '-') && (input_filename[1] == '\0'))
    {
        streams.in = stdin;
        streams.is_stdin = 1;
    }
    else
    {
        streams.in = fopen(input_filename, "r");
        if (streams.in == NULL)
        {
            fprintf(stderr,
                "Ошибка: не удалось открыть входной файл '%s'.\n",
                input_filename);
            streams.status = ERROR_OPEN_INPUT;
            return streams;
        }
    }

    streams.out = fopen(output_filename, "w");
    if (streams.out == NULL)
    {
        fprintf(stderr,
            "Ошибка: не удалось создать выходной файл '%s'.\n",
            output_filename);
        if (!streams.is_stdin)
        {
            fclose(streams.in);
            streams.in = NULL;
        }
        streams.status = ERROR_OPEN_OUTPUT;
        return streams;
    }

    return streams;
}

/**
 * Обрабатывает одно измерение: вычисляет Q, определяет состояние,
 * выводит результат на экран и записывает в выходной файл (если передан).
 * @param record_number номер записи в потоке (0 для ручного режима)
 * @param flow_rate расход азота X, л/мин
 * @param params параметры оперативного контроля
 * @param output_file открытый выходной файл или NULL для ручного режима
 * @return состояние процесса (STATE_NORMAL или STATE_ALARM)
 */
ProcessState process_single_measurement(int record_number,
    double flow_rate,
    ControlParams params,
    FILE* output_file)
{
    double indicator_value = compute_indicator(flow_rate);
    ProcessState process_state = check_process_state(indicator_value, params);
    int should_print = (record_number == 0) ||
        (!params.alarms_only) ||
        (process_state == STATE_ALARM);

    if (should_print)
    {
        if (record_number > 0)
        {
            printf("Запись %d | ", record_number);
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
            record_number,
            flow_rate,
            indicator_value,
            get_state_name(process_state));
    }

    return process_state;
}

/**
 * Выполняет потоковое чтение показаний из файла или stdin через fscanf,
 * расчёт Q, оперативный контроль и запись результатов в выходной файл.
 * @param input_filename имя входного файла ("-" для stdin)
 * @param settings текущие настройки программы и имя выходного файла
 * @return STATUS_OK при успехе или код ошибки (< 0)
 */
int process_data_file(const char* input_filename, Settings settings)
{
    Streams streams = open_streams(input_filename, settings.output_filename);
    double flow_rate;
    ProcessState process_state;
    int scan_result;
    int skip_char;
    int record_number = 0;
    int valid_records = 0;
    int alarm_records = 0;

    if (streams.status != STATUS_OK)
    {
        return streams.status;
    }

    if (streams.is_stdin)
    {
        printf("\n--- Потоковая обработка из stdin ---\n");
        printf("Вводите значения X по одному в строке (завершение: Ctrl+Z и Enter):\n");
    }
    else
    {
        printf("\n--- Потоковая обработка файла '%s' ---\n", input_filename);
    }

    printf("Параметры: Q0 = %.2f, dQ = %.2f, X в [%.1f..%.1f], режим: %s\n\n",
        settings.params.q0,
        settings.params.dq,
        settings.params.x_min,
        settings.params.x_max,
        settings.params.alarms_only ? "только тревоги" : "все записи");

    fprintf(streams.out,
        "Параметры контроля: Q0 = %.2f, dQ = %.2f\n",
        settings.params.q0, settings.params.dq);
    fprintf(streams.out, "Запись\tX\tQ\tСостояние\n");

    while ((scan_result = fscanf(streams.in, "%lf", &flow_rate)) != EOF)
    {
        record_number++;

        if (scan_result != 1)
        {
            fprintf(stderr,
                "Запись %d: ошибка чтения (некорректные данные).\n",
                record_number);
            while ((skip_char = fgetc(streams.in)) != '\n' &&
                skip_char != EOF)
            {
            }
            continue;
        }

        if (!is_valid_flow(flow_rate, settings.params))
        {
            fprintf(stderr,
                "Запись %d: ошибка, X = %.2f вне диапазона [%.1f..%.1f].\n",
                record_number,
                flow_rate,
                settings.params.x_min,
                settings.params.x_max);
            continue;
        }

        process_state = process_single_measurement(record_number,
            flow_rate,
            settings.params,
            streams.out);
        valid_records++;

        if (process_state == STATE_ALARM)
        {
            alarm_records++;
        }
    }

    if (!streams.is_stdin)
    {
        fclose(streams.in);
    }
    fclose(streams.out);

    if (record_number == 0)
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

    printf("\nОбработка завершена. Обработано записей: %d, тревог: %d.\n",
        valid_records, alarm_records);
    printf("Результаты записаны в файл '%s'.\n", settings.output_filename);

    return STATUS_OK;
}