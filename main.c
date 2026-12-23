#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <locale.h>

#include "reactor_control.h"
#include "file_processing.h"
#include "menu.h"

#define MENU_FILE_MODE 1
#define MENU_MANUAL_MODE 2
#define MENU_SETTINGS 3
#define MENU_EXIT 4

int main(void)
{
    Settings settings = create_default_settings();
    int menu_choice = 0;
    int status;
    char input_filename[FILENAME_BUFFER_SIZE];

    setlocale(LC_ALL, ".UTF8");
    setlocale(LC_NUMERIC, "C");

    printf("[Состояние программы: %s]\n",
        get_program_state_name(PROG_INIT));
    printf("Курсовой проект. Мониторинг реактора: расход азота\n");

    while (menu_choice != MENU_EXIT)
    {
        printf("\n[Состояние программы: %s]\n",
            get_program_state_name(PROG_RUN));
        printf("%d. Обработка данных из файла (или stdin)\n", MENU_FILE_MODE);
        printf("%d. Ручной ввод одного значения X\n", MENU_MANUAL_MODE);
        printf("%d. Настройки (Q0=%.2f, dQ=%.2f, X=[%.1f..%.1f], вывод=%s, файл=%s)\n",
            MENU_SETTINGS,
            settings.params.q0,
            settings.params.dq,
            settings.params.x_min,
            settings.params.x_max,
            settings.params.alarms_only ? "тревоги" : "все",
            settings.output_filename);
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
            printf("Введите имя файла (например, data.txt) или '-' для stdin: ");
            if (scanf("%127s", input_filename) == 1)
            {
                clear_input_buffer();
                status = process_data_file(input_filename, settings);
                if (status != STATUS_OK)
                {
                    fprintf(stderr,
                        "Обработка завершилась с кодом %d.\n",
                        status);
                }
            }
            else
            {
                fprintf(stderr, "Ошибка ввода имени файла.\n");
                clear_input_buffer();
            }
        }
        else if (menu_choice == MENU_MANUAL_MODE)
        {
            run_manual_mode(settings.params);
        }
        else if (menu_choice == MENU_SETTINGS)
        {
            settings = configure_settings(settings);
        }
        else if (menu_choice != MENU_EXIT)
        {
            fprintf(stderr, "Ошибка: неизвестный пункт меню.\n");
        }
    }

    printf("\n[Состояние программы: %s]\n",
        get_program_state_name(PROG_STOP));

    return 0;
}