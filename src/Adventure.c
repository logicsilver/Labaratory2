#include "Adventure.h"
#include "Constants.h"
#include "Player.h"
#include "Entity.h"
#include "Inventory.h"
#include "FileManager.h"
#include "TimeLogic.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <windows.h>
#include <conio.h>

#define COLOR_DEFAULT 7
#define COLOR_GRAY    8
#define COLOR_BLUE    9
#define COLOR_GREEN   10
#define COLOR_CYAN    11
#define COLOR_RED     12
#define COLOR_PINK    13
#define COLOR_YELLOW  14
#define COLOR_ORANGE  6
#define KEY_NONE      (-1)

struct Map {
    char** grid;
    int size;
    int floor_counter;
};

struct Session {
    struct Map* map;
    struct Entity* entities;
    int entity_count;
    char tile_under;
    struct AdventureStats stats;
    char last_event[MAX_EVENT_LEN];
    bool fainted;
    bool in_dungeon;
    bool on_floor;
    int end_day;
    int* day;
    int* hour;
    char (*item_names)[MAX_NAME_LEN];
    time_t floor_start;
    bool godmode;
    struct Stats stats_backup;
};

/* ================= Карта ================= */

static char** allocate_map(int size) {
    char** map = (char**)malloc(size * sizeof(char*));
    for (int i = 0; i < size; i++) {
        map[i] = (char*)malloc(size * sizeof(char));
    }
    return map;
}

static void free_map(char** map, int size) {
    for (int i = 0; i < size; i++) {
        free(map[i]);
    }
    free(map);
}

static void fill_base_layout(char** map, int size) {
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            if (i == 0 || i == size - 1 || j == 0 || j == size - 1) map[i][j] = CELL_WALL;
            else map[i][j] = CELL_EMPTY;
        }
    }
}

static void pick_empty_cell(char** map, int size, int* x, int* y) {
    do {
        *x = 1 + rand() % (size - 2);
        *y = 1 + rand() % (size - 2);
    } while (map[*y][*x] != CELL_EMPTY);
}

static void scatter(char** map, int size, char symbol, int count) {
    for (int i = 0; i < count; i++) {
        int x, y;
        pick_empty_cell(map, size, &x, &y);
        map[y][x] = symbol;
    }
}

static void scatter_wind(char** map, int size) {
    static const char dirs[WIND_DIR_COUNT] = { WIND_UP, WIND_DOWN, WIND_LEFT, WIND_RIGHT };
    int count = ((size - 2) * (size - 2)) * WIND_PCT / PERCENT_MAX;
    for (int i = 0; i < count; i++) {
        int x, y;
        pick_empty_cell(map, size, &x, &y);
        map[y][x] = dirs[rand() % WIND_DIR_COUNT];
    }
}

static void generate_floor(char** map, int size, int* pX, int* pY) {
    fill_base_layout(map, size);
    pick_empty_cell(map, size, pX, pY);
    map[*pY][*pX] = CELL_HOME;
    scatter(map, size, CELL_STAIRS, 1);
    scatter_wind(map, size);
    scatter(map, size, CELL_APPLE, FOOD_MIN_COUNT + rand() % FOOD_EXTRA_RANGE);
    scatter(map, size, CELL_CARROT, FOOD_MIN_COUNT + rand() % FOOD_EXTRA_RANGE);
}

/* ================= Render ================= */

static WORD cell_color(char cell) {
    switch (cell) {
    case CELL_PLAYER:  return COLOR_YELLOW;
    case CELL_STAIRS:  return COLOR_PINK;
    case CELL_HOME:    return COLOR_BLUE;
    case WIND_UP: case WIND_DOWN: case WIND_LEFT: case WIND_RIGHT: return COLOR_CYAN;
    case CELL_APPLE:   return COLOR_RED;
    case CELL_CARROT:  return COLOR_ORANGE;
    case SYM_TREE: case SYM_HEAL: return COLOR_GREEN;
    case SYM_ROCK:     return COLOR_GRAY;
    case SYM_MONSTER:  return COLOR_RED;
    default:           return COLOR_DEFAULT;
    }
}

static void draw_map(char** map, int size, HANDLE hConsole) {
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            SetConsoleTextAttribute(hConsole, cell_color(map[i][j]));
            printf("%c", map[i][j]);
        }
        SetConsoleTextAttribute(hConsole, COLOR_DEFAULT);
        printf("\n");
    }
}

static void draw_hud(const struct Player* player, const struct Session* s) {
    printf("----------------------------------------------------------------------\n");
    printf("HP: %d/%d | Выносливость: %d/%d | Сытость: %d/%d | Золото: %d | Этаж: %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina,
        player->hunger, MAX_HUNGER, player->gold, s->map->floor_counter);
    printf("Уровень: %d (опыт %d/%d) | ATK: %d | DEF: %d\n",
        player->level, player->exp, player->level * EXP_PER_LEVEL, player->attack, player->defense);
    printf("Последнее событие: %s\n", s->last_event);
    printf("Управление: [W,A,S,D] | [E - Поесть] | [Q - Выйти домой]\n");
    if (s->godmode) printf("[GODMODE: бесконечные HP и выносливость, рекорды не сохраняются]\n");
}

static void render(const struct Player* player, const struct Session* s, HANDLE hConsole) {
    system("cls");
    draw_map(s->map->grid, s->map->size, hConsole);
    draw_hud(player, s);
}

/* ================= Вспомогательное ================= */

static void set_event(struct Session* s, const char* text) {
    snprintf(s->last_event, sizeof(s->last_event), "%s", text);
}

static bool is_night(int hour) {
    return hour >= NIGHT_START_HOUR && hour < NIGHT_END_HOUR;
}

static int count_item(const int inventory[], int item_id) {
    int n = 0;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i] == item_id) n++;
    }
    return n;
}

static void remove_one_item(int inventory[], int item_id) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i] == item_id) {
            inventory[i] = ITEM_EMPTY;
            return;
        }
    }
}

static void apply_godmode(struct Player* player, const struct Session* s) {
    if (!s->godmode) return;
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
    player->hunger = MAX_HUNGER;
}

/* ================= Ветер ================= */

static bool is_wind(char c) {
    return c == WIND_UP || c == WIND_DOWN || c == WIND_LEFT || c == WIND_RIGHT;
}

static void wind_vector(char c, int* dx, int* dy) {
    *dx = 0;
    *dy = 0;
    if (c == WIND_UP) *dy = -1;
    else if (c == WIND_DOWN) *dy = 1;
    else if (c == WIND_LEFT) *dx = -1;
    else if (c == WIND_RIGHT) *dx = 1;
}

static bool is_blocked(char** map, int size, int x, int y) {
    if (x < 0 || x >= size || y < 0 || y >= size) return true;
    char c = map[y][x];
    return c == CELL_WALL || is_entity_symbol(c);
}

static void wind_crash(struct Player* player, int steps) {
    static const int wind_damage[WIND_MAX_STEPS] = { WIND_DAMAGE_NEAR, WIND_DAMAGE_MID, WIND_DAMAGE_FAR };
    int damage = wind_damage[steps];
    player->hp -= damage;
    printf("\nВетер швырнул вас в препятствие! Вы потеряли %d HP.\n", damage);
    system("pause");
}

static int wind_flight(char** map, int size, struct Player* player, int dx, int dy, char* tile_under) {
    char current = *tile_under;
    int steps = 0;

    while (steps < WIND_MAX_STEPS) {
        int nx = player->x + dx;
        int ny = player->y + dy;
        if (is_blocked(map, size, nx, ny)) {
            wind_crash(player, steps);
            break;
        }
        map[player->y][player->x] = current;
        player->x = nx;
        player->y = ny;
        current = map[ny][nx];
        map[ny][nx] = CELL_PLAYER;
        steps++;
        if (current == CELL_STAIRS) break;
    }
    *tile_under = current;
    return steps;
}


static bool apply_wind(char** map, int size, struct Player* player, char* tile_under) {
    int chain = 0;
    while (is_wind(*tile_under) && chain < WIND_CHAIN_LIMIT) {
        chain++;
        int dx, dy;
        wind_vector(*tile_under, &dx, &dy);
        int steps = wind_flight(map, size, player, dx, dy, tile_under);
        if (steps == 0) break;
        if (*tile_under == CELL_STAIRS) return true;
    }
    return false;
}

/* ================= Update ================= */

static void wake_at_home(int* day, int* hour) {
    int hours = (WAKE_HOUR - *hour + HOURS_PER_DAY) % HOURS_PER_DAY;
    if (hours == 0) hours = HOURS_PER_DAY;
    for (int i = 0; i < hours; i++) {
        add_hours_logic(day, hour, 1);
    }
}

// Экстренная эвакуация
static void emergency_evacuation(struct Player* player, struct Session* s) {
    printf("\n%s\n", s->last_event);
    printf("Вы падаете без сил! Спасатели возвращают вас домой (-50%% золота)\n");
    player->gold /= EVACUATION_GOLD_DIVIDER;
    s->end_day = *s->day;
    wake_at_home(s->day, s->hour);
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
    s->fainted = true;
    s->in_dungeon = false;
    s->on_floor = false;
    printf("Вы проснулись дома: день %d, %02d:00\n", *s->day, *s->hour);
    system("pause");
}

static bool hero_is_down(const struct Player* player, int hour) {
    return player->hp <= 0 || player->stamina <= 0 || is_night(hour);
}

static void record_floor_time(struct Player* player, const struct Session* s) {
    int elapsed = (int)difftime(time(NULL), s->floor_start);
    int* best = &player->stats.best_floor_time;
    if (*best == STATS_NO_RECORD || elapsed < *best) *best = elapsed;
}

static void next_floor(struct Player* player, struct Session* s) {
    record_floor_time(player, s);
    s->map->floor_counter++;
    player->stamina -= FLOOR_STAMINA_COST;
    player->hunger -= FLOOR_HUNGER_COST;
    add_hours_logic(s->day, s->hour, FLOOR_TIME_HOURS);
    player->gold += ADVENTURE_BASE_GOLD_MULT * (s->map->floor_counter - 1);
    s->on_floor = false;
    snprintf(s->last_event, sizeof(s->last_event), "Вы спустились на этаж %d.", s->map->floor_counter);
}

static bool pick_up_food(struct Player* player, struct Session* s, int x, int y, char* cell) {
    if (*cell != CELL_APPLE && *cell != CELL_CARROT) return true;

    int item_id = (*cell == CELL_APPLE) ? ITEM_APPLE : ITEM_CARROT;
    if (!add_item_to_inventory(player->inventory, item_id)) {
        set_event(s, "Инвентарь полон! Вы не можете взять еду.");
        return false;
    }
    snprintf(s->last_event, sizeof(s->last_event), "Вы подобрали: %s!", s->item_names[item_id]);
    s->map->grid[y][x] = CELL_EMPTY;
    *cell = CELL_EMPTY;
    return true;
}

static void pay_step_costs(struct Player* player) {
    player->stamina -= STEP_STAMINA_COST;
    player->steps_taken++;
    player->stats.steps++;
    if (player->steps_taken % HUNGER_STEP_INTERVAL == 0) player->hunger -= HUNGER_PER_TICK;
    if (player->hunger < HUNGER_STARVE_LIMIT) player->hp -= STARVE_DAMAGE;
}

static void relocate_player(struct Player* player, struct Session* s, int nx, int ny, char target) {
    s->map->grid[player->y][player->x] = s->tile_under;
    player->x = nx;
    player->y = ny;
    s->tile_under = target;
    s->map->grid[ny][nx] = CELL_PLAYER;
}

static void step_to(struct Player* player, struct Session* s, int nx, int ny) {
    char target = s->map->grid[ny][nx];
    if (!pick_up_food(player, s, nx, ny, &target)) return;

    pay_step_costs(player);
    relocate_player(player, s, nx, ny, target);

    if (hero_is_down(player, *s->hour)) {
        emergency_evacuation(player, s);
        return;
    }
    if (s->tile_under == CELL_STAIRS) {
        next_floor(player, s);
        return;
    }

    bool blown = apply_wind(s->map->grid, s->map->size, player, &s->tile_under);
    if (player->hp <= 0) {
        emergency_evacuation(player, s);
        return;
    }
    if (blown) next_floor(player, s);
}

static void try_move(struct Player* player, struct Session* s, int dx, int dy) {
    int nx = player->x + dx;
    int ny = player->y + dy;
    if (nx < 0 || nx >= s->map->size || ny < 0 || ny >= s->map->size) return;

    struct Entity* target = find_entity_at(s->entities, s->entity_count, nx, ny);
    if (target != NULL) {
        enum InteractResult res = interact_with_entity(player, target, s->map->grid,
            s->item_names, &s->stats, s->last_event, sizeof(s->last_event));
        if (res == INTERACT_HERO_DOWN) {
            emergency_evacuation(player, s);
            return;
        }
        if (res == INTERACT_STAY) return; 
    }
    else {
        char cell = s->map->grid[ny][nx];
        if (cell == CELL_WALL) {
            set_event(s, "Путь преграждает препятствие.");
            return;
        }
        set_event(s, "Вы идёте дальше.");
    }
    step_to(player, s, nx, ny);
}

static void consume_food(struct Player* player, int item_id, int hunger, int stamina) {
    remove_one_item(player->inventory, item_id);
    player->hunger += hunger;
    if (player->hunger > MAX_HUNGER) player->hunger = MAX_HUNGER;
    player->stamina += stamina;
    if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;
}

static void eat_food(struct Player* player, struct Session* s) {
    int apples = count_item(player->inventory, ITEM_APPLE);
    int carrots = count_item(player->inventory, ITEM_CARROT);

    if (apples == 0 && carrots == 0) {
        set_event(s, "У вас нет еды в инвентаре!");
        return;
    }

    printf("\nУ вас есть %d яблок, у вас есть %d морковок.\n", apples, carrots);
    if (apples > 0) printf("Нажмите 1 чтобы съесть яблоко (+%d сытости, +%d выносливости)\n", APPLE_HUNGER, APPLE_STAMINA);
    if (carrots > 0) printf("Нажмите 2 чтобы съесть морковку (+%d сытости, +%d выносливости)\n", CARROT_HUNGER, CARROT_STAMINA);
    printf("Нажмите любую другую клавишу для отмены\n");

    int choice = _getch();
    if (choice == '1' && apples > 0) consume_food(player, ITEM_APPLE, APPLE_HUNGER, APPLE_STAMINA);
    else if (choice == '2' && carrots > 0) consume_food(player, ITEM_CARROT, CARROT_HUNGER, CARROT_STAMINA);
    else return;

    set_event(s, "Ом-ном-ном! Вы вкусно поели.");
}

static void try_leave(struct Session* s) {
    if (s->tile_under != CELL_HOME) {
        set_event(s, "Вы можете выйти домой только на лестнице D!");
        return;
    }
    s->in_dungeon = false;
    s->on_floor = false;
}

/* ================= Input ================= */

static int read_key(void) {
    int key = _getch();
    if (key == 0 || key == 224) {
        _getch();
        return KEY_NONE;
    }
    return key;
}

static void handle_key(struct Player* player, struct Session* s, int key) {
    switch (key) {
    case 'w': case 'W': try_move(player, s, 0, -1); break;
    case 's': case 'S': try_move(player, s, 0, 1);  break;
    case 'a': case 'A': try_move(player, s, -1, 0); break;
    case 'd': case 'D': try_move(player, s, 1, 0);  break;
    case 'e': case 'E': eat_food(player, s);        break;
    case 'q': case 'Q': try_leave(s);               break;
    default: break;
    }
}

/* ================= Игровой цикл ================= */

static void start_floor(struct Player* player, struct Session* s) {
    struct Map* m = s->map;
    m->size = MAP_MIN_SIZE + rand() % MAP_SIZE_RANGE;
    m->grid = allocate_map(m->size);
    generate_floor(m->grid, m->size, &player->x, &player->y);

    s->tile_under = m->grid[player->y][player->x];
    m->grid[player->y][player->x] = CELL_PLAYER;

    s->entities = generate_entities(m->grid, m->size, m->floor_counter, &s->entity_count);
    s->on_floor = true;
    if (m->floor_counter > player->stats.max_floor) player->stats.max_floor = m->floor_counter;
    s->floor_start = time(NULL);
}

static void end_floor(struct Session* s) {
    free_map(s->map->grid, s->map->size);
    free_entities(s->entities);
    s->entities = NULL;
    s->entity_count = 0;
}

static void play_floor(struct Player* player, struct Session* s, HANDLE hConsole) {
    while (s->on_floor) {
        render(player, s, hConsole);              // Render
        int key = read_key();                     // Input
        if (key != KEY_NONE) {
            apply_godmode(player, s);
            handle_key(player, s, key);
            apply_godmode(player, s);
        }
    }
}

static void init_session(struct Session* s, struct Map* map, int* day, int* hour,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], const struct Config* config, const struct Player* player) {
    s->map = map;
    s->map->floor_counter = 1;
    s->entities = NULL;
    s->entity_count = 0;
    s->tile_under = CELL_EMPTY;
    s->stats.resources_mined = 0;
    s->stats.monsters_killed = 0;
    set_event(s, "Приключение началось!");
    s->fainted = false;
    s->in_dungeon = true;
    s->on_floor = false;
    s->end_day = *day;
    s->day = day;
    s->hour = hour;
    s->item_names = item_names;
    s->godmode = config->godmode;
    s->stats_backup = player->stats;
}

static void finish_adventure(struct Player* player, struct Session* s) {
    if (!s->fainted) s->end_day = *s->day;
    write_adventure_report(player->name, s->end_day, s->map->floor_counter,
        s->stats.resources_mined, s->stats.monsters_killed, player->level, s->fainted);
    if (s->godmode) player->stats = s->stats_backup;   // в godmode рекорды не сохраняются
}

static bool can_start_adventure(const struct Player* player, int hour) {
    if (player == NULL) {
        printf("\n[Ошибка] Создайте персонажа!\n");
        return false;
    }
    if (player->stamina <= 0) {
        printf("\n[Ошибка] Вы слишком устали для приключений! Нужно поспать.\n");
        return false;
    }
    if (is_night(hour)) {
        printf("\n[Ошибка] Ночью слишком опасно!\n");
        return false;
    }
    return true;
}

static void seed_generator(const struct Config* config) {
    if (config->has_seed) srand(config->seed);
    else srand((unsigned int)time(NULL));
}

void to_adventure(struct Player* player, int* current_day, int* current_hour,
    char item_names[MAX_ITEMS][MAX_NAME_LEN], const struct Config* config) {

    if (!can_start_adventure(player, *current_hour)) return;

    seed_generator(config);
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    struct Map* level_map = (struct Map*)malloc(sizeof(struct Map));
    if (level_map == NULL) {
        printf("\n[Ошибка] Не удалось выделить память под карту!\n");
        return;
    }

    struct Session session;
    init_session(&session, level_map, current_day, current_hour, item_names, config, player);
    while (session.in_dungeon) {
        start_floor(player, &session);
        play_floor(player, &session, hConsole);
        end_floor(&session);
    }

    finish_adventure(player, &session);
    printf("\nПамять структуры карты по адресу %p освобождена\n", (void*)level_map);
    free(level_map);
}