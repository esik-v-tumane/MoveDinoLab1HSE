// Объявления функций команд
#ifndef COMMANDS_H
#define COMMANDS_H

#include "field.h"
#include "dino.h"

// Разбор одной строки команды. 0 — ок, -1 — ошибка.
// Параметры filename/lineNum — для сообщений об ошибках.
int process_command_line(const char *line, struct Field *field, struct Dino *dino, const char *filename, int lineNum);

// Выполнение команд из файла (включая EXEC). 0 — ок, -1 — ошибка.
int execute_file(const char *filename, struct Field *field, struct Dino *dino);

#endif

