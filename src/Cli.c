#include "Cli.h"
#include <stdio.h>
#include <string.h>

static void init_config(struct Config* config) {
    config->has_load_file = false;
    config->load_file[0] = '\0';
}

void print_help(void) {
    printf("\nИспользование: game [файл_сохранения] [ключи]\n\n");
    printf("Ключи (можно в любом порядке):\n");
    printf("  %s <файл>   загрузить указанное сохранение\n", FLAG_LOAD);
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

static bool is_flag(const char* arg) {
    return strncmp(arg, FLAG_PREFIX, strlen(FLAG_PREFIX)) == 0;
}

static bool apply_argument(int argc, char* argv[], int* index, struct Config* config) {
    const char* arg = argv[*index];

    if (strcmp(arg, FLAG_LOAD) == 0) {
        const char* value = take_value(argc, argv, index, arg);
        if (value == NULL) return false;
        return set_load_file(config, value);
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