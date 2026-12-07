#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>
#include <stddef.h>
#include "Constants.h"
#include "Player.h"

enum EntityType { ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER };

enum InteractResult { INTERACT_STAY, INTERACT_STEP, INTERACT_HERO_DOWN };

struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int reward_gold;
    int drop_item_id;
    int is_alive;
};

struct AdventureStats {
    int resources_mined;
    int monsters_killed;
};

struct Entity* generate_entities(char** map, int size, int floor_level, int* out_count);
void free_entities(struct Entity* entities);
struct Entity* find_entity_at(struct Entity* entities, int count, int x, int y);
bool is_entity_symbol(char cell);

enum InteractResult interact_with_entity(struct Player* player, struct Entity* entity,
    char** map, char item_names[MAX_ITEMS][MAX_NAME_LEN],
    struct AdventureStats* stats, char* event, size_t event_size);

void record_damage_dealt(struct Player* player, int damage);
void record_damage_taken(struct Player* player, int damage);

#endif