#ifndef CONSTANTS_H
#define CONSTANTS_H

enum MenuOption {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER = 1,
    MENU_PLAYER_CARD = 2,
    MENU_CLOCK = 3,
    MENU_WAIT = 4,
    MENU_SLEEP = 5,
    MENU_INV_SHOW = 6,
    MENU_INV_PUT = 7,
    MENU_INV_DROP = 8,
    MENU_INV_DEDUPLICATE = 9,
    MENU_INV_SEARCH = 10,
    MENU_DIARY = 11,
    MENU_DECODE = 12,
    MENU_UNPACK_MAP = 13,
    MENU_ADVENTURE = 14,
    MENU_SAVE = 15,
    MENU_LOAD = 16,
    MENU_STATS = 17
};

#define MAX_ITEMS        12
#define MAX_NAME_LEN     64
#define MAX_LINE_LEN     512
#define MAX_UNPACKED_LEN 1024
#define MAX_RESULT_LEN   2048
#define MAX_EVENT_LEN    256


#define HOURS_PER_DAY    24
#define PERCENT_MAX      100
#define ADVENTURE_BASE_GOLD_MULT 50

enum ItemID {
    ITEM_EMPTY = 0,
    ITEM_WOOD = 1,
    ITEM_STONE = 2,
    ITEM_SEEDS = 3,
    ITEM_IRON = 4,
    ITEM_GOLD = 5,
    ITEM_HOE = 6,
    ITEM_FERTILIZER = 7,
    ITEM_WATER_CAN = 8,
    ITEM_MILK = 9,
    ITEM_APPLE = 10,
    ITEM_CARROT = 11
};

#define CELL_EMPTY    '0'
#define CELL_WALL     '#'
#define CELL_HOME     'D'
#define CELL_STAIRS   'U'
#define CELL_PLAYER   'Y'
#define CELL_APPLE    'A'
#define CELL_CARROT   'C'
#define WIND_UP       '^'
#define WIND_DOWN     'v'
#define WIND_LEFT     '<'
#define WIND_RIGHT    '>'
#define SYM_TREE      'T'
#define SYM_ROCK      'R'
#define SYM_HEAL      '+'
#define SYM_MONSTER   'M'

#define MAP_MIN_SIZE       8
#define MAP_SIZE_RANGE     20
#define WIND_PCT           5   
#define WIND_DIR_COUNT     4
#define FOOD_MIN_COUNT     2
#define FOOD_EXTRA_RANGE   2

#define WIND_MAX_STEPS     3
#define WIND_CHAIN_LIMIT   5
#define WIND_DAMAGE_NEAR   10
#define WIND_DAMAGE_MID    5
#define WIND_DAMAGE_FAR    2

#define STEP_STAMINA_COST    1
#define ACTION_STAMINA_COST  2
#define HUNGER_STEP_INTERVAL 5
#define HUNGER_PER_TICK      1
#define HUNGER_STARVE_LIMIT  20
#define STARVE_DAMAGE        1
#define MAX_HUNGER           100
#define FLOOR_STAMINA_COST   5
#define FLOOR_HUNGER_COST    5
#define FLOOR_TIME_HOURS     1
#define NIGHT_START_HOUR     2
#define NIGHT_END_HOUR       8
#define WAKE_HOUR            8
#define EVACUATION_GOLD_DIVIDER 2
#define APPLE_HUNGER         15
#define APPLE_STAMINA        5
#define CARROT_HUNGER        25
#define CARROT_STAMINA       10

#define PLAYER_START_HP      100
#define PLAYER_START_STAMINA 50
#define PLAYER_BASE_ATTACK   5
#define PLAYER_BASE_DEFENSE  2
#define PLAYER_START_LEVEL   1

#define EXP_PER_LEVEL        20   
#define EXP_PER_RESOURCE     5
#define EXP_PER_MONSTER      15
#define LEVELUP_ATTACK       1
#define LEVELUP_DEFENSE      1
#define LEVELUP_MAX_HP       10

#define TREE_PCT             5    
#define ROCK_PCT             4
#define HEAL_PCT             2
#define MONSTER_PCT          3
#define MAX_PLACE_ATTEMPTS   200
#define FLOOR_GROWTH         0.25 
#define TREE_BASE_HP         10
#define ROCK_BASE_HP         20
#define MONSTER_BASE_HP      20
#define MONSTER_BASE_ATK     6
#define MONSTER_BASE_DEF     2
#define MONSTER_BASE_GOLD    15
#define MONSTER_DROP_CHANCE  30 
#define HEAL_HP_AMOUNT       25
#define HEAL_STAMINA_AMOUNT  15

#define STATS_NO_RECORD      (-1)
#define SECONDS_PER_MINUTE   60

#define SAVE_FILE_NAME       "save.txt"
#define SAVE_MAGIC           "FARMER_SAVE_V1"

#define KEY_LEN              32
#define FORMAT_LEN           16
#define LAST_HOUR            (HOURS_PER_DAY - 1)

#define MENU_INPUT_LEN       32
#define MENU_INVALID         (-1)
#define NUMBER_BASE          10

#define MAX_PATH_LEN         260
#define FLAG_PREFIX          "--"
#define FLAG_LOAD            "--load"
#define FLAG_HELP            "--help"
#define FLAG_SEED            "--seed"
#define FLAG_GODMODE         "--godmode"
#define FLAG_NAME            "--name"
#endif