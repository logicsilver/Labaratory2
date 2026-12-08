#ifndef PLAYER_H
#define PLAYER_H

#include <time.h>
#include "Constants.h"

struct Food {
    char name[32];
    int restore_hunger;
    int restore_stamina;
    char map_symbol;
    int item_id;
};

struct Stats {
    int steps;
    int resources_mined;
    int heals_used;
    int monsters_killed;
    int max_floor;
    int max_damage_dealt;
    int max_damage_taken;
    int best_floor_time;
    int play_time;
};

struct Player {
    char name[MAX_NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int hunger;
    int steps_taken;
    int gold;
    int x;
    int y;
    int attack;
    int defense;
    int exp;
    int level;
    int inventory[MAX_ITEMS];
    struct Stats stats;
    time_t session_start;
};

struct Player* create_player(struct Player* current_player, const char* preset_name);
void show_player_card(struct Player* player, int current_day, int current_hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void free_player(struct Player* player);
int add_experience(struct Player* player, int amount);

void print_stats(const struct Player* player);
void show_stats(struct Player* player);
void init_stats(struct Stats* stats);
void update_play_time(struct Player* player);
#endif