#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include "field.h"
#include "dino.h"
#include "commands.h"

int main(int argc, char *argv[]) {
    // Ожидаются два аргумента: вход и выход (+ опции)
    if (argc < 3) {
        printf("Использование: %s <input.txt> <output.txt> [options]\n", argv[0]);
        printf("Опции: interval N, no-display, no-save\n");
        return 1;
    }
    char *input_name = argv[1];
    char *output_name = argv[2];
    int interval_sec = 1;
    int no_display = 0;
    int no_save = 0;
    // Разбор опций
    for (int i = 3; i < argc; ++i) {
        if (strcmp(argv[i], "no-display") == 0) {
            no_display = 1;
        } else if (strcmp(argv[i], "no-save") == 0) {
            no_save = 1;
        } else if (strcmp(argv[i], "interval") == 0) {
            if (i + 1 < argc) {
                interval_sec = atoi(argv[i+1]);
                if (interval_sec < 0) interval_sec = 0;
                i++;
            } else {
                printf("Предупреждение: значение для interval не указано, используется по умолчанию 1 сек.\n");
            }
        } else {
            printf("Предупреждение: неизвестная опция \"%s\" игнорирована.\n", argv[i]);
        }
    }
    // Открытие входного файла
    FILE *input_file = fopen(input_name, "r");
    if (input_file == NULL) {
        perror("Ошибка открытия входного файла");
        return 1;
    }
    // Открытие выходного файла (если нужно сохранять)
    FILE *output_file = NULL;
    if (!no_save) {
        output_file = fopen(output_name, "w");
        if (output_file == NULL) {
            perror("Ошибка открытия выходного файла");
            fclose(input_file);
            return 1;
        }
    }
    struct Field field;
    field.tiles = NULL;
    field.colors = NULL;
    struct Dino dino;
    dino.x = -1;
    dino.y = -1;
    char line[1024];
    int line_no = 0;
    int error_flag = 0;
    // Читаю вход построчно и выполняю
    while (fgets(line, sizeof(line), input_file) != NULL) {
        line_no++;
        // Удаление перевода строки в конце
        size_t len = strlen(line);
        if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[len-1] = '\0';
            if (len > 1 && line[len-2] == '\r') {
                line[len-2] = '\0';
            }
        }
        char *p = line;
        // Пропуск ведущих пробелов
        while (*p != '\0' && (*p == ' ' || *p == '\t')) {
            p++;
        }
        if (*p == '\0') {
            // Пустая строка — мимо
            continue;
        }
        if (*p == '/' && *(p+1) == '/') {
            // Строка-комментарий — пропуск
            continue;
        }
        // Отступы в начале запрещены — ошибка
        if (p != line) {
            printf("Ошибка: недопустимы отступы в начале строки (строка %d)\n", line_no);
            error_flag = 1;
            break;
        }
        // Очистка экрана перед следующей командой (если показ включён)
        if (!no_display) {
            #ifdef _WIN32
            system("cls");
            #else
            system("clear");
            #endif
        }
        int result = process_command_line(p, &field, &dino, input_name, line_no);
        if (result == -1) {
            // Ошибка — прерывание выполнения
            error_flag = 1;
            break;
        }
        if (result == 1) {
            // Критическая ситуация (например, падение в яму) — остановка
            error_flag = 1;
            break;
        }
        // Показ поля (если не отключено)
        if (!no_display) {
            print_field(&field);
            // Пауза interval_sec сек
            if (interval_sec > 0) {
                #ifdef _WIN32
                Sleep(interval_sec * 1000);
                #else
                sleep(interval_sec);
                #endif
            }
        }
    }
    // Закрытие входного файла
    fclose(input_file);
    if (!error_flag) {
        // Если ошибок нет и сохранение не отключено
        if (!no_save && output_file != NULL) {
            // Сохранение финального поля в файл
            for (int y = 0; y < field.height; ++y) {
                for (int x = 0; x < field.width; ++x) {
                    char obj = field.tiles[y][x];
                    char color = field.colors[y][x];
                    if (obj == '_') {
                        // Если есть цвет — пишется буква, иначе '_'
                        fputc(color != 0 ? color : '_', output_file);
                    } else {
                        fputc(obj, output_file);
                    }
                }
                fputc('\n', output_file);
            }
        }
        printf("Программа успешно выполнена.\n");
    } else {
        printf("Выполнение программы прервано из-за ошибки.\n");
    }
    // Закрытие выходного файла
    if (!no_save && output_file != NULL) {
        fclose(output_file);
    }
    // Освобождение памяти поля
    if (field.tiles != NULL) {
        free_field(&field);
    }
    return 0;
}

