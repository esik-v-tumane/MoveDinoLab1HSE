#include "field.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int init_field(struct Field *field, int width, int height) {
    // Проверка размера (10..100)
    if (width < 10 || height < 10 || width > 100 || height > 100) {
        // Недопустимый размер — возврат 0
        return 0;
    }
    field->width = width;
    field->height = height;
    // Выделение памяти для строк
    field->tiles = (char**)calloc(height, sizeof(char*));
    field->colors = (char**)calloc(height, sizeof(char*));
    // Выделение памяти для каждого ряда
    for (int y = 0; y < height; ++y) {
        field->tiles[y] = (char*)calloc(width, sizeof(char));
        field->colors[y] = (char*)calloc(width, sizeof(char));
        // Заполнение значениями '_' и цвет = 0
        for (int x = 0; x < width; ++x) {
            field->tiles[y][x] = '_';
            field->colors[y][x] = 0;
        }
    }
    return 1;
}

void free_field(struct Field *field) {
    if (field->tiles != NULL) {
        for (int y = 0; y < field->height; ++y) {
            free(field->tiles[y]);
            free(field->colors[y]);
        }
        free(field->tiles);
        free(field->colors);
        field->tiles = NULL;
        field->colors = NULL;
    }
}

void print_field(const struct Field *field) {
    for (int y = 0; y < field->height; ++y) {
        for (int x = 0; x < field->width; ++x) {
            char obj = field->tiles[y][x];
            char color = field->colors[y][x];
            if (obj == '_' ) {
                if (color != 0) {
                    // Цвет без объекта
                    putchar(color);
                } else {
                    // Пустая клетка
                    putchar('_');
                }
            } else {
                // На клетке есть объект
                putchar(obj);
            }
        }
        putchar('\n');
    }
}

