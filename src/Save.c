#include "Save.h"
#include <stdio.h>

#define MAX_FIELDS 32

struct Field {
    const char* key;
    int* value;
};

static void add_field(struct Field* fields, int* count, const char* key, int* value) {
    fields[*count].key = key;
    fields[*count].value = value;
    (*count)++;
}

static int collect_fields(struct Player* p, int* day, int* hour, struct Field* fields) {
    int count = 0;
    add_field(fields, &count, "day", day);
    add_field(fields, &count, "hour", hour);
    add_field(fields, &count, "hp", &p->hp);
    add_field(fields, &count, "max_hp", &p->max_hp);
    add_field(fields, &count, "stamina", &p->stamina);
    add_field(fields, &count, "max_stamina", &p->max_stamina);
    add_field(fields, &count, "hunger", &p->hunger);
    add_field(fields, &count, "steps_taken", &p->steps_taken);
    add_field(fields, &count, "gold", &p->gold);
    add_field(fields, &count, "attack", &p->attack);
    add_field(fields, &count, "defense", &p->defense);
    add_field(fields, &count, "exp", &p->exp);
    add_field(fields, &count, "level", &p->level);
    add_field(fields, &count, "stats_steps", &p->stats.steps);
    add_field(fields, &count, "stats_resources", &p->stats.resources_mined);
    add_field(fields, &count, "stats_heals", &p->stats.heals_used);
    add_field(fields, &count, "stats_monsters", &p->stats.monsters_killed);
    add_field(fields, &count, "stats_max_floor", &p->stats.max_floor);
    add_field(fields, &count, "stats_max_dmg_dealt", &p->stats.max_damage_dealt);
    add_field(fields, &count, "stats_max_dmg_taken", &p->stats.max_damage_taken);
    add_field(fields, &count, "stats_best_floor_time", &p->stats.best_floor_time);
    add_field(fields, &count, "stats_play_time", &p->stats.play_time);
    return count;
}

static void write_fields(FILE* f, const struct Field* fields, int count) {
    for (int i = 0; i < count; i++) {
        fprintf(f, "%s %d\n", fields[i].key, *fields[i].value);
    }
}

static void write_inventory(FILE* f, const int inventory[]) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        fprintf(f, "slot%d %d\n", i, inventory[i]);
    }
}

bool save_player(struct Player* player, int day, int hour, const char* filename) {
    FILE* f = fopen(filename, "w");
    if (f == NULL) {
        printf("Ошибка: не удалось создать файл %s!\n", filename);
        return false;
    }

    update_play_time(player);

    struct Field fields[MAX_FIELDS];
    int count = collect_fields(player, &day, &hour, fields);

    fprintf(f, "%s\n", SAVE_MAGIC);
    fprintf(f, "name %s\n", player->name);
    write_fields(f, fields, count);
    write_inventory(f, player->inventory);

    fclose(f);
    return true;
}