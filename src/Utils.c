#include "Utils.h"
#include "Constants.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

int get_safe_int(void) {
    int value;
    while (scanf("%d", &value) != 1) {
        printf("Ошибка. Введено не число. Повторите ввод -> ");
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    return value;
}


static int letter_to_menu_code(const char* text) {
    if (text[0] == '\0' || text[1] != '\0') return MENU_INVALID;
    switch (tolower((unsigned char)text[0])) {
    case 's': return MENU_SAVE;
    case 'l': return MENU_LOAD;
    case 'p': return MENU_STATS;
    default:  return MENU_INVALID;
    }
}

static void discard_rest_of_line(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int get_menu_choice(void) {
    char line[MENU_INPUT_LEN];
    while (true) {
        if (fgets(line, sizeof(line), stdin) == NULL) return MENU_EXIT;
        if (strchr(line, '\n') == NULL) discard_rest_of_line();
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        int code = letter_to_menu_code(line);
        if (code != MENU_INVALID) return code;

        char* end;
        long value = strtol(line, &end, NUMBER_BASE);
        if (end != line && *end == '\0') return (int)value;
        printf("Ошибка. Введите номер пункта или букву S, L, P -> ");
    }
}