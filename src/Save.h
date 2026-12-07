#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>
#include "Player.h"

// Сохраняет героя игровое время и статистику в файл
bool save_player(struct Player* player, int day, int hour, const char* filename);
struct Player* load_player(const char* filename, int* day, int* hour);

#endif