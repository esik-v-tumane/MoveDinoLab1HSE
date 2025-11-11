// Структура динозавра и функция init
#ifndef DINO_H
#define DINO_H

struct Dino {
    int x;
    int y;
};

// Инициализация динозавра координатами (x, y)
void init_dino(struct Dino *dino, int x, int y);

#endif

