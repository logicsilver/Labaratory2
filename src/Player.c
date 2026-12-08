#include "Player.h"
#include "Utils.h"
#include "Utf8Util.h"
#include <stdio.h>
#include <stdlib.h>

static void level_up(struct Player* player) {
    player->exp -= player->level * EXP_PER_LEVEL;
    player->level++;
    player->attack += LEVELUP_ATTACK;
    player->defense += LEVELUP_DEFENSE;
    player->max_hp += LEVELUP_MAX_HP;
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
}

int add_experience(struct Player* player, int amount) {
    int levels_gained = 0;
    player->exp += amount;
    while (player->exp >= player->level * EXP_PER_LEVEL) {
        level_up(player);
        levels_gained++;
    }
    return levels_gained;
}

static void init_player_stats(struct Player* p) {
    p->max_hp = PLAYER_START_HP;
    p->hp = PLAYER_START_HP;
    p->max_stamina = PLAYER_START_STAMINA;
    p->stamina = PLAYER_START_STAMINA;
    p->hunger = MAX_HUNGER;
    p->steps_taken = 0;
    p->gold = 0;
    p->x = 0;
    p->y = 0;
    p->attack = PLAYER_BASE_ATTACK;
    p->defense = PLAYER_BASE_DEFENSE;
    p->exp = 0;
    p->level = PLAYER_START_LEVEL;
    init_stats(&p->stats);
    p->session_start = time(NULL);
}

static void init_player_inventory(struct Player* p) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        p->inventory[i] = ITEM_EMPTY;
    }
    p->inventory[0] = ITEM_HOE;
    p->inventory[1] = ITEM_WATER_CAN;
}

static void init_stats(struct Stats* stats) {
    stats->steps = 0;
    stats->resources_mined = 0;
    stats->heals_used = 0;
    stats->monsters_killed = 0;
    stats->max_floor = 0;
    stats->max_damage_dealt = 0;
    stats->max_damage_taken = 0;
    stats->best_floor_time = STATS_NO_RECORD;
    stats->play_time = 0;
}

void update_play_time(struct Player* player) {
    time_t now = time(NULL);
    player->stats.play_time += (int)difftime(now, player->session_start);
    player->session_start = now;
}

static void print_time(const char* title, int seconds) {
    printf("%s: %d мин %d сек\n", title, seconds / SECONDS_PER_MINUTE, seconds % SECONDS_PER_MINUTE);
}

void print_stats(const struct Player* player) {
    const struct Stats* s = &player->stats;
    printf("\n=== СТАТИСТИКА ИГРОКА: %s ===\n", player->name);
    printf("Шагов сделано: %d\n", s->steps);
    printf("Добыто ресурсов: %d\n", s->resources_mined);
    printf("Собрано аптечек: %d\n", s->heals_used);
    printf("Побеждено монстров: %d\n", s->monsters_killed);
    printf("Максимальный этаж: %d\n", s->max_floor);
    printf("Максимальный нанесённый урон: %d\n", s->max_damage_dealt);
    printf("Максимальный полученный урон: %d\n", s->max_damage_taken);
    if (s->best_floor_time == STATS_NO_RECORD) {
        printf("Рекорд скорости этажа: пока нет\n");
    }
    else {
        print_time("Рекорд скорости этажа", s->best_floor_time);
    }
    print_time("Всего времени в игре", s->play_time);
    printf("==============================\n");
}

void show_stats(struct Player* player) {
    if (player == NULL) {
        printf("\n[Ошибка] Персонаж еще не создан!\n");
        return;
    }
    update_play_time(player);
    print_stats(player);
}

static void read_player_name(struct Player* p, const char* preset_name) {
    if (preset_name != NULL) {
        snprintf(p->name, MAX_NAME_LEN, "%s", preset_name);
        return;
    }
    printf("Введите имя нового фермера -> ");
    read_utf8_word(p->name, MAX_NAME_LEN);
}

struct Player* create_player(struct Player* current_player, const char* preset_name) {
    if (current_player != NULL) {
        printf("Персонаж уже существует Хотите удалить его и создать нового? (1 - Да, 0 - Нет): ");
        int choice = get_safe_int();
        if (choice != 1) return current_player;

        free_player(current_player);
    }

    struct Player* new_player = (struct Player*)malloc(sizeof(struct Player));
    if (new_player == NULL) {
        printf("Ошибка: не удалось выделить память под персонажа!\n");
        return NULL;
    }

    read_player_name(new_player, preset_name);

    init_player_stats(new_player);
    init_player_inventory(new_player);

    printf("\nПерсонаж %s успешно создан!\n", new_player->name);
    return new_player;
}

void show_player_card(struct Player* player, int current_day, int current_hour, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (player == NULL) {
        printf("\n[Ошибка] Персонаж еще не создан!\n");
        return;
    }
    printf("\n=== КАРТОЧКА ПЕРСОНАЖА ===\n");
    printf("Имя: %s\n", player->name);
    printf("Уровень: %d (опыт %d / %d)\n", player->level, player->exp, player->level * EXP_PER_LEVEL);
    printf("Здоровье: %d / %d\n", player->hp, player->max_hp);
    printf("Выносливость: %d / %d\n", player->stamina, player->max_stamina);
    printf("Сытость: %d / %d\n", player->hunger, MAX_HUNGER);
    printf("Атака: %d, Защита: %d\n", player->attack, player->defense);
    printf("Золото: %d\n", player->gold);
    printf("Текущее время: День %d, %02d:00\n", current_day, current_hour);

    printf("\nИнвентарь:\n");
    for (int i = 0; i < MAX_ITEMS; i++) {
        int id = player->inventory[i];
        if (id != ITEM_EMPTY) {
            printf(" [%d] %s\n", i, item_names[id]);
        }
    }
    printf("==========================\n");
}

void free_player(struct Player* player) {
    if (player == NULL) return;
    update_play_time(player);
    printf("\n[Итоговая статистика перед удалением героя]");
    print_stats(player);
    printf("Память структуры по адресу %p освобождена\n", (void*)player);
    free(player);
}