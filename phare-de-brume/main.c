#include <gb/gb.h>
#include <stdint.h>
#include <rand.h>

#define TILE_EMPTY 0u
#define TILE_WALL  1u
#define TILE_GOAL  2u
#define TILE_SW    3u
#define TILE_DOOR  4u
#define TILE_FONT  16u

#define MAP_W 20u
#define MAP_H 18u
#define MAX_LEVELS 5u

#define ST_TITLE 0u
#define ST_PLAY  1u
#define ST_WIN   2u

uint8_t game_state = ST_TITLE;
uint8_t level = 0u;
uint8_t px = 1u;
uint8_t py = 1u;
uint8_t moves = 0u;
uint8_t score = 0u;
uint8_t switches_on = 0u;
uint8_t total_switches = 0u;
uint8_t goal_unlocked = 0u;
uint8_t frame_cnt = 0u;

static uint8_t prev_keys = 0u;
static uint8_t level_score = 0u;
static uint8_t cur_map[MAP_W * MAP_H];
static uint8_t music_step = 0u;
static uint8_t music_timer = 0u;
static uint8_t sfx_timer = 0u;

static const uint8_t bg_tiles[] = {
    /* 0: EMPTY (dot) */
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 1: WALL (brick) */
    0xFF,0xFF,0x10,0x10,0x10,0x10,0xFF,0xFF,0x04,0x04,0x04,0x04,0xFF,0xFF,0x00,0x00,
    /* 2: GOAL (beacon) */
    0x3C,0x3C,0x42,0x7E,0x99,0xBD,0xA5,0xFF,0xA5,0xFF,0x99,0xBD,0x42,0x7E,0x3C,0x3C,
    /* 3: SWITCH (relay) */
    0x00,0x00,0x7E,0x00,0x42,0x7E,0x5A,0x7E,0x5A,0x7E,0x42,0x7E,0x7E,0x00,0x00,0x00,
    /* 4: DOOR (barrier) */
    0xFF,0xFF,0xDB,0xFF,0xDB,0xFF,0xFF,0xFF,0xDB,0xFF,0xDB,0xFF,0xFF,0xFF,0x00,0x00,
    /* 5..15: padding */
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    /* 16: SPACE */
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    /* 17: 0 */
    0x3C,0x3C,0x66,0x66,0x6E,0x6E,0x76,0x76,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 18: 1 */
    0x18,0x18,0x38,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x7E,0,0,0,0,
    /* 19: 2 */
    0x3C,0x3C,0x66,0x66,0x0C,0x0C,0x38,0x38,0x60,0x60,0x7E,0x7E,0,0,0,0,
    /* 20: 3 */
    0x7E,0x7E,0x0C,0x0C,0x1C,0x1C,0x06,0x06,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 21: 4 */
    0x0C,0x0C,0x1C,0x1C,0x3C,0x3C,0x6C,0x6C,0x7E,0x7E,0x0C,0x0C,0,0,0,0,
    /* 22: 5 */
    0x7E,0x7E,0x60,0x60,0x7C,0x7C,0x06,0x06,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 23: 6 */
    0x3C,0x3C,0x60,0x60,0x7C,0x7C,0x66,0x66,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 24: 7 */
    0x7E,0x7E,0x06,0x06,0x0C,0x0C,0x18,0x18,0x18,0x18,0x18,0x18,0,0,0,0,
    /* 25: 8 */
    0x3C,0x3C,0x66,0x66,0x3C,0x3C,0x66,0x66,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 26: 9 */
    0x3C,0x3C,0x66,0x66,0x3E,0x3E,0x06,0x06,0x0C,0x0C,0x38,0x38,0,0,0,0,
    /* 27: A */
    0x18,0x18,0x3C,0x3C,0x66,0x66,0x7E,0x7E,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 28: B */
    0x7C,0x7C,0x66,0x66,0x7C,0x7C,0x66,0x66,0x66,0x66,0x7C,0x7C,0,0,0,0,
    /* 29: C */
    0x3C,0x3C,0x66,0x66,0x60,0x60,0x60,0x60,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 30: D */
    0x78,0x78,0x6C,0x6C,0x66,0x66,0x66,0x66,0x6C,0x6C,0x78,0x78,0,0,0,0,
    /* 31: E */
    0x7E,0x7E,0x60,0x60,0x7C,0x7C,0x60,0x60,0x60,0x60,0x7E,0x7E,0,0,0,0,
    /* 32: F */
    0x7E,0x7E,0x60,0x60,0x7C,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0,0,0,0,
    /* 33: G */
    0x3C,0x3C,0x66,0x66,0x60,0x60,0x6E,0x6E,0x66,0x66,0x3E,0x3E,0,0,0,0,
    /* 34: H */
    0x66,0x66,0x66,0x66,0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 35: I */
    0x3C,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x3C,0,0,0,0,
    /* 36: J */
    0x1E,0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x6C,0x6C,0x6C,0x38,0x38,0,0,0,0,
    /* 37: K */
    0x66,0x66,0x6C,0x6C,0x78,0x78,0x6C,0x6C,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 38: L */
    0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x7E,0,0,0,0,
    /* 39: M */
    0x63,0x63,0x77,0x77,0x7F,0x7F,0x6B,0x6B,0x63,0x63,0x63,0x63,0,0,0,0,
    /* 40: N */
    0x66,0x66,0x76,0x76,0x7E,0x7E,0x6E,0x6E,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 41: O */
    0x3C,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 42: P */
    0x7C,0x7C,0x66,0x66,0x7C,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0,0,0,0,
    /* 43: Q */
    0x3C,0x3C,0x66,0x66,0x66,0x66,0x6A,0x6A,0x6C,0x6C,0x36,0x36,0,0,0,0,
    /* 44: R */
    0x7C,0x7C,0x66,0x66,0x7C,0x7C,0x6C,0x6C,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 45: S */
    0x3E,0x3E,0x60,0x60,0x3C,0x3C,0x06,0x06,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 46: T */
    0x7E,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0,0,0,0,
    /* 47: U */
    0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0,0,0,0,
    /* 48: V */
    0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0,0,0,0,
    /* 49: W */
    0x63,0x63,0x63,0x63,0x6B,0x6B,0x7F,0x7F,0x77,0x77,0x63,0x63,0,0,0,0,
    /* 50: X */
    0x66,0x66,0x66,0x66,0x3C,0x3C,0x3C,0x3C,0x66,0x66,0x66,0x66,0,0,0,0,
    /* 51: Y */
    0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0,0,0,0,
    /* 52: Z */
    0x7E,0x7E,0x06,0x06,0x0C,0x0C,0x38,0x38,0x60,0x60,0x7E,0x7E,0,0,0,0,
    /* 53: ! */
    0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x18,0x18,0,0,0,0,
    /* 54: : */
    0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0,0,0,0,
    /* 55: - */
    0x00,0x00,0x00,0x00,0x7E,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0,0,0,0,
    /* 56: / */
    0x06,0x06,0x0C,0x0C,0x18,0x18,0x30,0x30,0x60,0x60,0x00,0x00,0,0,0,0
};

static const uint8_t spr_tiles[] = {
    /* Sprite 0: lantern bot */
    0x18,0x18,0x3C,0x3C,0x7E,0x7E,0x5A,0x7E,0x7E,0x7E,0x3C,0x3C,0x24,0x24,0x00,0x00
};

static const uint16_t music_freqs[16] = {
    1320u, 1480u, 1660u, 1760u, 1660u, 1480u, 1320u, 1180u,
    1320u, 1560u, 1760u, 1975u, 1760u, 1560u, 1480u, 1320u
};

/* 5 niveaux de 20x16 : S relais, D porte, G phare */
static const char level_data[MAX_LEVELS][16 * 20 + 1] = {
    {
        "####################"
        "#..#...............#"
        "#..#...###...###...#"
        "#S.#...#.#...#.#...#"
        "#......#.#...#.#...#"
        "####.###.#...#.#####"
        "#........#...#.....#"
        "#.######.#####.###.#"
        "#........D.........#"
        "#.######.#####.###.#"
        "#........#...#.....#"
        "####.###.#...#.#####"
        "#........#...#...#.#"
        "#...............DG##"
        "#................#.#"
        "####################"
    },
    {
        "####################"
        "#...#..............#"
        "#...#.#####.#####..#"
        "#...#.....#.....#..#"
        "#...#.###.#.###.#..#"
        "#...#...#.#.#...#..#"
        "#.......#.#.#......#"
        "#S..#####.#####..#.#"
        "#.........D........#"
        "#.#######.#######..#"
        "#.......#.#.#......#"
        "#...###.#.#.#.###..#"
        "#...#.....#.....#..#"
        "#...#.#####.#####.##"
        "#................DG#"
        "####################"
    },
    {
        "####################"
        "#........S.........#"
        "#.#####.###.#####..#"
        "#.....#.....#......#"
        "#.###.#######.###..#"
        "#...#.....#.....#..#"
        "#.#######.#######..#"
        "#.........#........#"
        "#.###.###.#####.#..#"
        "#...#...#...D...#..#"
        "#.#####.###.###.#..#"
        "#.......#...#...#..#"
        "#.#####.#####.###..#"
        "#.................##"
        "#................DG#"
        "####################"
    },
    {
        "####################"
        "#.#................#"
        "#.#.#####.#####.##.#"
        "#.#.....#.....#.##.#"
        "#.#.###.#####.#.##.#"
        "#.#...#.......#....#"
        "#.###.#######.####.#"
        "#.....#.....#......#"
        "#.#####.###.######.#"
        "#.......#...#......#"
        "#.###.###.###.####.#"
        "#...#...#...#......#"
        "#.###.#####.######.#"
        "#.........D.......##"
        "#S...............DG#"
        "####################"
    },
    {
        "####################"
        "#.................S#"
        "#.#######.#######..#"
        "#.......#.#........#"
        "#.#####.#.#.#####..#"
        "#.....#.#.#.#......#"
        "#.###.#.#.#.#.###..#"
        "#.....#...#...#....#"
        "#.#######.#######..#"
        "#........D.........#"
        "#.###.#######.###..#"
        "#...#.....#.....#..#"
        "#.#####.#####.###..#"
        "##.................#"
        "#GD................#"
        "####################"
    }
};

static uint8_t char_to_tile(char c) {
    if (c >= '0' && c <= '9') return (uint8_t)(TILE_FONT + 1u + (uint8_t)(c - '0'));
    if (c >= 'A' && c <= 'Z') return (uint8_t)(TILE_FONT + 11u + (uint8_t)(c - 'A'));
    if (c == '!') return TILE_FONT + 37u;
    if (c == ':') return TILE_FONT + 38u;
    if (c == '-') return TILE_FONT + 39u;
    if (c == '/') return TILE_FONT + 40u;
    return TILE_FONT;
}

static void draw_text(uint8_t x, uint8_t y, const char *s) {
    uint8_t buf[20];
    uint8_t i = 0u;
    while (s[i] != '\0' && i < 20u) {
        buf[i] = char_to_tile(s[i]);
        i++;
    }
    if (i > 0u) set_bkg_tiles(x, y, i, 1u, buf);
}

static void sfx_step(void) {
    NR10_REG = 0x00u;
    NR11_REG = 0x40u;
    NR12_REG = 0x61u;
    NR13_REG = 0x80u;
    NR14_REG = 0x86u;
    sfx_timer = 4u;
}

static void sfx_switch(void) {
    NR10_REG = 0x16u;
    NR11_REG = 0x80u;
    NR12_REG = 0xA2u;
    NR13_REG = 0x40u;
    NR14_REG = 0x87u;
    sfx_timer = 10u;
}

static void sfx_win(void) {
    NR10_REG = 0x00u;
    NR11_REG = 0x80u;
    NR12_REG = 0xB2u;
    NR13_REG = 0x20u;
    NR14_REG = 0x87u;
    sfx_timer = 16u;
}

static void tick_audio(void) {
    uint16_t freq;
    if (sfx_timer > 0u) {
        sfx_timer--;
        return;
    }
    if (music_timer == 0u) {
        freq = music_freqs[music_step & 15u];
        NR21_REG = 0x80u;
        NR22_REG = 0x30u;
        NR23_REG = (uint8_t)(freq & 0xFFu);
        NR24_REG = (uint8_t)(0x80u | ((freq >> 8) & 0x07u));
        music_step++;
        music_timer = 10u;
    } else {
        music_timer--;
    }
}

static void sync_sprites(void) {
    if (game_state == ST_PLAY) {
        move_sprite(0u, (uint8_t)(px * 8u + 8u), (uint8_t)((py + 2u) * 8u + 16u));
    } else {
        move_sprite(0u, 0u, 0u);
    }
}

static void draw_hud(void) {
    uint8_t line[20];
    uint8_t i;
    for (i = 0u; i < 20u; i++) line[i] = TILE_FONT;
    set_bkg_tiles(0u, 0u, 20u, 1u, line);
    set_bkg_tiles(0u, 1u, 20u, 1u, line);

    draw_text(1u, 0u, "NIV ");
    line[0] = (uint8_t)(TILE_FONT + 2u + level);
    set_bkg_tiles(5u, 0u, 1u, 1u, line);

    draw_text(8u, 0u, "RELAIS ");
    line[0] = (uint8_t)(TILE_FONT + 1u + switches_on);
    line[1] = (uint8_t)(TILE_FONT + 40u);
    line[2] = (uint8_t)(TILE_FONT + 1u + total_switches);
    set_bkg_tiles(15u, 0u, 3u, 1u, line);

    draw_text(1u, 1u, "SCORE ");
    line[0] = (uint8_t)(TILE_FONT + 1u + (uint8_t)((score / 100u) % 10u));
    line[1] = (uint8_t)(TILE_FONT + 1u + (uint8_t)((score / 10u) % 10u));
    line[2] = (uint8_t)(TILE_FONT + 1u + (uint8_t)(score % 10u));
    set_bkg_tiles(7u, 1u, 3u, 1u, line);

    draw_text(12u, 1u, "PAS ");
    line[0] = (uint8_t)(TILE_FONT + 1u + (uint8_t)((moves / 10u) % 10u));
    line[1] = (uint8_t)(TILE_FONT + 1u + (uint8_t)(moves % 10u));
    set_bkg_tiles(16u, 1u, 2u, 1u, line);
}

static void load_level(uint8_t idx) {
    uint8_t i;
    uint16_t n;
    uint8_t row_tiles[20];
    char c;

    DISPLAY_OFF;
    level = idx;
    level_score = score;
    px = 1u;
    py = 1u;
    moves = 0u;
    switches_on = 0u;
    total_switches = 0u;
    goal_unlocked = 0u;

    for (n = 0u; n < 16u * 20u; n++) {
        c = level_data[level][n];
        if (c == '#') cur_map[n] = TILE_WALL;
        else if (c == 'G') cur_map[n] = TILE_GOAL;
        else if (c == 'S') {
            cur_map[n] = TILE_SW;
            total_switches++;
        } else if (c == 'D') cur_map[n] = TILE_DOOR;
        else cur_map[n] = TILE_EMPTY;
    }

    draw_hud();
    for (i = 0u; i < 16u; i++) {
        uint8_t x;
        for (x = 0u; x < 20u; x++) {
            row_tiles[x] = cur_map[(uint16_t)i * 20u + x];
        }
        set_bkg_tiles(0u, (uint8_t)(i + 2u), 20u, 1u, row_tiles);
    }
    game_state = ST_PLAY;
    sync_sprites();
    DISPLAY_ON;
}

static void show_title(void) {
    uint8_t empty[20];
    uint8_t i;
    DISPLAY_OFF;
    game_state = ST_TITLE;
    sync_sprites();
    for (i = 0u; i < 20u; i++) empty[i] = TILE_FONT;
    for (i = 0u; i < 18u; i++) set_bkg_tiles(0u, i, 20u, 1u, empty);

    draw_text(3u, 3u, "PHARE DE BRUME");
    draw_text(2u, 6u, "ACTIVE LE RELAIS");
    draw_text(2u, 8u, "PUIS VA AU PHARE");
    draw_text(2u, 11u, "A: RECOMMENCER");
    draw_text(3u, 14u, "APPUIE SUR START");
    DISPLAY_ON;
}

static void show_win(void) {
    uint8_t empty[20];
    uint8_t buf[3];
    uint8_t i;
    DISPLAY_OFF;
    game_state = ST_WIN;
    sync_sprites();
    for (i = 0u; i < 20u; i++) empty[i] = TILE_FONT;
    for (i = 0u; i < 18u; i++) set_bkg_tiles(0u, i, 20u, 1u, empty);

    draw_text(3u, 4u, "PHARE ALLUME!");
    draw_text(3u, 7u, "MISSION REUSSIE");
    draw_text(4u, 10u, "SCORE FINAL");
    buf[0] = (uint8_t)(TILE_FONT + 1u + (uint8_t)((score / 100u) % 10u));
    buf[1] = (uint8_t)(TILE_FONT + 1u + (uint8_t)((score / 10u) % 10u));
    buf[2] = (uint8_t)(TILE_FONT + 1u + (uint8_t)(score % 10u));
    set_bkg_tiles(8u, 12u, 3u, 1u, buf);
    draw_text(2u, 15u, "START: REJOUER");
    DISPLAY_ON;
}

static void try_move(int8_t dx, int8_t dy) {
    uint8_t nx = (uint8_t)(px + dx);
    uint8_t ny = (uint8_t)(py + dy);
    uint16_t idx;
    uint8_t t;
    uint16_t n;

    if (nx >= 20u || ny >= 16u) return;
    idx = (uint16_t)ny * 20u + nx;
    t = cur_map[idx];
    if (t == TILE_WALL || t == TILE_DOOR) return;

    px = nx;
    py = ny;
    moves++;
    sfx_step();

    if (t == TILE_SW) {
        cur_map[idx] = TILE_EMPTY;
        t = TILE_EMPTY;
        set_bkg_tiles(px, (uint8_t)(py + 2u), 1u, 1u, &t);
        switches_on++;
        score += 20u;
        sfx_switch();
        if (switches_on >= total_switches && goal_unlocked == 0u) {
            goal_unlocked = 1u;
            for (n = 0u; n < 16u * 20u; n++) {
                if (cur_map[n] == TILE_DOOR) {
                    uint8_t dx2 = (uint8_t)(n % 20u);
                    uint8_t dy2 = (uint8_t)(n / 20u);
                    uint8_t e = TILE_EMPTY;
                    cur_map[n] = TILE_EMPTY;
                    set_bkg_tiles(dx2, (uint8_t)(dy2 + 2u), 1u, 1u, &e);
                }
            }
        }
    } else if (t == TILE_GOAL && goal_unlocked != 0u) {
        score += 30u;
        sfx_win();
        if ((uint8_t)(level + 1u) < MAX_LEVELS) {
            load_level((uint8_t)(level + 1u));
        } else {
            show_win();
        }
        return;
    }

    draw_hud();
    sync_sprites();
}

void main(void) {
    uint8_t keys;
    uint8_t pressed;

    NR52_REG = 0x80u;
    NR50_REG = 0x77u;
    NR51_REG = 0xFFu;

    DISPLAY_OFF;
    BGP_REG = 0xE4u;
    OBP0_REG = 0xE4u;
    set_bkg_data(0u, 57u, bg_tiles);
    set_sprite_data(0u, 1u, spr_tiles);
    SPRITES_8x8;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;

    show_title();

    while (1) {
        vsync();
        frame_cnt++;
        tick_audio();

        keys = joypad();
        pressed = (uint8_t)(keys & (uint8_t)(~prev_keys));
        prev_keys = keys;

        if (game_state == ST_TITLE) {
            if (pressed & J_START) {
                score = 0u;
                load_level(0u);
            }
        } else if (game_state == ST_PLAY) {
            if (pressed & J_A) {
                score = level_score;
                load_level(level);
            } else if (pressed & J_RIGHT) {
                try_move(1, 0);
            } else if (pressed & J_LEFT) {
                try_move(-1, 0);
            } else if (pressed & J_DOWN) {
                try_move(0, 1);
            } else if (pressed & J_UP) {
                try_move(0, -1);
            }
        } else if (game_state == ST_WIN) {
            if (pressed & J_START) {
                score = 0u;
                show_title();
            }
        }
    }
}
