#include "commands.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// История состояний для команды UNDO
static struct Field *state_fields[10000];
static struct Dino state_dinos[10000];
static int state_count = 0;
static int state_index = -1;

// Сохраняет копию поля и динозавра в историю
static int save_state(const struct Field *field, const struct Dino *dino) {
    // Создаётся снимок поля и добавляется в конец истории
    struct Field *copy = (struct Field*)malloc(sizeof(struct Field));
    copy->width = field->width;
    copy->height = field->height;
    // Память под копию
    copy->tiles = (char**)calloc(copy->height, sizeof(char*));
    copy->colors = (char**)calloc(copy->height, sizeof(char*));
    for (int y = 0; y < copy->height; ++y) {
        copy->tiles[y] = (char*)calloc(copy->width, sizeof(char));
        copy->colors[y] = (char*)calloc(copy->width, sizeof(char));
        // Копирование содержимого
        for (int x = 0; x < copy->width; ++x) {
            copy->tiles[y][x] = field->tiles[y][x];
            copy->colors[y][x] = field->colors[y][x];
        }
    }
    // Сохранение поля в истории
    state_fields[state_count] = copy;
    // Сохранение координат динозавра
    state_dinos[state_count].x = dino->x;
    state_dinos[state_count].y = dino->y;
    // Обновление индексов истории
    state_index = state_count;
    state_count++;
    return 1;
}

// Возвращает сдвиг dx/dy по строке направления
static int dir_to_offset(const char *dir, int *dx, int *dy) {
    if (strcmp(dir, "UP") == 0) {
        *dx = 0;
        *dy = -1;
    } else if (strcmp(dir, "DOWN") == 0) {
        *dx = 0;
        *dy = 1;
    } else if (strcmp(dir, "LEFT") == 0) {
        *dx = -1;
        *dy = 0;
    } else if (strcmp(dir, "RIGHT") == 0) {
        *dx = 1;
        *dy = 0;
    } else {
        return 0; // Неизвестное направление
    }
    return 1;
}

int execute_file(const char *filename, struct Field *field, struct Dino *dino) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        printf("Ошибка: не удалось открыть файл \"%s\"\n", filename);
        return -1;
    }
    char line[1024];
    int line_no = 0;
    int first_is_size = 0; // Первая команда должна быть SIZE
    // Чтение файла построчно
    while (fgets(line, sizeof(line), f) != NULL) {
        line_no++;
        // Удаление символа перевода строки, если он есть
        size_t len = strlen(line);
        if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[len-1] = '\0';
            // Если строка заканчивается на \r\n, также удаляется \r
            if (len > 1 && line[len-2] == '\r') {
                line[len-2] = '\0';
            }
        }
        // Обработка строки: пропуск комментариев и пустых строк
        
        char *p = line;
        // Пропуск начальных пробелов (с учётом запрета отступов)
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            // Пустая строка — пропуск
            continue;
        }
        if (*p == '/' && *(p+1) == '/') {
            // Строка-комментарий — пропуск
            continue;
        }
        // Проверка наличия отступов в начале строки (в исходной line)
        if (p != line) {
            // Есть отступы в начале непустой строки
            printf("Ошибка: отступы в начале строки (файл %s, строка %d)\n", filename, line_no);
            fclose(f);
            return -1;
        }
        // Правило: первая команда должна быть SIZE
        if (!first_is_size) {
            char first_cmd[64];
            if (sscanf(p, "%63s", first_cmd) == 1) {
                if (strcmp(first_cmd, "SIZE") != 0) {
                    printf("Ошибка: первая команда не SIZE (файл %s, строка %d)\n", filename, line_no);
                    fclose(f);
                    return -1;
                }
                first_is_size = 1;
            }
        }
        // Теперь p указывает на первый символ команды
        int result = process_command_line(p, field, dino, filename, line_no);
        if (result == -1) {
            // Критическая ошибка — выполнение прекращается
            fclose(f);
            return -1;
        }
        // Если result == 1, произошёл выход (например, из-за падения в яму) — выполнение прекращается
        if (result == 1) {
            fclose(f);
            return -1;
        }
    }
    fclose(f);
    return 0;
}

int process_command_line(const char *line, struct Field *field, struct Dino *dino, const char *filename, int line_no) {
    char command[64];
    // Первое слово команды записывается в переменную command
    if (sscanf(line, "%63s", command) != 1) {
        return 0; // Пустая или некорректная строка
    }
    // Разбор команды по ключевому слову
    if (strcmp(command, "SIZE") == 0) {
        // Формат: SIZE width height
        int w, h;
        if (sscanf(line, "SIZE %d %d", &w, &h) != 2) {
            printf("Ошибка: некорректный формат команды SIZE (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Проверка, что это первая команда (поле ещё не создано)
        if (field->tiles != NULL) {
            printf("Ошибка: повторное создание поля (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Инициализация поля
        if (!init_field(field, w, h)) {
            printf("Ошибка: не удалось создать поле %dx%d (файл %s, строка %d)\n", w, h, filename, line_no);
            return -1;
        }
        // Динозавр пока не размещён
        dino->x = -1;
        dino->y = -1;
        // Сохранение состояния после создания поля
        save_state(field, dino);
    } else if (strcmp(command, "LOAD") == 0) {
        // Формат: LOAD filename.txt
        char fname[256];
        if (sscanf(line, "LOAD %255s", fname) != 1) {
            printf("Ошибка: некорректный формат команды LOAD (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Команда LOAD должна быть первой, поле не должно быть создано ранее
        if (field->tiles != NULL) {
            printf("Ошибка: команда LOAD не может использоваться после создания поля (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Открытие файла состояния
        FILE *f_load = fopen(fname, "r");
        if (f_load == NULL) {
            printf("Ошибка: не удалось открыть файл \"%s\" для загрузки (файл %s, строка %d)\n", fname, filename, line_no);
            return -1;
        }
        // Определение размеров поля по содержимому файла
        int load_w = -1;
        int load_h = 0;
        char buf[1024];
        while (fgets(buf, sizeof(buf), f_load) != NULL) {
            // Удаление перевода строки (CR/LF)
            size_t len = strlen(buf);
            if (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) {
                buf[len-1] = '\0';
                if (len > 1 && buf[len-2] == '\r') {
                    buf[len-2] = '\0';
                }
            }
            if (load_w == -1) {
                load_w = strlen(buf);
            }
            load_h++;
        }
        if (load_w <= 0 || load_h <= 0) {
            printf("Ошибка: файл \"%s\" пустой или некорректный (файл %s, строка %d)\n", fname, filename, line_no);
            fclose(f_load);
            return -1;
        }
        // Проверка ограничений на размер
        if (load_w < 10 || load_w > 100 || load_h < 10 || load_h > 100) {
            printf("Ошибка: недопустимый размер поля в файле \"%s\" (файл %s, строка %d)\n", fname, filename, line_no);
            fclose(f_load);
            return -1;
        }
        // Повторное чтение файла для загрузки поля
        fseek(f_load, 0, SEEK_SET);
        if (!init_field(field, load_w, load_h)) {
            printf("Ошибка: не удалось создать поле при загрузке (файл %s, строка %d)\n", filename, line_no);
            fclose(f_load);
            return -1;
        }
        dino->x = -1;
        dino->y = -1;
        int y = 0;
        while (fgets(buf, sizeof(buf), f_load) != NULL) {
            // Удаление перевода строки (CR/LF)
            size_t len = strlen(buf);
            if (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) {
                buf[len-1] = '\0';
                if (len > 1 && buf[len-2] == '\r') {
                    buf[len-2] = '\0';
                }
            }
            // Проверка длины строки
            if ((int)strlen(buf) != load_w) {
                printf("Ошибка: некорректная длина строки в файле \"%s\" (файл %s, строка %d)\n", fname, filename, line_no);
                fclose(f_load);
                return -1;
            }
            for (int x = 0; x < load_w; ++x) {
                char c = buf[x];
                if (c == '#') {
                    // Динозавр
                    field->tiles[y][x] = '#';
                    dino->x = x;
                    dino->y = y;
                } else if (c == '_' ) {
                    field->tiles[y][x] = '_';
                } else if (c == '%' || c == '^' || c == '&' || c == '@') {
                    // Яма, гора, дерево или камень
                    field->tiles[y][x] = c;
                } else if (islower((unsigned char)c)) {
                    // Строчная буква — окрашенная клетка без объекта
                    field->tiles[y][x] = '_';
                    field->colors[y][x] = c;
                } else {
                    // Незнакомый символ — пустая клетка
                    field->tiles[y][x] = '_';
                    field->colors[y][x] = 0;
                }
            }
            y++;
        }
        fclose(f_load);
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: в загруженном поле не указана стартовая позиция динозавра (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Сохранение состояния после загрузки поля
        save_state(field, dino);
    } else if (strcmp(command, "START") == 0) {
        // Формат: START x y
        int sx, sy;
        if (sscanf(line, "START %d %d", &sx, &sy) != 2) {
            printf("Ошибка: некорректный формат команды START (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (field->tiles == NULL) {
            printf("Ошибка: поле не создано (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Координаты должны быть внутри границ поля
        if (sx < 0 || sx >= field->width || sy < 0 || sy >= field->height) {
            printf("Ошибка: стартовая позиция вне границ поля (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x != -1 && dino->y != -1) {
            printf("Ошибка: повторная команда START (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Размещение динозавра
        init_dino(dino, sx, sy);
        field->tiles[sy][sx] = '#';
        // Сохранение состояния после размещения динозавра
        save_state(field, dino);
    } else if (strcmp(command, "MOVE") == 0) {
        // Формат: MOVE DIR
        char dir[16];
        if (sscanf(line, "MOVE %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды MOVE (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        // Новая позиция с учётом тороидального поля
        int new_x = (dino->x + dx + field->width) % field->width;
        int new_y = (dino->y + dy + field->height) % field->height;
        char target = field->tiles[new_y][new_x];
        if (target == '%') {
            // Шаг в яму — ошибка, выполнение прекращается
            printf("Ошибка: динозавр упал в яму (файл %s, строка %d)\n", filename, line_no);
            return 1; // Критическое завершение программы
        }
        if (target == '^' || target == '&' || target == '@') {
            // Препятствие (гора, дерево, камень) — движение невозможно
            printf("Предупреждение: путь заблокирован препятствием (файл %s, строка %d)\n", filename, line_no);
            return 0;
        }
        // Движение возможно: динозавр убирается со старой позиции
        field->tiles[dino->y][dino->x] = '_';
        // Цвет клетки не меняется (если был, сохранится в field->colors)
        // Перемещение динозавра на новую позицию
        dino->x = new_x;
        dino->y = new_y;
        field->tiles[new_y][new_x] = '#';
        // Сохранение нового состояния
        save_state(field, dino);
    } else if (strcmp(command, "JUMP") == 0) {
        // Формат: JUMP DIR N
        char dir[16];
        int n;
        if (sscanf(line, "JUMP %15s %d", dir, &n) != 2) {
            printf("Ошибка: некорректный формат команды JUMP (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int start_x = dino->x;
        int start_y = dino->y;
        int end_x = start_x;
        int end_y = start_y;
        int steps = n;
        int stopped = 0;
        for (int i = 1; i <= steps; ++i) {
            int mid_x = (start_x + dx * i + field->width) % field->width;
            int mid_y = (start_y + dy * i + field->height) % field->height;
            char cell = field->tiles[mid_y][mid_x];
            if (cell == '^' || cell == '&' || cell == '@') {
                // На пути встречено препятствие (гора, дерево, камень) — остановка перед ним
                stopped = 1;
                // Последняя допустимая позиция — предыдущая клетка
                end_x = (start_x + dx * (i-1) + field->width) % field->width;
                end_y = (start_y + dy * (i-1) + field->height) % field->height;
                printf("Предупреждение: прыжок прерван препятствием (файл %s, строка %d)\n", filename, line_no);
                break;
            }
            end_x = mid_x;
            end_y = mid_y;
        }
        // Если прыжок завершён (или прерван) и перемещения нет
        if (end_x == dino->x && end_y == dino->y) {
            // Перемещения нет (препятствие рядом или n=0)
            if (stopped) {
                // Прыжок прервался сразу (препятствие на первой клетке)
                return 0;
            }
            // n = 0 — перемещения нет
            return 0;
        }
        // Проверка конечной клетки
        char end_cell = field->tiles[end_y][end_x];
        if (end_cell == '%') {
            // Приземление в яму — ошибка, программа останавливается
            printf("Ошибка: динозавр приземлился в яму (файл %s, строка %d)\n", filename, line_no);
            return 1;
        }
        if (end_cell == '^' || end_cell == '&' || end_cell == '@') {
            // На конечной клетке препятствие — движение не выполняется
            printf("Предупреждение: место приземления занято препятствием (файл %s, строка %d)\n", filename, line_no);
            
            return 0;
        }
        // Перемещение динозавра на конечную позицию прыжка
        field->tiles[dino->y][dino->x] = '_';
        dino->x = end_x;
        dino->y = end_y;
        field->tiles[end_y][end_x] = '#';
        // Сохранение состояния после прыжка
        save_state(field, dino);
    } else if (strcmp(command, "PAINT") == 0) {
        // Формат: PAINT c
        char color;
        if (sscanf(line, "PAINT %c", &color) != 1) {
            printf("Ошибка: некорректный формат команды PAINT (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (color < 'a' || color > 'z') {
            printf("Ошибка: недопустимый цвет '%c' (файл %s, строка %d)\n", color, filename, line_no);
            return -1;
        }
        // Окраска клетки под динозавром
        field->colors[dino->y][dino->x] = color;
        // Объект динозавра остаётся, цвет хранится под ним
        // Состояние поля изменилось
        save_state(field, dino);
    } else if (strcmp(command, "DIG") == 0) {
        // Формат: DIG DIR
        char dir[16];
        if (sscanf(line, "DIG %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды DIG (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int tx = (dino->x + dx + field->width) % field->width;
        int ty = (dino->y + dy + field->height) % field->height;
        char cell = field->tiles[ty][tx];
        if (cell != '_') {
            // Клетка занята (есть объект)
            printf("Ошибка: нельзя выкопать яму на занятой клетке (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Создание ямы
        field->tiles[ty][tx] = '%';
        // Цвет клетки не меняется (если был, останется под ямой)
        save_state(field, dino);
    } else if (strcmp(command, "MOUND") == 0) {
        // Формат: MOUND DIR
        char dir[16];
        if (sscanf(line, "MOUND %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды MOUND (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int tx = (dino->x + dx + field->width) % field->width;
        int ty = (dino->y + dy + field->height) % field->height;
        char cell = field->tiles[ty][tx];
        if (cell == '%') {
            // Если в целевой клетке уже есть яма, она засыпается (становится пустой)
            field->tiles[ty][tx] = '_';
            // Цвет остаётся как был (если был)
        } else if (cell == '_') {
            // Пустая клетка — создаётся гора
            field->tiles[ty][tx] = '^';
        } else {
            // Клетка занята (не пусто и не яма) — насыпать гору нельзя
            printf("Ошибка: нельзя насыпать гору на занятую клетку (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        save_state(field, dino);
    } else if (strcmp(command, "GROW") == 0) {
        // Формат: GROW DIR
        char dir[16];
        if (sscanf(line, "GROW %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды GROW (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int tx = (dino->x + dx + field->width) % field->width;
        int ty = (dino->y + dy + field->height) % field->height;
        char cell = field->tiles[ty][tx];
        if (cell != '_') {
            printf("Ошибка: нельзя вырастить дерево на занятой клетке (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        field->tiles[ty][tx] = '&';
        save_state(field, dino);
    } else if (strcmp(command, "CUT") == 0) {
        // Формат: CUT DIR
        char dir[16];
        if (sscanf(line, "CUT %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды CUT (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int tx = (dino->x + dx + field->width) % field->width;
        int ty = (dino->y + dy + field->height) % field->height;
        if (field->tiles[ty][tx] != '&') {
            printf("Ошибка: на целевой клетке нет дерева (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Удаление дерева
        field->tiles[ty][tx] = '_';
        // Цвет остаётся как был (если клетка была окрашена)
        save_state(field, dino);
    } else if (strcmp(command, "MAKE") == 0) {
        // Формат: MAKE DIR
        char dir[16];
        if (sscanf(line, "MAKE %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды MAKE (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        int tx = (dino->x + dx + field->width) % field->width;
        int ty = (dino->y + dy + field->height) % field->height;
        if (field->tiles[ty][tx] != '_') {
            printf("Ошибка: нельзя создать камень на занятой клетке (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        field->tiles[ty][tx] = '@';
        save_state(field, dino);
    } else if (strcmp(command, "PUSH") == 0) {
        // Формат: PUSH DIR
        char dir[16];
        if (sscanf(line, "PUSH %15s", dir) != 1) {
            printf("Ошибка: некорректный формат команды PUSH (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        if (dino->x == -1 || dino->y == -1) {
            printf("Ошибка: динозавр не размещен (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        int dx=0, dy=0;
        if (!dir_to_offset(dir, &dx, &dy)) {
            printf("Ошибка: неизвестное направление \"%s\" (файл %s, строка %d)\n", dir, filename, line_no);
            return -1;
        }
        // Координаты клетки с камнем рядом с динозавром
        int sx = (dino->x + dx + field->width) % field->width;
        int sy = (dino->y + dy + field->height) % field->height;
        if (field->tiles[sy][sx] != '@') {
            printf("Ошибка: в указанном направлении нет камня для толкания (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Координаты следующей клетки, куда должен сдвинуться камень
        int nx = (sx + dx + field->width) % field->width;
        int ny = (sy + dy + field->height) % field->height;
        char next_cell = field->tiles[ny][nx];
        if (next_cell == '&' || next_cell == '^' || next_cell == '@') {
            // Следующая клетка занята преградой (дерево, гора или камень)
            printf("Предупреждение: камень упирается в преграду и не может быть сдвинут (файл %s, строка %d)\n", filename, line_no);
            return 0;
        }
        // Камень убирается с текущего места
        field->tiles[sy][sx] = '_';
        if (next_cell == '%') {
            // Если следующая клетка — яма, камень падает в неё и засыпает её
            field->tiles[ny][nx] = '_';
            // Цвет ямы сохраняется, если был (field->colors не трогаются)
        } else {
            // Перемещение камня на новую клетку
            field->tiles[ny][nx] = '@';
        }
        save_state(field, dino);
    } else if (strcmp(command, "EXEC") == 0) {
        // Формат: EXEC filename.txt
        char fname[256];
        if (sscanf(line, "EXEC %255s", fname) != 1) {
            printf("Ошибка: некорректный формат команды EXEC (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Выполнение команд из файла рекурсивно
        int execResult = execute_file(fname, field, dino);
        if (execResult == -1) {
            // Если во вложенном файле произошла ошибка, выполнение прерывается и ошибка передаётся выше
            return -1;
        }
        // После успешного выполнения файла выполнение продолжается
    } else if (strcmp(command, "UNDO") == 0) {
        // Формат: UNDO
        // Проверка наличия состояния для отката
        if (state_index <= 0) {
            printf("Предупреждение: нет действия для отмены (файл %s, строка %d)\n", filename, line_no);
            return 0;
        }
        // Откат к предыдущему состоянию
        state_index--;
        // Восстановление поля и динозавра из истории
        struct Field *prev_field = state_fields[state_index];
        // Копирование содержимого предыдущего поля в текущее поле
        for (int y = 0; y < field->height && y < prev_field->height; ++y) {
            for (int x = 0; x < field->width && x < prev_field->width; ++x) {
                field->tiles[y][x] = prev_field->tiles[y][x];
                field->colors[y][x] = prev_field->colors[y][x];
            }
        }
        // Восстановление координат динозавра
        dino->x = state_dinos[state_index].x;
        dino->y = state_dinos[state_index].y;
        // Новое состояние не добавляется, остаётся текущий индекс
    } else if (strcmp(command, "IF") == 0) {
        // IF ... THEN <command>: разбор координат и символа без строгих ключевых слов
        int cx, cy;
        char sym;
        if (sscanf(line, "IF %*s %d %d %*s %c", &cx, &cy, &sym) < 3) {
            printf("Ошибка: некорректный формат команды IF (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Поле должно быть создано
        if (field->tiles == NULL) {
            printf("Ошибка: поле не создано (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Проверка координат
        if (cx < 0 || cx >= field->width || cy < 0 || cy >= field->height) {
            printf("Ошибка: условие IF ссылается на клетку вне поля (файл %s, строка %d)\n", filename, line_no);
            return -1;
        }
        // Получение символа в указанной клетке
        char actual;
        char obj = field->tiles[cy][cx];
        if (obj == '_') {
            // Если пусто, проверяется цвет
            char col = field->colors[cy][cx];
            if (col != 0) actual = col;
            else actual = '_';
        } else {
            actual = obj;
        }
        // Проверка условия
        if (actual == sym) {
            // Поиск THEN и получение команды справа от него
            char *thenPtr = strstr(line, "THEN");
            if (thenPtr == NULL) {
                printf("Ошибка: некорректный синтаксис IF (файл %s, строка %d)\n", filename, line_no);
                return -1;
            }
            // Сдвиг за слово THEN и пропуск пробелов
            thenPtr += 4;
            while (*thenPtr == ' ' || *thenPtr == '\t') thenPtr++;
            if (*thenPtr == '\0') {
                printf("Ошибка: отсутствует команда после THEN (файл %s, строка %d)\n", filename, line_no);
                return -1;
            }
            // Выполнение команды после THEN как отдельной строки
            int res = process_command_line(thenPtr, field, dino, filename, line_no);
            if (res != 0) {
                // Если внутренняя команда вызвала ошибку или остановку, она передаётся выше
                return res;
            }
        }
    } else {
        // Неизвестная команда
        printf("Ошибка: неизвестная команда \"%s\" (файл %s, строка %d)\n", command, filename, line_no);
        return -1;
    }
    // Команда успешно обработана или показано предупреждение
    return 0;
}






