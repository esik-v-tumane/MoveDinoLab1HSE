// Структура поля и функции для работы с ним
#ifndef FIELD_H
#define FIELD_H

struct Field {
    int width;
    int height;
    char **tiles;   // сетка объектов ('_', '#', '%', '^', '&', '@')
    char **colors;  // Цвета клеток (буквы 'a'-'z' или 0)
};

// Создаёт поле width x height, заполняет '_' (1 — ок, 0 — ошибка).
int init_field(struct Field *field, int width, int height);

// Освобождает память поля (tiles/colors).
void free_field(struct Field *field);

// Печатает поле в консоль (#, %, ^, &, @ и т.д.).
void print_field(const struct Field *field);

#endif


