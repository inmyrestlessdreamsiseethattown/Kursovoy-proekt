#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>

#include "file_processing.h"
#include "reactor_control.h"
#include "statistics.h"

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
 * Выводит результат обработки одной записи из файла/потока на экран.
 * @param record_number порядковый номер записи во входном потоке
 * @param m структура с результатами расчёта измерения
 * @param params параметры оперативного контроля (включая фильтр alarms_only)
 */
void print_record_measurement(int record_number, Measurement m, ControlParams params)
{
    if (params.alarms_only && (m.state != STATE_ALARM))
    {
        return;
    }

    printf("Запись %d | ", record_number);
    print_manual_measurement(m, params);
}

/**
 * Выводит результат одного измерения в ручном режиме на экран.
 * @param m структура с результатами расчёта измерения
 * @param params параметры оперативного контроля
 */
void print_manual_measurement(Measurement m, ControlParams params)
{
    if (m.state == STATE_ALARM)
    {
        printf("X = %.2f | Q = %.2f | Состояние: %s (|Q - Q0| > %.2f)\n",
            m.flow_rate,
            m.indicator_value,
            get_state_name(m.state),
            params.dq);
    }
    else
    {
        printf("X = %.2f | Q = %.2f | Состояние: %s\n",
            m.flow_rate,
            m.indicator_value,
            get_state_name(m.state));
    }
}

/**
 * Записывает одно обработанное измерение в выходной файл отчёта.
 * @param output_file открытый выходной файл
 * @param record_number порядковый номер записи
 * @param m структура с результатами расчёта измерения
 */
void write_measurement(FILE* output_file, int record_number, Measurement m)
{
    fprintf(output_file,
        "%d\t%.2f\t%.2f\t%s\n",
        record_number,
        m.flow_rate,
        m.indicator_value,
        get_state_name(m.state));
}

/**
 * Выполняет потоковое чтение показаний из файла или stdin через fscanf,
 * расчёт Q, накопление данных, оперативный контроль, запись отчёта
 * и статистический анализ интервала Q[16..27].
 * @param input_filename имя входного файла ("-" для stdin)
 * @param settings текущие настройки программы и имя выходного файла
 * @return STATUS_OK при успехе или код ошибки (< 0)
 */
int process_data_file(const char* input_filename, Settings settings)
{
    Streams streams = open_streams(input_filename, settings.output_filename);
    double q_values[MAX_RECORDS];
    double flow_rate;
    Measurement measurement;
    StatsResult stats;
    int scan_result;
    int skip_char;
    int record_number = 0;
    int valid_records = 0;
    int alarm_records = 0;
    int stored_count;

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

        measurement = evaluate_measurement(flow_rate, settings.params);
        print_record_measurement(record_number, measurement, settings.params);
        write_measurement(streams.out, record_number, measurement);

        if (valid_records < MAX_RECORDS)
        {
            q_values[valid_records] = measurement.indicator_value;
        }
        valid_records++;

        if (measurement.state == STATE_ALARM)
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

    stored_count = (valid_records < MAX_RECORDS) ? valid_records : MAX_RECORDS;
    stats = compute_statistics(q_values, stored_count);
    print_statistics(stats);

    return STATUS_OK;
}