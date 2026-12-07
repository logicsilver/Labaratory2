#include "Entity.h"
#include "Inventory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>


static int scaled(int base, int floor_level) {
    return base + (int)(base * FLOOR_GROWTH * (floor_level - 1));
}

static int group_size(int area, int pct) {
    int n = area * pct / PERCENT_MAX;
    return (n < 1) ? 1 : n;
}

static char symbol_for(enum EntityType type) {
    switch (type) {
    case ENT_TREE: return SYM_TREE;
    case ENT_ROCK: return SYM_ROCK;
    case ENT_HEAL: return SYM_HEAL;
    default:       return SYM_MONSTER;
    }
}

static void init_resource(struct Entity* e, int base_hp, int drop_id, int floor_level) {
    e->hp = scaled(base_hp, floor_level);
    e->max_hp = e->hp;
    e->drop_item_id = drop_id;
}

static void init_monster(struct Entity* e, int floor_level) {
    e->hp = scaled(MONSTER_BASE_HP, floor_level);
    e->max_hp = e->hp;
    e->attack = scaled(MONSTER_BASE_ATK, floor_level);
    e->defense = scaled(MONSTER_BASE_DEF, floor_level);
    e->reward_gold = scaled(MONSTER_BASE_GOLD, floor_level);
    e->drop_item_id = ITEM_IRON;
}

static void init_entity(struct Entity* e, enum EntityType type, int floor_level) {
    memset(e, 0, sizeof(*e));
    e->type = type;
    e->symbol = symbol_for(type);
    e->is_alive = 1;
    if (type == ENT_TREE)         init_resource(e, TREE_BASE_HP, ITEM_WOOD, floor_level);
    else if (type == ENT_ROCK)    init_resource(e, ROCK_BASE_HP, ITEM_STONE, floor_level);
    else if (type == ENT_MONSTER) init_monster(e, floor_level);
}

static bool find_free_cell(char** map, int size, int* x, int* y) {
    for (int i = 0; i < MAX_PLACE_ATTEMPTS; i++) {
        int cx = 1 + rand() % (size - 2);
        int cy = 1 + rand() % (size - 2);
        if (map[cy][cx] == CELL_EMPTY) {
            *x = cx;
            *y = cy;
            return true;
        }
    }
    return false;
}

static int spawn_group(struct Entity* dst, int n, enum EntityType type,
    char** map, int size, int floor_level) {
    int placed = 0;
    for (int i = 0; i < n; i++) {
        int x, y;
        if (!find_free_cell(map, size, &x, &y)) break;
        init_entity(&dst[placed], type, floor_level);
        dst[placed].x = x;
        dst[placed].y = y;
        map[y][x] = dst[placed].symbol;
        placed++;
    }
    return placed;
}

struct Entity* generate_entities(char** map, int size, int floor_level, int* out_count) {
    int area = (size - 2) * (size - 2);
    int n_tree = group_size(area, TREE_PCT);
    int n_rock = group_size(area, ROCK_PCT);
    int n_heal = group_size(area, HEAL_PCT);
    int n_mon = group_size(area, MONSTER_PCT);

    *out_count = 0;
    struct Entity* arr = (struct Entity*)malloc((n_tree + n_rock + n_heal + n_mon) * sizeof(struct Entity));
    if (arr == NULL) return NULL;

    int placed = 0;
    placed += spawn_group(arr + placed, n_tree, ENT_TREE, map, size, floor_level);
    placed += spawn_group(arr + placed, n_rock, ENT_ROCK, map, size, floor_level);
    placed += spawn_group(arr + placed, n_heal, ENT_HEAL, map, size, floor_level);
    placed += spawn_group(arr + placed, n_mon, ENT_MONSTER, map, size, floor_level);
    *out_count = placed;
    return arr;
}

void free_entities(struct Entity* entities) {
    if (entities == NULL) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
    free(entities);
}

struct Entity* find_entity_at(struct Entity* entities, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

bool is_entity_symbol(char cell) {
    return cell == SYM_TREE || cell == SYM_ROCK || cell == SYM_HEAL || cell == SYM_MONSTER;
}


static void append_event(char* dst, size_t size, const char* fmt, ...) {
    size_t len = strlen(dst);
    if (len >= size - 1) return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(dst + len, size - len, fmt, args);
    va_end(args);
}

// Урон = Атака - Защита / 2 но не менее 1
static int calc_damage(int attack, int defense) {
    int dmg = attack - defense / 2;
    return (dmg < 1) ? 1 : dmg;
}

static bool roll_percent(int chance) {
    return (rand() % PERCENT_MAX) < chance;
}

static void remove_entity(struct Entity* e, char** map) {
    e->is_alive = 0;
    map[e->y][e->x] = CELL_EMPTY;
}

static void record_damage_dealt(struct Player* player, int damage) {
    if (damage > player->stats.max_damage_dealt) player->stats.max_damage_dealt = damage;
}

static void record_damage_taken(struct Player* player, int damage) {
    if (damage > player->stats.max_damage_taken) player->stats.max_damage_taken = damage;
}

static void give_item(struct Player* player, int item_id, char item_names[MAX_ITEMS][MAX_NAME_LEN],
    char* event, size_t size, const char* prefix) {
    if (add_item_to_inventory(player->inventory, item_id)) {
        append_event(event, size, "%s: %s! ", prefix, item_names[item_id]);
    }
    else {
        append_event(event, size, "Рюкзак полон! Добыча пропала. ");
    }
}

static void gain_exp(struct Player* player, int amount, char* event, size_t size) {
    int levels = add_experience(player, amount);
    append_event(event, size, "+%d опыта. ", amount);
    if (levels > 0) {
        append_event(event, size, "УРОВЕНЬ ПОВЫШЕН! Теперь уровень %d, HP и силы восстановлены. ", player->level);
    }
}


static enum InteractResult mine_resource(struct Player* player, struct Entity* e, char** map,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], struct AdventureStats* stats, char* event, size_t size) {
    e->hp -= player->attack;
    record_damage_dealt(player, player->attack);
    append_event(event, size, "Вы бьёте объект: -%d. ", player->attack);

    if (e->hp <= 0) {
        remove_entity(e, map);
        stats->resources_mined++;
        player->stats.resources_mined++;
        give_item(player, e->drop_item_id, item_names, event, size, "Вы разрубили объект и получили");
        gain_exp(player, EXP_PER_RESOURCE, event, size);
    }
    else {
        append_event(event, size, "Осталось прочности: %d. ", e->hp);
    }
    return INTERACT_STAY;
}

static void monster_defeated(struct Player* player, struct Entity* e, char** map,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], struct AdventureStats* stats, char* event, size_t size) {
    remove_entity(e, map);
    stats->monsters_killed++;
    player->stats.monsters_killed++;
    player->gold += e->reward_gold;
    append_event(event, size, "Монстр повержен! +%d золота. ", e->reward_gold);
    if (roll_percent(MONSTER_DROP_CHANCE)) {
        give_item(player, e->drop_item_id, item_names, event, size, "Трофей");
    }
    gain_exp(player, EXP_PER_MONSTER, event, size);
}

static enum InteractResult fight_monster(struct Player* player, struct Entity* e, char** map,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], struct AdventureStats* stats, char* event, size_t size) {
    int dealt = calc_damage(player->attack, e->defense);
    e->hp -= dealt;
    record_damage_dealt(player, dealt);
    append_event(event, size, "Вы бьёте монстра: -%d. ", dealt);

    if (e->hp <= 0) {
        monster_defeated(player, e, map, item_names, stats, event, size);
        return INTERACT_STAY;
    }

    int taken = calc_damage(e->attack, player->defense);
    player->hp -= taken;
    record_damage_taken(player, taken);
    append_event(event, size, "Монстр бьёт вас: -%d HP. ", taken);
    return INTERACT_STAY;
}

static enum InteractResult use_heal(struct Player* player, struct Entity* e, char** map,
    char* event, size_t size) {
    player->hp += HEAL_HP_AMOUNT;
    if (player->hp > player->max_hp) player->hp = player->max_hp;
    player->stamina += HEAL_STAMINA_AMOUNT;
    if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;
    remove_entity(e, map);
    player->stats.heals_used++;
    append_event(event, size, "Вы съели ягоды: +%d HP, +%d сил. ", HEAL_HP_AMOUNT, HEAL_STAMINA_AMOUNT);
    return INTERACT_STEP;
}

enum InteractResult interact_with_entity(struct Player* player, struct Entity* entity,
    char** map, char item_names[MAX_ITEMS][MAX_NAME_LEN],
    struct AdventureStats* stats, char* event, size_t event_size) {
    enum InteractResult result;
    event[0] = '\0';

    if (entity->type == ENT_HEAL) {
        return use_heal(player, entity, map, event, event_size);
    }

    player->stamina -= ACTION_STAMINA_COST;
    if (entity->type == ENT_MONSTER)
        result = fight_monster(player, entity, map, item_names, stats, event, event_size);
    else
        result = mine_resource(player, entity, map, item_names, stats, event, event_size);

    if (player->hp <= 0 || player->stamina <= 0) return INTERACT_HERO_DOWN;
    return result;
}