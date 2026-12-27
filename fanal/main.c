
#include <gb/gb.h>
#include <stdint.h>

/* =========================================================
   FANAL - Gardien du Phare (Game Boy DMG, GBDK-2020 / SDCC)
   ========================================================= */

#define MAP_W 10
#define MAP_H 8
#define MAP_OX 5
#define MAP_OY 5
#define NB_NIVEAUX 6

#define ETAT_TITRE 0
#define ETAT_JEU 1
#define ETAT_NIVEAU_OK 2
#define ETAT_VICTOIRE 3

/* Tuiles de decor */
#define T_VIDE 0
#define T_SOL 1
#define T_MUR 2
#define T_SOCLE 3
#define T_LANTERNE 4
#define T_ALLUMEE 5
#define T_CADRE 6
#define T_ETOILE 7
#define T_A 8
#define T_0 34
#define T_DEUXPTS 44
#define T_SLASH 45
#define T_TIRET 46
#define T_EXCLAM 47

/* Variables globales exposees pour les tests (non static, uint8_t) */
uint8_t etat_jeu = ETAT_TITRE;
uint8_t niveau = 0;
uint8_t joueur_x = 0;
uint8_t joueur_y = 0;
uint8_t feux_allumes = 0;
uint8_t feux_total = 0;
uint8_t pas = 0;
uint8_t total_pas = 0;
uint8_t son_actif = 1;

/* Etat interne du plateau */
static uint8_t plateau[MAP_H][MAP_W];
static uint8_t socles[MAP_H][MAP_W];

/* Annulation d'un coup (touche A) */
static uint8_t undo_dispo = 0;
static uint8_t undo_jx = 0;
static uint8_t undo_jy = 0;
static uint8_t undo_pousse = 0;
static uint8_t undo_lx = 0;
static uint8_t undo_ly = 0;
static uint8_t undo_lx_old = 0;
static uint8_t undo_ly_old = 0;

/* Animation et musique */
static uint8_t frame_cnt = 0;
static uint8_t musique_idx = 0;
static uint8_t musique_timer = 0;
static uint8_t trans_timer = 0;
static uint8_t prev_keys = 0;

/* ---------------------------------------------------------
   Tuiles 2bpp (48 tuiles de decor)
   --------------------------------------------------------- */
const uint8_t bkg_tiles[] = {
    /* 0: T_VIDE */
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 1: T_SOL (dalle claire avec point discret) */
    0x00,0x00,0x00,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 2: T_MUR (briques sombres) */
    0xFF,0xFF,0x81,0xFF,0x81,0xFF,0xFF,0xFF,0xFF,0xFF,0x18,0xFF,0x18,0xFF,0xFF,0xFF,
    /* 3: T_SOCLE (losange cible) */
    0x00,0x00,0x18,0x00,0x24,0x18,0x42,0x24,0x42,0x24,0x24,0x18,0x18,0x00,0x00,0x00,
    /* 4: T_LANTERNE (lanterne eteinte) */
    0x18,0x18,0x3C,0x3C,0x66,0x42,0x5A,0x42,0x5A,0x42,0x66,0x42,0x3C,0x3C,0x18,0x18,
    /* 5: T_ALLUMEE (lanterne allumee brillante) */
    0x18,0x18,0x3C,0x24,0x7E,0x42,0x7E,0x5A,0x7E,0x5A,0x7E,0x42,0x3C,0x24,0x18,0x18,
    /* 6: T_CADRE (bordure) */
    0xFF,0xFF,0xFF,0x81,0xFF,0x81,0xFF,0x81,0xFF,0x81,0xFF,0x81,0xFF,0x81,0xFF,0xFF,
    /* 7: T_ETOILE */
    0x00,0x00,0x18,0x18,0x18,0x18,0x7E,0x7E,0x7E,0x7E,0x18,0x18,0x18,0x18,0x00,0x00,

    /* 8..33: Police A-Z (1bpp converti en 2bpp couleur sombre) */
    /* A */ 0x3C,0x3C,0x66,0x66,0x66,0x66,0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,
    /* B */ 0x7C,0x7C,0x66,0x66,0x66,0x66,0x7C,0x7C,0x66,0x66,0x66,0x66,0x7C,0x7C,0x00,0x00,
    /* C */ 0x3C,0x3C,0x66,0x66,0x60,0x60,0x60,0x60,0x60,0x60,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* D */ 0x78,0x78,0x6C,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x6C,0x6C,0x78,0x78,0x00,0x00,
    /* E */ 0x7E,0x7E,0x60,0x60,0x60,0x60,0x7C,0x7C,0x60,0x60,0x60,0x60,0x7E,0x7E,0x00,0x00,
    /* F */ 0x7E,0x7E,0x60,0x60,0x60,0x60,0x7C,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x00,0x00,
    /* G */ 0x3C,0x3C,0x66,0x66,0x60,0x60,0x6E,0x6E,0x66,0x66,0x66,0x66,0x3E,0x3E,0x00,0x00,
    /* H */ 0x66,0x66,0x66,0x66,0x66,0x66,0x7E,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,
    /* I */ 0x3C,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x3C,0x00,0x00,
    /* J */ 0x1E,0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x6C,0x6C,0x6C,0x6C,0x38,0x38,0x00,0x00,
    /* K */ 0x66,0x66,0x6C,0x6C,0x78,0x78,0x70,0x70,0x78,0x78,0x6C,0x6C,0x66,0x66,0x00,0x00,
    /* L */ 0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x7E,0x00,0x00,
    /* M */ 0x63,0x63,0x77,0x77,0x7F,0x7F,0x6B,0x6B,0x63,0x63,0x63,0x63,0x63,0x63,0x00,0x00,
    /* N */ 0x66,0x66,0x76,0x76,0x7E,0x7E,0x7E,0x7E,0x6E,0x6E,0x66,0x66,0x66,0x66,0x00,0x00,
    /* O */ 0x3C,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* P */ 0x7C,0x7C,0x66,0x66,0x66,0x66,0x7C,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x00,0x00,
    /* Q */ 0x3C,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x6A,0x6A,0x6C,0x6C,0x36,0x36,0x00,0x00,
    /* R */ 0x7C,0x7C,0x66,0x66,0x66,0x66,0x7C,0x7C,0x6C,0x6C,0x66,0x66,0x66,0x66,0x00,0x00,
    /* S */ 0x3C,0x3C,0x66,0x66,0x60,0x60,0x3C,0x3C,0x06,0x06,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* T */ 0x7E,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,
    /* U */ 0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* V */ 0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x00,0x00,
    /* W */ 0x63,0x63,0x63,0x63,0x63,0x63,0x6B,0x6B,0x7F,0x7F,0x77,0x77,0x63,0x63,0x00,0x00,
    /* X */ 0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x3C,0x3C,0x66,0x66,0x66,0x66,0x00,0x00,
    /* Y */ 0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,
    /* Z */ 0x7E,0x7E,0x06,0x06,0x0C,0x0C,0x18,0x18,0x30,0x30,0x60,0x60,0x7E,0x7E,0x00,0x00,

    /* 34..43: Chiffres 0-9 */
    /* 0 */ 0x3C,0x3C,0x66,0x66,0x6E,0x6E,0x76,0x76,0x66,0x66,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* 1 */ 0x18,0x18,0x38,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x7E,0x00,0x00,
    /* 2 */ 0x3C,0x3C,0x66,0x66,0x06,0x06,0x1C,0x1C,0x30,0x30,0x60,0x60,0x7E,0x7E,0x00,0x00,
    /* 3 */ 0x3C,0x3C,0x66,0x66,0x06,0x06,0x1C,0x1C,0x06,0x06,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* 4 */ 0x0C,0x0C,0x1C,0x1C,0x3C,0x3C,0x6C,0x6C,0x7E,0x7E,0x0C,0x0C,0x0C,0x0C,0x00,0x00,
    /* 5 */ 0x7E,0x7E,0x60,0x60,0x7C,0x7C,0x06,0x06,0x06,0x06,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* 6 */ 0x3C,0x3C,0x60,0x60,0x7C,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* 7 */ 0x7E,0x7E,0x06,0x06,0x0C,0x0C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,
    /* 8 */ 0x3C,0x3C,0x66,0x66,0x66,0x66,0x3C,0x3C,0x66,0x66,0x66,0x66,0x3C,0x3C,0x00,0x00,
    /* 9 */ 0x3C,0x3C,0x66,0x66,0x66,0x66,0x3E,0x3E,0x06,0x06,0x0C,0x0C,0x38,0x38,0x00,0x00,

    /* 44: ':' */ 0x00,0x00,0x18,0x18,0x18,0x18,0x00,0x00,0x18,0x18,0x18,0x18,0x00,0x00,0x00,0x00,
    /* 45: '/' */ 0x06,0x06,0x0C,0x0C,0x18,0x18,0x18,0x18,0x30,0x30,0x60,0x60,0x00,0x00,0x00,0x00,
    /* 46: '-' */ 0x00,0x00,0x00,0x00,0x00,0x00,0x7E,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 47: '!' */ 0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x18,0x18,0x00,0x00
};

/* Sprites (gardien 2 images + flamme) */
const uint8_t spr_tiles[] = {
    /* 0: Gardien pose 1 */
    0x3C,0x3C,0x7E,0x42,0x5A,0x42,0x3C,0x3C,0x7E,0x7E,0x5A,0x7E,0x24,0x24,0x66,0x66,
    /* 1: Gardien pose 2 */
    0x00,0x00,0x3C,0x3C,0x7E,0x42,0x5A,0x42,0x3C,0x3C,0x7E,0x7E,0x5A,0x7E,0x66,0x66,
    /* 2: Flamme decor */
    0x18,0x18,0x3C,0x18,0x7E,0x3C,0x7E,0x5A,0x7E,0x5A,0x3C,0x3C,0x18,0x18,0x00,0x00
};

/* ---------------------------------------------------------
   6 niveaux originaux (10x8)
   # mur, . sol, @ joueur, $ lanterne, * socle
   --------------------------------------------------------- */
const char * const niveaux_nom[NB_NIVEAUX] = {
    "1 ENTREE",
    "2 COULOIR",
    "3 COUR",
    "4 PILIER",
    "5 RESERVE",
    "6 SOMMET"
};

const char * const niveaux_data[NB_NIVEAUX][MAP_H] = {
    {
        "##########",
        "###....###",
        "#..@.$*..#",
        "#..#..#..#",
        "#........#",
        "###....###",
        "##########",
        "##########"
    },
    {
        "##########",
        "#...##...#",
        "#.@.$..*.#",
        "#...#....#",
        "#....$...#",
        "#....*...#",
        "#........#",
        "##########"
    },
    {
        "##########",
        "#........#",
        "#..@.$...#",
        "#....#...#",
        "#..$...*.#",
        "#......*.#",
        "#........#",
        "##########"
    },
    {
        "##########",
        "#...*....#",
        "#...$....#",
        "#.*$@.$*.#",
        "#........#",
        "#..#..#..#",
        "#........#",
        "##########"
    },
    {
        "##########",
        "#........#",
        "#.@.$..*.#",
        "#..##..*.#",
        "#...$..*.#",
        "#...$....#",
        "#........#",
        "##########"
    },
    {
        "##########",
        "#..#..#..#",
        "#..*..*..#",
        "#..$..$..#",
        "#...@....#",
        "#..$..$..#",
        "#..*..*..#",
        "##########"
    }
};

/* Melodie douce (valeurs de frequence 11 bits pour Canal 2) */
const uint16_t melodie[16] = {
    1546, 1650, 1750, 1650, 1546, 1379, 1546, 0,
    1750, 1798, 1841, 1798, 1750, 1650, 1546, 0
};

/* ---------------------------------------------------------
   Audio (Canal 1 SFX, Canal 2 Musique, Canal 4 Bruit)
   --------------------------------------------------------- */
static void init_audio(void) {
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
}

static void sfx_pas(void) {
    if (!son_actif) return;
    NR41_REG = 0x05;
    NR42_REG = 0x41;
    NR43_REG = 0x31;
    NR44_REG = 0xC0;
}

static void sfx_pousse(void) {
    if (!son_actif) return;
    NR41_REG = 0x0A;
    NR42_REG = 0x72;
    NR43_REG = 0x52;
    NR44_REG = 0xC0;
}

static void sfx_allume(void) {
    if (!son_actif) return;
    NR10_REG = 0x15;
    NR11_REG = 0x80;
    NR12_REG = 0xA2;
    NR13_REG = 0x83;
    NR14_REG = 0x86;
}

static void sfx_victoire(void) {
    if (!son_actif) return;
    NR10_REG = 0x26;
    NR11_REG = 0x80;
    NR12_REG = 0xF3;
    NR13_REG = 0x00;
    NR14_REG = 0x87;
}

static void sfx_annule(void) {
    if (!son_actif) return;
    NR10_REG = 0x1D;
    NR11_REG = 0x40;
    NR12_REG = 0x71;
    NR13_REG = 0x40;
    NR14_REG = 0x85;
}

static void maj_musique(void) {
    uint16_t f;
    if (!son_actif) return;
    musique_timer++;
    if (musique_timer < 18) return;
    musique_timer = 0;
    f = melodie[musique_idx];
    musique_idx = (musique_idx + 1) & 15;
    if (f > 0) {
        NR21_REG = 0x80;
        NR22_REG = 0x42;
        NR23_REG = (uint8_t)(f & 0xFF);
        NR24_REG = (uint8_t)(0x80 | ((f >> 8) & 0x07));
    }
}

/* ---------------------------------------------------------
   Affichage texte et tuiles
   --------------------------------------------------------- */
static uint8_t char_to_tile(char c) {
    if (c >= 'A' && c <= 'Z') return (uint8_t)(T_A + (c - 'A'));
    if (c >= '0' && c <= '9') return (uint8_t)(T_0 + (c - '0'));
    if (c == ':') return T_DEUXPTS;
    if (c == '/') return T_SLASH;
    if (c == '-') return T_TIRET;
    if (c == '!') return T_EXCLAM;
    return T_VIDE;
}

static void ecrire_texte(uint8_t x, uint8_t y, const char *s) {
    uint8_t i;
    i = 0;
    while (s[i] != 0) {
        set_bkg_tile_xy((uint8_t)(x + i), y, char_to_tile(s[i]));
        i++;
    }
}

static void ecrire_nb2(uint8_t x, uint8_t y, uint8_t v) {
    uint8_t d;
    uint8_t u;
    d = v / 10;
    u = v % 10;
    set_bkg_tile_xy(x, y, (uint8_t)(T_0 + d));
    set_bkg_tile_xy((uint8_t)(x + 1), y, (uint8_t)(T_0 + u));
}

static void effacer_ecran(void) {
    uint8_t x;
    uint8_t y;
    for (y = 0; y < 18; y++) {
        for (x = 0; x < 20; x++) {
            set_bkg_tile_xy(x, y, T_VIDE);
        }
    }
}

static void dessiner_cadre(void) {
    uint8_t x;
    uint8_t y;
    for (x = 0; x < 20; x++) {
        set_bkg_tile_xy(x, 0, T_CADRE);
        set_bkg_tile_xy(x, 17, T_CADRE);
    }
    for (y = 1; y < 17; y++) {
        set_bkg_tile_xy(0, y, T_CADRE);
        set_bkg_tile_xy(19, y, T_CADRE);
    }
}

/* ---------------------------------------------------------
   Ecrans Titre, Jeu, Transition, Victoire
   --------------------------------------------------------- */
static void afficher_titre(void) {
    HIDE_SPRITES;
    effacer_ecran();
    dessiner_cadre();
    ecrire_texte(7, 3, "FANAL");
    ecrire_texte(2, 5, "GARDIEN DU PHARE");
    ecrire_texte(2, 8, "POUSSE LES FEUX");
    ecrire_texte(2, 9, "SUR LES SOCLES");
    ecrire_texte(3, 12, "START: JOUER");
    ecrire_texte(2, 14, "A:ANNULER B:RAZ");
    set_sprite_tile(0, 2);
    set_sprite_tile(1, 2);
    move_sprite(0, 48, 40);
    move_sprite(1, 120, 40);
    SHOW_SPRITES;
}

static void dessiner_case(uint8_t x, uint8_t y) {
    uint8_t t;
    t = plateau[y][x];
    if (t == T_LANTERNE && socles[y][x]) {
        t = T_ALLUMEE;
    } else if (t == T_SOL && socles[y][x]) {
        t = T_SOCLE;
    }
    set_bkg_tile_xy((uint8_t)(MAP_OX + x), (uint8_t)(MAP_OY + y), t);
}

static void maj_hud(void) {
    ecrire_texte(2, 1, "NIV:");
    set_bkg_tile_xy(6, 1, (uint8_t)(T_0 + niveau + 1));
    set_bkg_tile_xy(7, 1, T_SLASH);
    set_bkg_tile_xy(8, 1, (uint8_t)(T_0 + NB_NIVEAUX));

    ecrire_texte(11, 1, "FEU:");
    set_bkg_tile_xy(15, 1, (uint8_t)(T_0 + feux_allumes));
    set_bkg_tile_xy(16, 1, T_SLASH);
    set_bkg_tile_xy(17, 1, (uint8_t)(T_0 + feux_total));

    ecrire_texte(2, 2, niveaux_nom[niveau]);
    ecrire_texte(12, 2, "PAS:");
    ecrire_nb2(16, 2, pas);

    ecrire_texte(2, 15, "A:ANNULER  B:RAZ");
}

static void placer_sprite_joueur(void) {
    uint8_t sx;
    uint8_t sy;
    sx = (uint8_t)((MAP_OX + joueur_x) * 8 + 8);
    sy = (uint8_t)((MAP_OY + joueur_y) * 8 + 16);
    move_sprite(0, sx, sy);
}

static void charger_niveau(uint8_t n) {
    uint8_t x;
    uint8_t y;
    char c;

    niveau = n;
    feux_allumes = 0;
    feux_total = 0;
    pas = 0;
    undo_dispo = 0;

    effacer_ecran();
    dessiner_cadre();

    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            c = niveaux_data[n][y][x];
            socles[y][x] = 0;
            if (c == '#') {
                plateau[y][x] = T_MUR;
            } else if (c == '$') {
                plateau[y][x] = T_LANTERNE;
            } else if (c == '*') {
                plateau[y][x] = T_SOL;
                socles[y][x] = 1;
                feux_total++;
            } else if (c == '@') {
                plateau[y][x] = T_SOL;
                joueur_x = x;
                joueur_y = y;
            } else {
                plateau[y][x] = T_SOL;
            }
            dessiner_case(x, y);
        }
    }

    maj_hud();
    move_sprite(1, 0, 0);
    set_sprite_tile(0, 0);
    placer_sprite_joueur();
    SHOW_SPRITES;
}

static void afficher_victoire(void) {
    effacer_ecran();
    dessiner_cadre();
    ecrire_texte(3, 4, "PHARE ALLUME!");
    ecrire_texte(2, 7, "LA MER EST SURE");
    ecrire_texte(3, 10, "TOTAL PAS:");
    ecrire_nb2(14, 10, total_pas);
    ecrire_texte(2, 13, "START: REJOUER");
    set_sprite_tile(0, 2);
    set_sprite_tile(1, 2);
    move_sprite(0, 24, 48);
    move_sprite(1, 136, 48);
    SHOW_SPRITES;
    sfx_victoire();
}

/* ---------------------------------------------------------
   Logique de deplacement et annulation
   --------------------------------------------------------- */
static void annuler_coup(void) {
    if (!undo_dispo) return;
    joueur_x = undo_jx;
    joueur_y = undo_jy;
    if (undo_pousse) {
        if (socles[undo_ly][undo_lx]) feux_allumes--;
        plateau[undo_ly][undo_lx] = T_SOL;
        plateau[undo_ly_old][undo_lx_old] = T_LANTERNE;
        if (socles[undo_ly_old][undo_lx_old]) feux_allumes++;
        dessiner_case(undo_lx, undo_ly);
        dessiner_case(undo_lx_old, undo_ly_old);
    }
    undo_dispo = 0;
    if (pas > 0) pas--;
    placer_sprite_joueur();
    maj_hud();
    sfx_annule();
}

static void tenter_deplacement(int8_t dx, int8_t dy) {
    uint8_t nx;
    uint8_t ny;
    uint8_t bx;
    uint8_t by;

    nx = (uint8_t)((int8_t)joueur_x + dx);
    ny = (uint8_t)((int8_t)joueur_y + dy);

    if (plateau[ny][nx] == T_MUR) return;

    if (plateau[ny][nx] == T_LANTERNE) {
        bx = (uint8_t)((int8_t)nx + dx);
        by = (uint8_t)((int8_t)ny + dy);
        if (plateau[by][bx] != T_SOL) return;

        undo_dispo = 1;
        undo_jx = joueur_x;
        undo_jy = joueur_y;
        undo_pousse = 1;
        undo_lx_old = nx;
        undo_ly_old = ny;
        undo_lx = bx;
        undo_ly = by;

        if (socles[ny][nx]) feux_allumes--;
        plateau[ny][nx] = T_SOL;
        plateau[by][bx] = T_LANTERNE;
        if (socles[by][bx]) {
            feux_allumes++;
            sfx_allume();
        } else {
            sfx_pousse();
        }
        dessiner_case(nx, ny);
        dessiner_case(bx, by);
    } else {
        undo_dispo = 1;
        undo_jx = joueur_x;
        undo_jy = joueur_y;
        undo_pousse = 0;
        sfx_pas();
    }

    joueur_x = nx;
    joueur_y = ny;
    if (pas < 99) pas++;
    if (total_pas < 99) total_pas++;
    placer_sprite_joueur();
    maj_hud();

    if (feux_allumes == feux_total) {
        etat_jeu = ETAT_NIVEAU_OK;
        trans_timer = 0;
        ecrire_texte(4, 15, "SALLE ALLUMEE!");
        sfx_victoire();
    }
}

/* ---------------------------------------------------------
   Boucle principale unique avec vsync()
   --------------------------------------------------------- */
void main(void) {
    uint8_t keys;
    uint8_t pressed;

    DISPLAY_OFF;
    BGP_REG = 0xE4;
    OBP0_REG = 0xE4;

    set_bkg_data(0, 48, bkg_tiles);
    set_sprite_data(0, 3, spr_tiles);
    init_audio();

    SHOW_BKG;
    afficher_titre();
    DISPLAY_ON;

    while (1) {
        vsync();
        frame_cnt++;
        maj_musique();

        keys = joypad();
        pressed = (uint8_t)(keys & (uint8_t)(~prev_keys));
        prev_keys = keys;

        if (etat_jeu == ETAT_TITRE) {
            if (pressed & (J_START | J_A)) {
                total_pas = 0;
                etat_jeu = ETAT_JEU;
                charger_niveau(0);
            }
        } else if (etat_jeu == ETAT_JEU) {
            set_sprite_tile(0, (frame_cnt & 16) ? 1 : 0);
            if (pressed & J_UP) {
                tenter_deplacement(0, -1);
            } else if (pressed & J_DOWN) {
                tenter_deplacement(0, 1);
            } else if (pressed & J_LEFT) {
                tenter_deplacement(-1, 0);
            } else if (pressed & J_RIGHT) {
                tenter_deplacement(1, 0);
            } else if (pressed & J_A) {
                annuler_coup();
            } else if (pressed & J_B) {
                charger_niveau(niveau);
                sfx_annule();
            }
        } else if (etat_jeu == ETAT_NIVEAU_OK) {
            trans_timer++;
            if (trans_timer >= 30 || (pressed & (J_START | J_A))) {
                if ((uint8_t)(niveau + 1) < NB_NIVEAUX) {
                    etat_jeu = ETAT_JEU;
                    charger_niveau((uint8_t)(niveau + 1));
                } else {
                    etat_jeu = ETAT_VICTOIRE;
                    afficher_victoire();
                }
            }
        } else if (etat_jeu == ETAT_VICTOIRE) {
            if (pressed & J_START) {
                etat_jeu = ETAT_TITRE;
                afficher_titre();
            }
        }
    }
}
