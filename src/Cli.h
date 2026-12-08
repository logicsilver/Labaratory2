#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include "Constants.h"

struct Config {
    bool godmode;
    bool has_seed;
    unsigned int seed;
    bool has_load_file;
    char load_file[MAX_PATH_LEN];
    bool has_name;
    char name[MAX_NAME_LEN];
};

enum ParseResult { PARSE_OK, PARSE_HELP, PARSE_ERROR };

enum ParseResult parse_arguments(int argc, char* argv[], struct Config* config);
void print_help(void);

#endif