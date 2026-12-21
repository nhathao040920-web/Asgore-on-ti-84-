#ifndef ASGORE_TYPES_H
#define ASGORE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* Fixed-point Q8.8 math (32-bit signed so 0..320 coords never overflow) */
typedef int32_t fx16_t;
#define FX(x)       ((fx16_t)((x) * 256))
#define FX_INT(v)   ((int16_t)((v) >> 8))
#define FX_MUL(a,b) ((fx16_t)(((int32_t)(a) * (int32_t)(b)) >> 8))

#define SCREEN_W 320
#define SCREEN_H 240
#define MAX_BULLETS 72
#define MAX_ITEMS 7

/* Palette color indices (matches asgore_palette[] in sprites.c) */
#define COL_TRANSP_KEY     0
#define COL_VOID_BLACK     1
#define COL_PURE_WHITE     2
#define COL_SOUL_RED       3
#define COL_DARK_RED       4
#define COL_MENU_AMBER     5
#define COL_MENU_YELLOW    6
#define COL_HP_RED         7
#define COL_TARGET_GREEN   8
#define COL_TARGET_DKGREEN 9
#define COL_TARGET_YELLOW  10
#define COL_TARGET_RED     11
#define COL_ORANGE_ATK     12
#define COL_ORANGE_GLOW    13
#define COL_CYAN_ATK       14
#define COL_CYAN_GLOW      15
#define COL_ARENA_TOP      16
#define COL_ARENA_MID1     17
#define COL_ARENA_MID2     18
#define COL_ARENA_MID3     19
#define COL_ARENA_MID4     20
#define COL_ARENA_BOT      21
#define COL_EMBER_DIM      22
#define COL_EMBER_BRIGHT   23
#define COL_EMBER_HOT      24
#define COL_BOSS_HP_BG     25
#define COL_GRAY_MID       26
#define COL_GRAY_LIGHT     27
#define COL_WARN_RED       28
#define COL_FLAME_CORE     29
#define COL_SLASH_CORE     30
#define COL_DARK_NAVY      31

typedef enum {
    PHASE_TITLE = 0,
    PHASE_INTRO_TEXT,
    PHASE_INTRO_SPEECH,
    PHASE_INTRO_SHATTER,
    PHASE_MENU,
    PHASE_ACT_MENU,
    PHASE_ITEM_MENU,
    PHASE_DIALOGUE,
    PHASE_FIGHT_BAR,
    PHASE_FIGHT_SLASH,
    PHASE_ENEMY_ATTACK,
    PHASE_DEFEAT_SPEECH,
    PHASE_FINAL_CHOICE,
    PHASE_MERCY_ENDING,
    PHASE_FIGHT_ENDING,
    PHASE_VICTORY,
    PHASE_GAME_OVER
} GamePhase;

typedef enum {
    BULLET_FIRE = 0,
    BULLET_RING = 1
} BulletKind;

typedef struct {
    bool active;
    BulletKind kind;
    fx16_t x, y;
    fx16_t vx, vy;
    uint8_t angle;     /* 0..255 circle angle for closing ring */
    fx16_t radius;     /* Distance from box center for closing ring */
    uint8_t age;
} Bullet;

typedef struct {
    const char *name;
    int8_t heal;
    bool is_bisicle;
} Item;

typedef struct {
    GamePhase phase;
    uint16_t tick;
    uint16_t phase_timer;

    /* Player stats */
    int8_t player_hp;
    int8_t player_max_hp;
    fx16_t soul_x, soul_y;
    bool soul_moving;
    uint8_t invuln_timer;

    /* Boss stats */
    int16_t boss_hp;
    int16_t boss_max_hp;
    int16_t boss_display_hp;
    uint8_t turn;
    uint8_t talk_count;
    bool debuffed;
    bool mercy_broken;
    uint8_t ending_kind; /* 0=none, 1=mercy, 2=fight */

    /* UI & combat box */
    int16_t box_x, box_y, box_w, box_h;
    int16_t tbox_x, tbox_y, tbox_w, tbox_h;
    uint8_t menu_idx;
    uint8_t sub_idx;
    uint8_t final_idx;
    uint8_t inv_count;
    uint8_t item_page;
    Item inv[MAX_ITEMS];

    /* Accessibility / tuning */
    bool godmode;
    uint8_t speed_pct; /* 50, 65, 75 (default), 100 */

    /* Attack pattern state */
    uint8_t attack_idx;
    uint16_t attack_timer;
    uint16_t attack_duration;
    int16_t hand_lx, hand_ly, hand_rx, hand_ry;
    uint8_t wall_side;   /* 0=left, 1=right */
    uint8_t wall_state;  /* 0=warning, 1=fire */
    uint16_t wall_timer;
    bool ring_spawned;

    /* Trident Orange/Cyan sequence */
    uint8_t trident_seq[3];
    uint8_t trident_len;
    uint8_t trident_stage; /* 0=telegraph, 1=pause, 2=slash */
    uint8_t trident_step;
    uint16_t trident_timer;
    uint8_t trident_flash;  /* 0=none, 1=orange, 2=cyan */
    uint8_t trident_active; /* 0=none, 1=orange, 2=cyan */
    bool trident_hit;

    /* Fight bar / feedback */
    fx16_t bar_x;
    int16_t pending_dmg;
    int16_t dmg_popup;
    uint8_t slash_timer;
    uint8_t boss_hurt_timer;
    uint8_t boss_hp_timer;
    uint8_t shake_timer;

    Bullet bullets[MAX_BULLETS];
} GameState;

#endif /* ASGORE_TYPES_H */
