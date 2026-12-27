// PÉRIHÉLIE : un shoot em up circulaire pour Game Boy (GBDK-2020).
// Le jeu se passe en coordonnées polaires : un angle (0 à 127) et un rayon.
#include <gb/gb.h>
#include <stdint.h>
#include <rand.h>
#include "assets.h"

#define CX 80
#define CY 76
#define LOIN 60          // rayon des deux orbites du vaisseau
#define PRES 36
#define NE 6             // ennemis, tirs, balles à l'écran
#define NT 4
#define NB 6

enum { TITRE, ANNONCE, JEU, NOYAU, DETRUIT, PERDU, FIN };
enum { RIEN, SPORE, DARD, OEIL, BOUM };

uint8_t etat, secteur, vies, pa, pr, cible, inv, restants, noyau_pv, pause_on;
uint16_t score, record;                 // affichés avec un zéro de plus
uint8_t et[NE], ea[NE], er[NE], eh[NE], ec[NE], ed[NE];
uint8_t tr[NT], ta[NT];                 // rayon 0 = libre
uint8_t br[NB], ba[NB];
uint8_t bouclier_a, bouclier_n;
uint8_t images;                         // compte les tours de boucle

static uint8_t keys, old, tick, sens, attente, chrono, recharge, eclair, dirty, oam, tourne, depuis;
static const uint8_t objectif[4] = {26, 32, 38, 44};
static const uint8_t cadence[4] = {44, 37, 31, 27};

#define PRESSED(k) ((keys & (k)) && !(old & (k)))

// --- son ---------------------------------------------------------------------
static const uint16_t *mel, *bas;
static uint8_t mlen, mvit, mpos, mt, mon, sfx;
static void vbl(void) {
    uint16_t n;
    if (sfx) sfx--;
    if (!mon) return;
    if (mt) { mt--; return; }
    mt = mvit;
    n = mel[mpos];
    if (!n) NR22_REG = 0;
    else if (n != 0xFFFF) { NR21_REG = 0x40; NR22_REG = 0x63; NR23_REG = (uint8_t)n; NR24_REG = 0x80 | (uint8_t)(n >> 8); }
    n = bas[mpos];
    if (!n) NR32_REG = 0;
    else if (n != 0xFFFF) { NR30_REG = 0x80; NR32_REG = 0x20; NR33_REG = (uint8_t)n; NR34_REG = 0x80 | (uint8_t)(n >> 8); }
    if (++mpos == mlen) mpos = 0;
}
static void musique(uint8_t m) {
    CRITICAL {
        mon = m != 0; mpos = 0; mt = 0;
        if (m == 1) { mel = mel_titre; bas = bas_titre; mlen = LEN_TITRE; mvit = VIT_TITRE; }
        else if (m == 2) { mel = mel_combat; bas = bas_combat; mlen = LEN_COMBAT; mvit = VIT_COMBAT; }
        else if (m == 3) { mel = mel_noyau; bas = bas_noyau; mlen = LEN_NOYAU; mvit = VIT_NOYAU; }
        NR22_REG = 0; NR32_REG = 0;
    }
}
static void s_tir(void)   { if (sfx) return; NR10_REG = 0x1B; NR11_REG = 0x80; NR12_REG = 0x51; NR13_REG = 0x80; NR14_REG = 0x87; }
static void s_boum(void)  { NR41_REG = 0; NR42_REG = 0x92; NR43_REG = 0x53; NR44_REG = 0x80; }
static void s_gros(void)  { NR41_REG = 0; NR42_REG = 0xF5; NR43_REG = 0x71; NR44_REG = 0x80; }
static void s_ting(void)  { NR10_REG = 0; NR11_REG = 0x40; NR12_REG = 0x51; NR13_REG = 0xD0; NR14_REG = 0x87; sfx = 4; }
static void s_saut(void)  { NR10_REG = 0x26; NR11_REG = 0x80; NR12_REG = 0x82; NR13_REG = 0x00; NR14_REG = 0x86; sfx = 12; }

// --- fond et textes --------------------------------------------------------------
static void champ_ligne(uint8_t y) { set_bkg_tiles(0, y, 20, 1, champ + (uint16_t)y * 20u); }
static void champ_tout(void) { set_bkg_tiles(0, 0, 20, 18, champ); }
static void texte(uint8_t y, const uint8_t *t) { set_bkg_tiles((20 - t[0]) >> 1, y, t[0], 1, t + 1); }
static void nombre(uint8_t x, uint8_t y, uint16_t n) {
    uint8_t b[6], i;
    b[5] = 1;
    for (i = 5; i--; ) { b[i] = 1 + (uint8_t)(n % 10u); n /= 10u; }
    set_bkg_tiles(x, y, 6, 1, b);
}
static void total(uint8_t y, const uint8_t *t, uint16_t n) { set_bkg_tiles(3, y, t[0], 1, t + 1); nombre(11, y, n); }
static void hud(void) {
    uint8_t i, b[5];
    nombre(0, 0, score);
    for (i = 0; i != 5; i++) b[i] = i < vies ? T_COEUR : 0;
    set_bkg_tiles(15, 0, 5, 1, b);
    if (etat == NOYAU) {
        for (i = 0; i != 5; i++) b[i] = noyau_pv > (uint8_t)(i * 6) ? T_BARRE : 0;
        set_bkg_tiles(15, 17, 5, 1, b);
    }
    dirty = 0;
}
static void palette(void) {        // les anneaux scintillent vers l'extérieur
    static const uint8_t cyc[4] = {0x2F, 0x2B, 0x27, 0x2B};
    uint8_t p = cyc[(tick >> 3) & 3];
    if (eclair) { eclair--; p = (eclair & 2) ? 0x03 : 0x17; }
    BGP_REG = p;
}

// --- sprites ----------------------------------------------------------------------
static uint8_t sx, sy;
static void polar(uint8_t a, uint8_t r) {
    const uint8_t *t = polaire + ((uint16_t)(r >> 1) << 7);
    sx = CX + t[a & 127];
    sy = CY + t[(uint8_t)(a - 32) & 127];
}
static void spr8(uint8_t t) { if (oam < 40) { set_sprite_tile(oam, t); set_sprite_prop(oam, 0); move_sprite(oam++, sx + 4, sy + 8); } }
static void spr16(uint8_t t, uint8_t pal) {
    if (oam > 38) return;
    set_sprite_tile(oam, t); set_sprite_prop(oam, pal); move_sprite(oam++, sx, sy + 8);
    set_sprite_tile(oam, t + 2); set_sprite_prop(oam, pal); move_sprite(oam++, sx + 8, sy + 8);
}

// --- partie -------------------------------------------------------------------------
static void vide(void) {
    uint8_t i;
    for (i = 0; i != NE; i++) et[i] = RIEN;
    for (i = 0; i != NT; i++) tr[i] = 0;
    for (i = 0; i != NB; i++) br[i] = 0;
}
static void aller(uint8_t e) { etat = e; attente = 0; }
static void annonce(void) {
    uint8_t c;
    vide(); aller(ANNONCE); restants = objectif[secteur]; chrono = 30;
    champ_tout(); hud();
    texte(4, tx_secteur); c = 2 + secteur; set_bkg_tiles(14, 4, 1, 1, &c);
}
static void debut(uint8_t s) {
    score = 0; vies = 3; secteur = s; pa = 32; pr = cible = LOIN; inv = 0; recharge = 0;
    initrand(((uint16_t)DIV_REG << 8) | tick);
    musique(2); annonce();
}
static void points(uint8_t n) {
    score += n; if (pr == PRES) score += n;     // orbite proche : points doublés
    dirty = 1;
}
static void balle(uint8_t a, uint8_t r) {
    uint8_t i;
    for (i = 0; i != NB; i++) if (!br[i]) { br[i] = r; ba[i] = a & 127; return; }
}
static void naitre(uint8_t t) {
    uint8_t i;
    for (i = 0; i != NE; i++) if (!et[i]) {
        et[i] = t; er[i] = 4; ec[i] = 0; ed[i] = rand() & 1;
        ea[i] = t == DARD ? pa : rand() & 127;
        eh[i] = t == OEIL ? 3 : 1;
        return;
    }
}
static void touche(void) {
    uint8_t i;
    if (inv) return;
    s_gros(); eclair = 14; inv = 130; dirty = 1;
    for (i = 0; i != NB; i++) br[i] = 0;
    if (--vies == 0) { aller(PERDU); musique(0); }
}
static uint8_t proche(uint8_t x, uint8_t y, uint8_t d) {    // sx,sy à moins de d pixels ?
    x = sx - x + d; y = sy - y + d; d <<= 1;
    return x <= d && y <= d;
}

static uint8_t vx, vy;               // position écran du vaisseau
static void vaisseau(void) {
    uint8_t d = keys & (J_LEFT | J_RIGHT | J_UP | J_DOWN), h, b;
    if (d && d != (old & (J_LEFT | J_RIGHT | J_UP | J_DOWN))) {
        // on part du côté indiqué, puis on continue de tourner tant qu'on appuie
        polar(pa, 60); h = sy < CY; b = sx < CX;
        if (d & J_RIGHT) sens = h; else if (d & J_LEFT) sens = !h;
        else if (d & J_UP) sens = b; else sens = !b;
    }
    if (d) {
        tourne++;
        if (pr == PRES ? 1 : tourne % 3) pa += sens ? 1 : 127;
        if (pr == PRES && (tourne & 1)) pa += sens ? 1 : 127;
        pa &= 127;
    }
    if (PRESSED(J_B) && pr == cible) { cible = pr == LOIN ? PRES : LOIN; s_saut(); }
    if (pr < cible) pr += 2; else if (pr > cible) pr -= 2;
    if (recharge) recharge--;
    else if (keys & J_A) {
        for (h = 0; h != NT; h++) if (!tr[h]) { tr[h] = pr - 6; ta[h] = pa; recharge = 9; s_tir(); break; }
    }
    if (inv) inv--;
    polar(pa, pr); vx = sx; vy = sy;
    if (!(inv & 4)) spr16(S_VAISSEAU + (((uint8_t)(pa + 2) >> 2 & 31) << 2), 0);
}

static void ennemis(void) {
    static uint8_t tx[NT], ty[NT];
    uint8_t i, j, t, r;
    for (j = 0; j != NT; j++) if (tr[j]) { polar(ta[j], tr[j]); tx[j] = sx; ty[j] = sy; }
    for (i = 0; i != NE; i++) {
        t = et[i];
        if (!t) continue;
        r = er[i]; ec[i]++;
        if (t == BOUM) {
            polar(ea[i], r); spr16(ec[i] < 7 ? S_BOUM1_16 : S_BOUM2_16, 0);
            if (ec[i] > 14) et[i] = RIEN;
            continue;
        }
        if (t == SPORE) {
            if (!(ec[i] % 3)) r++;
            if (ec[i] & 1) ea[i] += ed[i] ? 1 : 127;
        } else if (t == DARD) {
            if (ec[i] > 28) { r += 2; ec[i] = 40; } else if (r < 14 && (ec[i] & 1)) r++;
        } else {
            if (r < 24) { if (ec[i] & 1) r++; }
            else {
                if (!(ec[i] & 1)) ea[i] += ed[i] ? 1 : 127;
                if (ec[i] == 110) balle(ea[i], r);
                if (ec[i] == 200) { balle(ea[i], r); if (eh[i] & 8) eh[i] |= 16; eh[i] |= 8; }
                if (eh[i] & 16 && !(ec[i] & 3)) r++;     // il finit par s'éloigner
            }
        }
        ea[i] &= 127;
        if (r >= 76) { et[i] = RIEN; continue; }
        er[i] = r;
        polar(ea[i], r);
        // perspective : petit au centre, grand au bord
        j = t == SPORE ? S_SPORE_16 : t == DARD ? S_DARD_16 : S_OEIL_16;
        if (r < 14) spr8(j + 6); else if (r < 28) spr8(j + 4); else spr16(j, 0);
        for (j = 0; j != NT; j++) if (tr[j] && proche(tx[j], ty[j], r < 28 ? 6 : 8)) {
            tr[j] = 0;
            if ((eh[i] & 7) > 1) { eh[i]--; s_ting(); }
            else { et[i] = BOUM; ec[i] = 0; s_boum(); points(t == SPORE ? 1 : t == DARD ? 2 : 5); }
            break;
        }
        if (et[i] != BOUM && r > 27 && proche(vx, vy, 9)) { et[i] = BOUM; ec[i] = 0; touche(); }
    }
}

static void projectiles(void) {
    uint8_t i;
    for (i = 0; i != NT; i++) if (tr[i]) {
        if (tr[i] < 6) tr[i] = 0;
        else { tr[i] -= 4; polar(ta[i], tr[i]); spr8(S_TIR_8); }
    }
    for (i = 0; i != NB; i++) if (br[i]) {
        if ((tick & 3) || secteur > 1) br[i]++;
        if (br[i] >= 76) { br[i] = 0; continue; }
        polar(ba[i], br[i]); spr8(S_BALLE_8);
        if (proche(vx, vy, 5)) { br[i] = 0; touche(); }
    }
}

static void noyau(void) {
    uint8_t i, j, a, k;
    a = noyau_pv < 9 ? (tick & 1) : ((tick & 3) == 0);
    if (a) bouclier_a = (bouclier_a + ((secteur & 1) ? 127 : 1)) & 127;
    k = 128 / bouclier_n;
    for (j = 0; j != NT; j++) if (tr[j] && tr[j] < 26) {
        a = bouclier_a;
        for (i = 0; i != bouclier_n; i++, a += k)
            if (tr[j] > 14 && ((uint8_t)(ta[j] - a + 8) & 127) <= 16) { tr[j] = 0; s_ting(); break; }
        if (tr[j] && tr[j] < 11) {
            tr[j] = 0; s_boum(); noyau_pv--; depuis = 6; dirty = 1;
            if (!noyau_pv) {
                points(100); s_gros(); eclair = 30; vide(); musique(0);
                if (vies < 5) vies++;
                aller(DETRUIT); hud(); champ_ligne(17); texte(4, tx_detruit);
                return;
            }
        }
    }
    sx = CX; sy = CY; if (depuis) depuis--;
    spr16(S_NOYAU_16, depuis ? S_PALETTE : 0);
    a = bouclier_a;
    for (i = 0; i != bouclier_n; i++, a += k) { polar(a, 20); spr8(S_BOUCLIER_8); }
    if (++chrono >= (uint8_t)(64 - (secteur << 3))) {
        chrono = 0; attente++;
        if (attente & 1) { balle(pa, 12); if (secteur) { balle(pa + 14, 12); balle(pa + 114, 12); } }
        else { a = rand(); for (i = 0; i != 3; i++, a += 42) balle(a, 12); }
        if (secteur && !(attente & 3)) naitre(secteur == 3 ? DARD : SPORE);
    }
}

static void vague(void) {
    uint8_t i, r;
    if (restants) {
        if (++chrono >= cadence[secteur]) {
            chrono = 0; r = rand() & 15;
            for (i = 0; i != NE; i++) if (!et[i]) break;
            if (i == NE) return;
            naitre(secteur && r < 4 + secteur ? DARD : (r > 13 - secteur) ? OEIL : SPORE);
            restants--;
        }
    } else {
        for (i = 0; i != NE; i++) if (et[i]) return;
        aller(NOYAU); musique(3); chrono = 0; depuis = 0; noyau_pv = 16 + secteur * 5;
        bouclier_n = 2 + secteur; bouclier_a = 0; texte(4, tx_noyau); dirty = 1;
    }
}

static void ecran_titre(void) {
    uint8_t i, j, t[4];
    vide(); champ_tout();
    for (i = 0; i != 9; i++) { for (j = 0; j != 4; j++) t[j] = titre_map[i] + j; set_bkg_tiles(1 + (i << 1), 2, 2, 2, t); }
    i = T_ACCENT; set_bkg_tiles(4, 1, 1, 1, &i); set_bkg_tiles(12, 1, 1, 1, &i);
    texte(5, tx_aide1); texte(13, tx_aide2); texte(14, tx_aide2b);
    if (record) { total(16, tx_record, record); }
    pr = 24; pa = 0; aller(TITRE); musique(1);
}

void main(void) {
    static const uint8_t onde[16] = {0xFF,0xFF,0xEE,0xCC,0xAA,0x88,0x66,0x44,0x22,0x00,0x00,0x22,0x44,0x66,0xAA,0xCC};
    uint8_t i;
    DISPLAY_OFF;
    SPRITES_8x16;
    OBP0_REG = 0x90; OBP1_REG = 0x00;
    set_bkg_data(0, 128, bg_tiles);
    set_bkg_data(SUITE, NB_SUITE, bg_tiles + 2048);
    set_sprite_data(0, NB_SPR, spr_tiles);
    NR52_REG = 0x80; NR50_REG = 0x66; NR51_REG = 0xFF; NR30_REG = 0;
    for (i = 0; i != 16; i++) ((volatile uint8_t *)0xFF30)[i] = onde[i];
    CRITICAL { add_VBL(vbl); }
    ecran_titre();
    SHOW_BKG; SHOW_SPRITES; DISPLAY_ON;

    while (1) {
        vsync();
        tick++; images++;
        palette();
        old = keys; keys = joypad();
        if (pause_on) {
            if (PRESSED(J_START)) { pause_on = 0; champ_ligne(9); mon = 1; }
            continue;
        }
        if (dirty) hud();
        oam = 0;
        switch (etat) {
        case TITRE:
            if (!(tick & 1)) pa = (pa + 1) & 127;
            polar(pa, 24); spr16(S_VAISSEAU + (((uint8_t)(pa + 2) >> 2 & 31) << 2), 0);
            if (!(tick & 31)) { if (tick & 32) champ_ligne(11); else texte(11, tx_start); }
            if (PRESSED(J_START | J_A)) debut(0);
            break;
        case ANNONCE:
            vaisseau(); projectiles();
            if (++attente == 100) { champ_ligne(4); champ_ligne(12); champ_ligne(13); aller(JEU); }
            else if (attente == 2 && !secteur) { texte(12, tx_aide3); texte(13, tx_aide4); }
            break;
        case JEU:
            vaisseau(); ennemis(); if (etat != JEU) break;
            projectiles(); if (etat != JEU) break;
            vague();
            break;
        case NOYAU:
            vaisseau(); ennemis(); if (etat != NOYAU) break;
            projectiles(); if (etat != NOYAU) break;
            noyau();
            if (attente == 2) { attente = 4; champ_ligne(4); }
            break;
        case DETRUIT:
            inv = 0; vaisseau(); projectiles();
            if (attente < 20) { sx = CX - 16 + (rand() & 31); sy = CY - 16 + (rand() & 31); spr16(attente & 2 ? S_BOUM1_16 : S_BOUM2_16, 0); if (!(attente & 3)) s_boum(); }
            if (++attente == 130) {
                if (++secteur == 4) {
                    secteur = 3; if (score > record) record = score;
                    aller(FIN); champ_tout(); musique(1);
                    texte(2, tx_fin1); texte(3, tx_fin4); texte(12, tx_fin2); texte(13, tx_fin3);
                    total(15, tx_score, score); texte(17, tx_rejouer);
                } else { musique(2); annonce(); }
            }
            break;
        case PERDU:
            if (attente < 30) { polar(pa, pr); spr16(attente & 4 ? S_BOUM1_16 : S_BOUM2_16, 0); }
            if (attente == 40) {
                if (score > record) record = score;
                vide(); champ_tout(); hud(); texte(3, tx_perdu);
                total(12, tx_score, score); total(13, tx_record, record); texte(15, tx_reprendre); texte(16, tx_retour);
            }
            if (attente < 60) attente++;
            else if (PRESSED(J_A)) debut(secteur);
            else if (PRESSED(J_START)) ecran_titre();
            break;
        case FIN:
            if (!(tick & 3)) pa = (pa + 1) & 127;
            polar(pa, 20); spr16(S_VAISSEAU + (((uint8_t)(pa + 2) >> 2 & 31) << 2), 0);
            if (attente < 90) attente++;
            else if (PRESSED(J_START)) ecran_titre();
            break;
        }
        if (PRESSED(J_START) && (etat == JEU || etat == NOYAU)) { pause_on = 1; texte(9, tx_pause); mon = 0; NR22_REG = 0; NR32_REG = 0; }
        while (oam < 40) hide_sprite(oam++);
    }
}
