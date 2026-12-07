#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>
#include "Player.h"

// Сохраняет героя игровое время и статистику в файл
bool save_player(struct Player* player, int day, int hour, const char* filename);

#endif