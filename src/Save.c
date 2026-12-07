#include "Save.h"
#include <stdio.h>
#include "Utf8Util.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

/* ================= Чтение ================= */

static bool read_word(FILE* f, char* buffer, int size) {
    char format[FORMAT_LEN];
    snprintf(format, sizeof(format), "%%%ds", size - 1);
    return fscanf(f, format, buffer) == 1;
}

static bool read_field(FILE* f, const char* key, int* value) {
    char word[KEY_LEN];
    if (!read_word(f, word, KEY_LEN)) return false;
    if (strcmp(word, key) != 0) return false;
    return fscanf(f, "%d", value) == 1;
}

static bool read_name(FILE* f, char* name) {
    char key[KEY_LEN];
    if (!read_word(f, key, KEY_LEN)) return false;
    if (strcmp(key, "name") != 0) return false;
    return read_word(f, name, MAX_NAME_LEN);
}

static bool read_inventory(FILE* f, int inventory[]) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        char key[KEY_LEN];
        snprintf(key, sizeof(key), "slot%d", i);
        if (!read_field(f, key, &inventory[i])) return false;
    }
    return true;
}

static bool read_save_body(FILE* f, struct Player* p, int* day, int* hour) {
    char magic[KEY_LEN];
    if (!read_word(f, magic, KEY_LEN)) return false;
    if (strcmp(magic, SAVE_MAGIC) != 0) return false;
    if (!read_name(f, p->name)) return false;

    struct Field fields[MAX_FIELDS];
    int count = collect_fields(p, day, hour, fields);
    for (int i = 0; i < count; i++) {
        if (!read_field(f, fields[i].key, fields[i].value)) return false;
    }
    return read_inventory(f, p->inventory);
}

/* ================= Проверка прочитанных данных ================= */

static bool is_inventory_valid(const int inventory[]) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i] < 0 || inventory[i] >= MAX_ITEMS) return false;
    }
    return true;
}

static bool is_stats_valid(const struct Stats* s) {
    return s->steps >= 0 && s->resources_mined >= 0 && s->heals_used >= 0
        && s->monsters_killed >= 0 && s->max_floor >= 0
        && s->max_damage_dealt >= 0 && s->max_damage_taken >= 0
        && s->best_floor_time >= STATS_NO_RECORD && s->play_time >= 0;
}

static bool is_vitals_valid(const struct Player* p) {
    return p->max_hp > 0 && p->hp > 0 && p->hp <= p->max_hp
        && p->max_stamina > 0 && p->stamina >= 0 && p->stamina <= p->max_stamina
        && p->hunger <= MAX_HUNGER;
}

static bool is_progress_valid(const struct Player* p) {
    return p->gold >= 0 && p->steps_taken >= 0
        && p->attack >= 0 && p->defense >= 0
        && p->level >= PLAYER_START_LEVEL && p->exp >= 0;
}

static bool is_player_valid(const struct Player* p, int day, int hour) {
    if (p->name[0] == '\0') return false;
    if (day < 1 || hour < 0 || hour > LAST_HOUR) return false;
    return is_vitals_valid(p) && is_progress_valid(p)
        && is_inventory_valid(p->inventory) && is_stats_valid(&p->stats);
}

/* ================= Загрузка ================= */

struct Player* load_player(const char* filename, int* day, int* hour) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        printf("Ошибка: файл сохранения %s не найден!\n", filename);
        return NULL;
    }
    skip_utf8_bom(f);

    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("Ошибка: не удалось выделить память под персонажа!\n");
        fclose(f);
        return NULL;
    }
    memset(p, 0, sizeof(struct Player));

    int new_day = 0;
    int new_hour = 0;
    bool ok = read_save_body(f, p, &new_day, &new_hour) && is_player_valid(p, new_day, new_hour);
    fclose(f);

    if (!ok) {
        printf("Ошибка: файл %s повреждён или имеет неверный формат!\n", filename);
        printf("Память структуры по адресу %p освобождена\n", (void*)p);
        free(p);
        return NULL;
    }

    p->x = 0;
    p->y = 0;
    p->session_start = time(NULL);
    *day = new_day;      
    *hour = new_hour;
    return p;
}