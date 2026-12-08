#include "Cli.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void init_config(struct Config* config) {
    config->godmode = false;
    config->has_seed = false;
    config->seed = 0;
    config->has_load_file = false;
    config->load_file[0] = '\0';
    config->has_name = false;
    config->name[0] = '\0';
}

void print_help(void) {
    printf("\nИспользование: game [файл_сохранения] [ключи]\n\n");
    printf("Ключи (можно в любом порядке):\n");
    printf("  %s <файл>   загрузить указанное сохранение\n", FLAG_LOAD);
    printf("  %s <число>  зафиксировать зерно генератора карт\n", FLAG_SEED);
    printf("  %s          режим отладки: бесконечные HP и выносливость, рекорды и сохранение отключены\n", FLAG_GODMODE);
    printf("  %s <имя>    имя персонажа (без пробелов), создаётся сразу при запуске\n", FLAG_NAME);
    printf("  %s              показать эту справку и выйти\n\n", FLAG_HELP);
    printf("Имя файла без ключа тоже считается файлом для загрузки: game save.txt\n");
}

static const char* take_value(int argc, char* argv[], int* index, const char* flag) {
    if (*index + 1 >= argc) {
        printf("Ошибка: после %s нужно указать значение.\n", flag);
        return NULL;
    }
    (*index)++;
    return argv[*index];
}

static bool set_load_file(struct Config* config, const char* path) {
    if (strlen(path) >= MAX_PATH_LEN) {
        printf("Ошибка: слишком длинное имя файла.\n");
        return false;
    }
    snprintf(config->load_file, MAX_PATH_LEN, "%s", path);
    config->has_load_file = true;
    return true;
}

static bool set_name(struct Config* config, const char* name) {
    if (name[0] == '\0' || strlen(name) >= MAX_NAME_LEN) {
        printf("Ошибка: имя пустое или слишком длинное.\n");
        return false;
    }
    if (strchr(name, ' ') != NULL) {
        printf("Ошибка: имя не должно содержать пробелов.\n");
        return false;
    }
    snprintf(config->name, MAX_NAME_LEN, "%s", name);
    config->has_name = true;
    return true;
}

static bool set_seed(struct Config* config, const char* text) {
    char* end;
    long value = strtol(text, &end, NUMBER_BASE);
    if (end == text || *end != '\0' || value < 0) {
        printf("Ошибка: %s ожидает неотрицательное число.\n", FLAG_SEED);
        return false;
    }
    config->seed = (unsigned int)value;
    config->has_seed = true;
    return true;
}

static bool is_flag(const char* arg) {
    return strncmp(arg, FLAG_PREFIX, strlen(FLAG_PREFIX)) == 0;
}

static bool apply_argument(int argc, char* argv[], int* index, struct Config* config) {
    const char* arg = argv[*index];

    if (strcmp(arg, FLAG_GODMODE) == 0) {
        config->godmode = true;
        return true;
    }
    if (strcmp(arg, FLAG_LOAD) == 0 || strcmp(arg, FLAG_SEED) == 0 || strcmp(arg, FLAG_NAME) == 0) {
        const char* value = take_value(argc, argv, index, arg);
        if (value == NULL) return false;
        if (strcmp(arg, FLAG_LOAD) == 0) return set_load_file(config, value);
        if (strcmp(arg, FLAG_SEED) == 0) return set_seed(config, value);
        return set_name(config, value);
    }
    if (is_flag(arg)) {
        printf("Ошибка: неизвестный ключ %s.\n", arg);
        return false;
    }
    return set_load_file(config, arg);
}

enum ParseResult parse_arguments(int argc, char* argv[], struct Config* config) {
    init_config(config);
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], FLAG_HELP) == 0) return PARSE_HELP;
        if (!apply_argument(argc, argv, &i, config)) return PARSE_ERROR;
    }
    return PARSE_OK;
}