#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdbool.h>
#include <Windows.h>
#include <locale.h>

#include "Constants.h"
#include "Utf8Util.h"
#include "Utils.h"
#include "TimeLogic.h"
#include "Inventory.h"
#include "FileManager.h"
#include "Adventure.h"
#include "Player.h"
#include "Save.h"
#include "Cli.h"

static const char* save_path(const struct Config* config) {
    return config->has_load_file ? config->load_file : SAVE_FILE_NAME;
}






void print_menu(struct Player* player) {
    if (player != NULL) {
        printf("\n==== ФЕРМА : %s ====\n", player->name);
    }
    else {
        printf("\n==== ФЕРМА ====\n");
    }
    printf("   [0] - Выход\n");
    printf("   [1] - Создать / пересоздать персонажа\n");
    printf("   [2] - Карточка персонажа\n");
    printf("   [3] - Посмотреть на часы\n");
    printf("   [4] - Пропустить время (Ждать)\n");
    printf("   [5] - Отдых (Лечь спать)\n");
    printf("   [6] - Просмотреть инвентарь\n");
    printf("   [7] - Положить предмет в слот\n");
    printf("   [8] - Выбросить предмет\n");
    printf("   [9] - Устранение дубликатов\n");
    printf("   [10] - Поиск предмета в рюкзаке по названию\n");
    printf("   [11] - Записать состояние в дневник фермера\n");
    printf("   [12] - Расшифровать старые записи\n");
    printf("   [13] - Распаковать карту фермы (Вариант 10)\n");
    printf("   [14] - Отправиться в приключение\n");
    printf("   [S] - Сохранить персонажа\n");
    printf("   [L] - Импортировать персонажа\n");
    printf("   [P] - Вывести меню общей статистики\n");
    printf("\nВведите пункт -> ");
}

static void menu_save(struct Player* player, int day, int hour, const struct Config* config) {
    if (player == NULL) {
        printf("\n[Ошибка] Персонаж не создан!\n");
        return;
    }

    if (config->godmode) {
        printf("\n[Godmode] В режиме отладки сохранение отключено.\n");
        return;
    }

    if (save_player(player, day, hour, save_path(config))) {
        printf("\nПерсонаж %s сохранён в %s!\n", player->name, save_path(config));
    }
}

static struct Player* menu_load(struct Player* player, int* day, int* hour, const struct Config* config) {
    struct Player* loaded = load_player(save_path(config), day, hour);
    if (loaded == NULL) return player;

    free_player(player);
    printf("\nПерсонаж %s загружен из %s!\n", loaded->name, save_path(config));
    return loaded;
}


static struct Player* startup_player(const struct Config* config, int* day, int* hour) {
    struct Player* player = NULL;

    if (config->has_load_file) {
        player = load_player(config->load_file, day, hour);
        if (player != NULL) {
            printf("\nПерсонаж %s загружен из %s!\n", player->name, config->load_file);
            return player;
        }
        printf("Игра запущена без загруженного персонажа.\n");
    }
    if (config->has_name) {
        player = create_player(NULL, config->name);
    }
    return player;
}


int main(int argc, char* argv[]) {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF8");

    struct Config config;
    enum ParseResult parsed = parse_arguments(argc, argv, &config);
    if (parsed == PARSE_HELP) {
        print_help();
        return 0;
    }
    if (parsed == PARSE_ERROR) {
        printf("Запустите игру с ключом %s, чтобы увидеть справку.\n", FLAG_HELP);
        return 1;
    }

    char item_names[MAX_ITEMS][MAX_NAME_LEN] = { 0 };

    bool run = true;
    int current_day = 1;
    int current_hour = 8;

    struct Player* player = startup_player(&config, &current_day, &current_hour);

    while (run) {
        print_menu(player);
        int choice = get_menu_choice();

        switch (choice) {
        case 0:
            printf("\n[Выполняется выход...]\n");
            free_player(player); 
            run = false;
            break;
        case 1:
            player = create_player(player, config.has_name ? config.name : NULL);
            break;
        case 2:
            show_player_card(player, current_day, current_hour, item_names);
            break;
        case 3:
            show_clock(current_day, current_hour);
            break;
        case 4:
            fast_forward_time(&current_day, &current_hour);
            break;
        case 5:
            sleep_player(player, &current_day, &current_hour);
            break;
        case 6:
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else print_inventory(player->inventory, item_names);
            break;
        case 7:
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else put_item(player->inventory);
            break;
        case 8:
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else drop_item(player->inventory);
            break;
        case 9:
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else remove_duplicates(player->inventory);
            break;
        case 10: 
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else find_item(player->inventory, item_names);
            break;
        case 11:
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else write_diary(player->name, current_day, current_hour, player->inventory, item_names);
            break;
        case 12: 
            if (player == NULL) printf("\n[Ошибка] Персонаж не создан!\n");
            else decode_notes(player->name, current_day, player->inventory, item_names);
            break;
        case 13:
            output_map();
            break;
        case 14:
            to_adventure(player, &current_day, &current_hour, item_names, &config);
            break;
        case 15:
            menu_save(player, current_day, current_hour, &config);
            break;
        case 16:
            player = menu_load(player, &current_day, &current_hour, &config);
            break;
        case 17:
            show_stats(player);
            break;
        default:
            printf("\nНеверный пункт меню, попробуйте еще раз!\n");
            break;
        }
    }
    return 0;
}