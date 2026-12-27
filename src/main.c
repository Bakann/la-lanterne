// La Lanterne : un petit jeu d'exploration pour Game Boy (DMG).
// Décors, dialogues et musique viennent de assets/ (voir README).
#include <gb/gb.h>
#include <stdint.h>
#include "assets.h"

// --- palettes : la nuit décale chaque teinte d'un cran vers le noir -------
#define PAL_DAY   0xE4
#define PAL_NIGHT 0xF9
#define PAL_SPR   0xE0   // 1 = blanc, 2 = foncé, 3 = noir

#define BOX_Y 104        // la boîte de dialogue occupe le bas de l'écran

enum { DOWN, UP, LEFT, RIGHT };

// État de la partie (non static : les tests lisent ces variables)
uint8_t room, px, py, dir, talking;
uint8_t flies;           // lucioles trouvées
uint8_t bush_done, wild_done, has_fish, fish_given, lit;

static uint8_t step_t, tick, keys, old_keys, pal;
static uint8_t fly_x, fly_y, fly_t;

#define PRESSED(k) ((keys & (k)) && !(old_keys & (k)))

// --- musique et bruitages, appelés à chaque image par l'interruption ------
static const uint16_t *mel, *bas;
static uint8_t song_len, song_speed, song_pos, song_t, music_on;
static uint8_t sfx_n, sfx_t;
static uint16_t sfx_f;

static void sound_vbl(void) {
    uint16_t n;
    if (sfx_n) {                       // petit arpège montant sur le canal 1
        if (sfx_t == 0) {
            NR10_REG = 0; NR11_REG = 0x80; NR12_REG = 0xA2;
            NR13_REG = (uint8_t)sfx_f; NR14_REG = 0x80 | (uint8_t)(sfx_f >> 8);
            sfx_f += (2048u - sfx_f) >> 2;
            sfx_n--; sfx_t = 5;
        } else sfx_t--;
    }
    if (!music_on) return;
    if (song_t) { song_t--; return; }
    song_t = song_speed;
    n = mel[song_pos];
    if (n == 0) NR22_REG = 0;
    else if (n != 0xFFFF) {
        NR21_REG = 0x80; NR22_REG = 0x75;
        NR23_REG = (uint8_t)n; NR24_REG = 0x80 | (uint8_t)(n >> 8);
    }
    n = bas[song_pos];
    if (n == 0) NR32_REG = 0;
    else if (n != 0xFFFF) {
        NR30_REG = 0x80; NR32_REG = 0x40;
        NR33_REG = (uint8_t)n; NR34_REG = 0x80 | (uint8_t)(n >> 8);
    }
    if (++song_pos == song_len) song_pos = 0;
}

static void play(uint8_t day) {
    CRITICAL {
        if (day) { mel = mel_jour; bas = bas_jour; song_len = LEN_JOUR; song_speed = SPEED_JOUR; }
        else     { mel = mel_nuit; bas = bas_nuit; song_len = LEN_NUIT; song_speed = SPEED_NUIT; }
        song_pos = 0; song_t = 0; music_on = 1;
    }
}

static void sfx_found(void) { CRITICAL { sfx_f = 1546; sfx_t = 0; sfx_n = 5; } }
static void sfx_blip(void)  { NR41_REG = 0x3C; NR42_REG = 0x41; NR43_REG = 0x21; NR44_REG = 0xC0; }

static void sound_init(void) {
    static const uint8_t tri[16] = {0x01,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF,
                                    0xFE,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10};
    uint8_t i;
    NR52_REG = 0x80; NR50_REG = 0x55; NR51_REG = 0xFF;
    NR30_REG = 0;
    for (i = 0; i != 16; i++) ((volatile uint8_t *)0xFF30)[i] = tri[i];
    CRITICAL { add_VBL(sound_vbl); }
}

// --- affichage ---------------------------------------------------------------
static void wait(uint8_t n) { while (n--) vsync(); }

static void fade_out(void) {
    BGP_REG = PAL_NIGHT; wait(4); BGP_REG = 0xFE; wait(4); BGP_REG = 0xFF; OBP0_REG = 0xFF; wait(4);
}
static void fade_in(void) {
    BGP_REG = 0xFE; wait(4); BGP_REG = PAL_NIGHT; OBP0_REG = PAL_SPR; wait(4); BGP_REG = pal;
}

static void put_meta(uint8_t cx, uint8_t cy, uint8_t m) {
    uint8_t t[4], i, b = T_META + (m << 2);
    for (i = 0; i != 4; i++) t[i] = b + i;
    set_bkg_tiles(cx << 1, cy << 1, 2, 2, t);
}

static uint8_t meta_at(uint8_t x, uint8_t y) {
    return rooms[(uint16_t)room * 90u + (y >> 4) * 10u + (x >> 4)];
}

static void draw_room(void) {
    uint8_t x, y, m;
    const uint8_t *p = rooms + (uint16_t)room * 90u;
    for (y = 0; y != 9; y++)
        for (x = 0; x != 10; x++) {
            m = *p++;
            if (m == M_LAMP && lit) m = M_LAMP_ON;
            put_meta(x, y, m);
        }
}

static void put_sprite(uint8_t n, uint8_t x, uint8_t y, uint8_t s, uint8_t flip) {
    n <<= 1;
    // pendant un dialogue, on cache ce qui passerait devant la boîte
    if (talking && y > BOX_Y - 16) { hide_sprite(n); hide_sprite(n + 1); return; }
    set_sprite_tile(n, flip ? s + 2 : s);
    set_sprite_tile(n + 1, flip ? s : s + 2);
    set_sprite_prop(n, flip ? S_FLIPX : 0);
    set_sprite_prop(n + 1, flip ? S_FLIPX : 0);
    move_sprite(n, x + 8, y + 16);
    move_sprite(n + 1, x + 16, y + 16);
}
static void no_sprite(uint8_t n) { n <<= 1; hide_sprite(n); hide_sprite(n + 1); }

// Personnage fixe de chaque salle : Basile au jardin, le chat au phare
static uint8_t npc_x, npc_y, npc_s;
static void set_npc(void) {
    npc_s = 0xFF;
    if (room == ROOM_JARDIN) { npc_x = 96; npc_y = 44; npc_s = S_BASILE; }
    else if (room == ROOM_PHARE) { npc_x = 112; npc_y = 64; npc_s = S_CHAT; }
}

static void draw_sprites(void) {
    uint8_t s, f = 0, w = (step_t >> 3) & 1;
    if (dir == DOWN)    { s = S_LUCIE_BAS;  f = w; }
    else if (dir == UP) { s = S_LUCIE_HAUT; f = w; }
    else                { s = w ? S_LUCIE_COTE2 : S_LUCIE_COTE1; f = (dir == LEFT); }
    put_sprite(0, px, py, s, f);

    if (npc_s != 0xFF) put_sprite(1, npc_x, npc_y, npc_s, 0); else no_sprite(1);

    s = (tick & 16) ? S_LUCIOLE1 : S_LUCIOLE2;
    if (room == ROOM_JARDIN && !wild_done) put_sprite(2, fly_x, fly_y, s, 0);
    else if (room == ROOM_PLAGE && !bush_done && (tick & 64)) put_sprite(2, 16, 92, s, 0);
    else if (room == ROOM_PHARE && !fish_given && (tick & 32)) put_sprite(2, 104, 70, s, 0);
    else no_sprite(2);
}

static void animate(void) {
    tick++;
    if ((tick & 31) == 0)
        set_bkg_data((uint8_t)(T_META + (M_WATER << 2)), 4, (tick & 32) ? water2 : water1);
}

// La luciole libre dessine un losange au-dessus du jardin
static void move_firefly(void) {
    if (++fly_t & 1) return;
    if (fly_t & 128) { fly_x--; } else { fly_x++; }
    if ((fly_t + 64) & 128) { fly_y--; } else { fly_y++; }
}

// --- dialogues ------------------------------------------------------------------
static void clear_box(void) {
    fill_win_rect(1, 1, 18, 3, CH_SPACE);
}
static void draw_box(void) {
    fill_win_rect(1, 0, 18, 1, T_BOX + 4); fill_win_rect(1, 4, 18, 1, T_BOX + 5);
    fill_win_rect(0, 1, 1, 3, T_BOX + 6);  fill_win_rect(19, 1, 1, 3, T_BOX + 7);
    set_win_tile_xy(0, 0, T_BOX);     set_win_tile_xy(19, 0, T_BOX + 1);
    set_win_tile_xy(0, 4, T_BOX + 2); set_win_tile_xy(19, 4, T_BOX + 3);
    clear_box();
}

static void frame(void) { vsync(); animate(); old_keys = keys; keys = joypad(); }

static void wait_a(void) {
    do {
        frame();
        draw_sprites();
        set_win_tile_xy(18, 4, (tick & 16) ? T_BOX + 8 : T_BOX + 5);
    } while (!PRESSED(J_A | J_B | J_START));
    set_win_tile_xy(18, 4, T_BOX + 5);
}

static void say(const uint8_t *t) {
    uint8_t x = 1, y = 1, c;
    talking = 1; step_t = 0;
    draw_box(); draw_sprites();
    move_win(7, BOX_Y); SHOW_WIN;
    while ((c = *t++) != TX_END) {
        if (c == TX_NL) { x = 1; y++; }
        else if (c == TX_PAGE) { wait_a(); clear_box(); x = 1; y = 1; }
        else {
            set_win_tile_xy(x++, y, c);
            if (c != CH_SPACE && (x & 1)) sfx_blip();
            frame(); draw_sprites();
            if (!(keys & (J_A | J_B))) { frame(); draw_sprites(); }   // A accélère
        }
    }
    wait_a();
    HIDE_WIN; talking = 0;
    draw_sprites();
}

// --- déplacements ------------------------------------------------------------------
static uint8_t hits_npc(uint8_t x, uint8_t y) {     // rectangle des pieds contre le PNJ
    if (npc_s == 0xFF) return 0;
    return (x + 12 > npc_x + 1) && (x + 3 < npc_x + 15) && (y + 15 > npc_y + 6) && (y + 9 < npc_y + 16);
}
static uint8_t blocked(uint8_t x, uint8_t y) {
    if (meta_solid[meta_at(x + 3, y + 9)] || meta_solid[meta_at(x + 12, y + 9)] ||
        meta_solid[meta_at(x + 3, y + 15)] || meta_solid[meta_at(x + 12, y + 15)]) return 1;
    return hits_npc(x, y);
}

static void enter(uint8_t r, uint8_t x, uint8_t y) {
    fade_out();
    room = r; px = x; py = y; step_t = 0;
    set_npc();
    HIDE_SPRITES;
    draw_room(); draw_sprites();
    SHOW_SPRITES;
    fade_in();
}

static void walk(void) {
    uint8_t nx = px, ny = py;
    if (keys & J_LEFT)       { nx--; dir = LEFT; }
    else if (keys & J_RIGHT) { nx++; dir = RIGHT; }
    else if (keys & J_UP)    { ny--; dir = UP; }
    else if (keys & J_DOWN)  { ny++; dir = DOWN; }
    else { step_t = 0; return; }
    step_t++;

    // sorties
    if (room == ROOM_JARDIN && nx > 144) { enter(ROOM_PLAGE, 2, py); return; }
    if (room == ROOM_PLAGE && nx == 0)   { enter(ROOM_JARDIN, 142, py); return; }
    if (room == ROOM_PLAGE && dir == UP && py <= 56 && px > 82 && px < 94) {   // porte du phare
        enter(ROOM_PHARE, 64, 116); return;
    }
    if (room == ROOM_PHARE && ny > 124) { dir = DOWN; enter(ROOM_PLAGE, 88, 60); return; }

    if (!blocked(nx, ny)) { px = nx; py = ny; }
}

// --- énigmes ---------------------------------------------------------------------
static void found(void) {
    flies++;
    sfx_found();
    say(flies == 1 ? txt_luciole_1 : flies == 2 ? txt_luciole_2 : txt_luciole_3);
}

static void ending(void) {
    uint8_t i;
    say(txt_lanterne_allume);
    lit = 1; music_on = 0; NR22_REG = 0; NR32_REG = 0;
    draw_room();
    sfx_found();
    for (i = 0; i != 6; i++) { BGP_REG = 0x00; wait(3); BGP_REG = PAL_NIGHT; wait(9 - i); }
    pal = PAL_DAY; BGP_REG = pal;
    wait(40);
    dir = DOWN;
    enter(ROOM_PLAGE, 88, 72);
    play(1);
    wait(40);
    say(txt_fin);
}

static void interact(void) {
    uint8_t x = px + 8, y = py + 12, m;
    if (dir == LEFT) x -= 12; else if (dir == RIGHT) x += 12;
    else if (dir == UP) y -= 12; else y += 10;

    if (npc_s != 0xFF && x + 4 > npc_x && x < npc_x + 20 && y + 4 > npc_y && y < npc_y + 20) {
        if (npc_s == S_BASILE)
            say(lit ? txt_basile_fin : flies == 3 ? txt_basile_pret : txt_basile_attente);
        else if (fish_given) say(txt_chat_fin);
        else if (has_fish) { say(txt_chat_poisson); fish_given = 1; found(); }
        else say(txt_chat);
        return;
    }
    m = meta_at(x, y);
    if (m == M_SIGN) say(txt_panneau);
    else if (m == M_BUSH) {
        if (room == ROOM_PLAGE && !bush_done) { say(txt_buisson); bush_done = 1; found(); }
        else say(txt_buisson_vide);
    } else if (m == M_BUCKET) {
        if (has_fish) say(txt_seau_vide);
        else { has_fish = 1; sfx_found(); say(txt_seau); }
    } else if (m == M_LAMP) {
        if (lit) say(txt_lanterne_fin);
        else if (flies == 3) ending();
        else say(txt_lanterne);
    }
}

static void touch_firefly(void) {
    if (room != ROOM_JARDIN || wild_done) return;
    if (px + 12 > fly_x + 2 && px < fly_x + 12 && py + 16 > fly_y + 2 && py < fly_y + 12) {
        wild_done = 1; found();
    }
}

// --- écran titre --------------------------------------------------------------------
static void title(void) {
    uint8_t i, t[4], j;
    room = ROOM_PLAGE;
    fill_bkg_rect(0, 0, 20, 18, CH_SPACE);
    for (i = 0; i != 10; i++) { put_meta(i, 7, i == 4 || i == 5 ? M_GRASS : M_WATER); put_meta(i, 8, M_WATER); }
    for (i = 0; i != 8; i++) put_meta(4 + (i & 1), 3 + (i >> 1), M_TOWER + i);
    for (i = 0; i != 2; i++) { for (j = 0; j != 4; j++) t[j] = title_la[i] + j; set_bkg_tiles(8 + (i << 1), 0, 2, 2, t); }
    for (i = 0; i != 8; i++) { for (j = 0; j != 4; j++) t[j] = title_lanterne[i] + j; set_bkg_tiles(2 + (i << 1), 2, 2, 2, t); }
    set_bkg_tiles((20 - LBL_SUB_LEN) >> 1, 4, LBL_SUB_LEN, 1, lbl_sub);
    fade_in();
    do {
        frame();
        if (tick & 32) set_bkg_tiles((20 - LBL_PRESS_LEN) >> 1, 16, LBL_PRESS_LEN, 1, lbl_press);
        else { put_meta(1, 8, M_WATER); for (i = 2; i != 9; i++) put_meta(i, 8, M_WATER); }
    } while (!PRESSED(J_START | J_A));
    sfx_found();
}

void main(void) {
    DISPLAY_OFF;
    BGP_REG = 0xFF; OBP0_REG = 0xFF;
    SPRITES_8x16;
    set_bkg_data(0, BG_COUNT, bg_tiles);
    set_sprite_data(0, SPR_COUNT, spr_tiles);
    sound_init();
    SHOW_BKG; HIDE_WIN; SHOW_SPRITES;
    pal = PAL_NIGHT;
    DISPLAY_ON;

    play(0);
    title();

    fly_x = 40; fly_y = 70; tick = 0; dir = UP;
    enter(ROOM_JARDIN, 72, 60);
    dir = RIGHT;
    say(txt_intro);

    while (1) {
        frame();
        if (room == ROOM_JARDIN && !wild_done) move_firefly();
        walk();
        touch_firefly();
        if (PRESSED(J_A)) interact();
        draw_sprites();
    }
}
