#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "Constants.h"
#include "Player.h"
#include "Cli.h"

void to_adventure(struct Player* player, int* current_day, int* current_hour,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], const struct Config* config);

#endif // ADVENTURE_H