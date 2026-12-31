/*
 * cine_falsecolor.c — Hardware LCD Panel False Color + 15-Step IRE Legend for Sony ILCE-7C FW 2.03
 *
 * Monitor-only (rear LCD VPH hardware pipe 0xF3445000): 0% effect on recorded video, photos, or HDMI.
 * Mechanism:
 *   - Zeroes VPH chroma corrector (0xF344512C..0xF3445138) so R = G = B = pure luma (Y) into the LUT.
 *   - Writes 3 x 33-knot RGB 1D LUT (0xF3445400 / 0xF3445450 / 0xF34454A0, 11-bit even/odd packed).
 *   - Draws 15 grey steps on OSD at bottom of Live View; because OSD passes through the same panel LUT,
 *     the legend bar matches the live false-color exposure bands 1:1 by construction!
 *
 * Credits: Palettes (Rec.709, S-Log3, Atomos, Skin), channel order (R, G, B), and grey-step legend
 *          adapted from abetllacer/a7iii-mods-private (src/false_color/false_color.c, GPL-3.0).
 */
#include "cine_state.h"

#define FC_PANEL_PHYS   0xF3445000u
#define FC_YC_OFF       0x12Cu /* 4 x uint32_t chroma corrector */
#define FC_LUT_CH0_OFF  0x400u /* R: 17 x uint32_t (33 knots, 11-bit packed) */
#define FC_LUT_CH1_OFF  0x450u /* G: 17 x uint32_t */
#define FC_LUT_CH2_OFF  0x4A0u /* B: 17 x uint32_t */

#define FC_NR_OPEN      5
#define FC_NR_CLOSE     6
#define FC_NR_MUNMAP    91
#define FC_NR_MMAP2     192
#define FC_O_RDWR_SYNC  0x101002 /* O_RDWR (2) | O_SYNC (0x101000) */
#define FC_PROT_RW      3        /* PROT_READ | PROT_WRITE */
#define FC_MAP_SHARED   1

static inline long fc_sc6(long n, long a, long b, long c, long d, long e, long f) {
    register long r0 __asm__("r0") = a;
    register long r1 __asm__("r1") = b;
    register long r2 __asm__("r2") = c;
    register long r3 __asm__("r3") = d;
    register long r4 __asm__("r4") = e;
    register long r5 __asm__("r5") = f;
    register long r7 __asm__("r7") = n;
    __asm__ volatile("svc #0"
                     : "+r"(r0)
                     : "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5), "r"(r7)
                     : "memory");
    return r0;
}

/* Palette colours in table channel order (R, G, B), 0..1023. Index 0 = keep Sony's grey curve. */
static const uint16_t kFcCol[27][3] = {
    {    0u,    0u,    0u }, /*  0 grey (keep stock) */
    {  560u,    0u,  820u }, /*  1 purple */
    {    0u,  300u, 1023u }, /*  2 blue */
    {   60u,  820u,   60u }, /*  3 green */
    { 1023u,  470u,  760u }, /*  4 pink */
    { 1000u,  960u,    0u }, /*  5 yellow */
    { 1023u,  560u,    0u }, /*  6 orange */
    { 1023u,    0u,    0u }, /*  7 red */
    {   80u,    0u,  700u }, /*  8 dark blue */
    {  150u,  750u, 1023u }, /*  9 light blue */
    {    0u,  700u,  600u }, /* 10 teal */
    {  361u,  160u,  522u }, /* 11 Atomos purple */
    {    0u,  321u,  602u }, /* 12 Atomos dark blue */
    {    0u,  501u,  762u }, /* 13 Atomos blue */
    {  160u,  682u,  802u }, /* 14 Atomos light blue */
    {  257u,  257u,  257u }, /* 15 Atomos dark grey */
    {  201u,  722u,  281u }, /* 16 Atomos green */
    {  417u,  417u,  417u }, /* 17 Atomos grey */
    {  842u,  441u,  441u }, /* 18 Atomos pink */
    {  562u,  562u,  562u }, /* 19 Atomos light grey */
    {  802u,  802u,  522u }, /* 20 Atomos pale yellow */
    {  862u,  822u,  201u }, /* 21 Atomos yellow */
    {  883u,  481u,  160u }, /* 22 Atomos orange */
    {  862u,  180u,  180u }, /* 23 Atomos red */
    { 1000u,  470u,  640u }, /* 24 Skin pink */
    { 1023u,  640u,  360u }, /* 25 Skin peach */
    { 1023u,  560u,   60u }, /* 26 Skin orange */
};

/* 4 palettes x 33 knots (knot k = k * 6.25% IRE) — exported as --data-symbol for pack_smod.py */
const uint8_t fc_pal_data[4][33] = {
    /* 0: Rec.709 */
    { 1, 2, 0, 0, 0, 0, 3, 3, 0, 4, 0, 0, 0, 0, 0, 5, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
    /* 1: S-Log3 */
    { 1, 2, 0, 0, 0, 0, 3, 3, 4, 0, 0, 0, 0, 5, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
    /* 2: Atomos */
    { 11, 11, 12, 13, 14, 15, 15, 16, 17, 18, 19, 19, 20, 21, 22, 23,
      23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23 },
    /* 3: Skin */
    { 11, 11, 12, 13, 14, 15, 15, 16, 24, 25, 26, 19, 20, 21, 21, 23,
      23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23 },
};

static const uint32_t kLutChOff[3] = { FC_LUT_CH0_OFF, FC_LUT_CH1_OFF, FC_LUT_CH2_OFF };

static int fc_map_panel(struct cine_app *app) {
    if (app->fc_panel_va) return 1;
    int fd = (int)cine_sc3(FC_NR_OPEN, (long)"/dev/mem", FC_O_RDWR_SYNC, 0);
    if (fd < 0) return 0;
    long va = fc_sc6(FC_NR_MMAP2, 0, 4096, FC_PROT_RW, FC_MAP_SHARED, fd, (long)(FC_PANEL_PHYS >> 12));
    (void)cine_sc3(FC_NR_CLOSE, fd, 0, 0);
    if ((unsigned long)va >= 0xfffff000UL || va == 0) return 0;
    app->fc_panel_va = (uintptr_t)va;
    return 1;
}

static void fc_unmap_panel(struct cine_app *app) {
    if (app->fc_panel_va) {
        (void)cine_sc3(FC_NR_MUNMAP, (long)app->fc_panel_va, 4096, 0);
        app->fc_panel_va = 0u;
    }
}

static void fc_write_palette(struct cine_app *app, int pal_idx) {
    if (!app->fc_panel_va || pal_idx < 0 || pal_idx >= 4) return;
    volatile uint32_t *yc = (volatile uint32_t *)(app->fc_panel_va + FC_YC_OFF);
    /* 1. Kill chroma -> R = G = B = pure Y */
    for (int i = 0; i < 4; i++) yc[i] = 0u;

    /* 2. Write 3 x 33-knot RGB 1D LUT (even knot in bits 0..10, odd knot in bits 16..26) */
    for (int c = 0; c < 3; c++) {
        volatile uint32_t *lut = (volatile uint32_t *)(app->fc_panel_va + kLutChOff[c]);
        for (int w = 0; w < 17; w++) {
            uint32_t word = app->fc_bak_lut[c][w];
            int k_even = w * 2;
            uint8_t idx_e = fc_pal_data[pal_idx][k_even];
            if (idx_e != 0u) {
                word = (word & ~0x7ffu) | ((uint32_t)kFcCol[idx_e][c] & 0x7ffu);
            }
            int k_odd = k_even + 1;
            if (k_odd < 33) {
                uint8_t idx_o = fc_pal_data[pal_idx][k_odd];
                if (idx_o != 0u) {
                    word = (word & ~(0x7ffu << 16)) | (((uint32_t)kFcCol[idx_o][c] & 0x7ffu) << 16);
                }
            }
            lut[w] = word;
        }
    }
    __sync_synchronize();
}

/* Read 11-bit knot k (0..32) from Sony's backed-up stock LCD panel LUT */
static uint32_t fc_get_bak_knot(const struct cine_app *app, int c, int k) {
    if (k < 0) k = 0;
    if (k > 32) k = 32;
    uint32_t w = app->fc_bak_lut[c][k >> 1];
    return (k & 1) ? ((w >> 16) & 0x7ffu) : (w & 0x7ffu);
}

/* 3 Monitor-Only Delog curves (17 knots for 0%..100% IRE in 6.25% steps).
 * Values are target output knot * 16 (fixed-point 0..256 = 0%..100% stock Sony LCD white).
 * Composing through app->fc_bak_lut[c] preserves 100% of Sony's native LCD brightness,
 * panel gamma, and white balance (fixes the 80% darkening bug completely!). */
static const uint16_t kMonMap[3][17] = {
    /* 0: SLOG3 709 — Official Sony S-Log3 -> LC-709 (bright midtones, clean shadow toe, no black crush) */
    {   0u,   8u,  30u,  58u,  86u, 112u, 138u, 162u, 184u, 204u, 220u,
      233u, 243u, 250u, 254u, 256u, 256u },
    /* 1: SLOG3 CINE — Sony S-Log3 / S-Gamut3.Cine -> s709 (filmic contrast + smooth highlight rolloff) */
    {   0u,   4u,  22u,  48u,  78u, 108u, 136u, 162u, 186u, 206u, 222u,
      235u, 245u, 251u, 255u, 256u, 256u },
    /* 2: HLG 709 — BT.2100 HLG -> Rec.709 (bright, natural contrast for standard LCD monitoring) */
    {   0u,  14u,  34u,  58u,  84u, 110u, 134u, 156u, 176u, 194u, 210u,
      224u, 236u, 245u, 252u, 255u, 256u },
};

/* 8 LCD Tint / White Balance compensation presets (fixed-point /256 RGB gains).
 * Shared VPH 0xF3445000 owner with False Color & Monitor LUT (0% file/HDMI impact). */
static const uint16_t kTintGain[8][3] = {
    { 256u, 256u, 256u }, /* 0: STOCK (Neutral) */
    { 256u, 240u, 256u }, /* 1: MAG +1 (Anti-green LCD cast) */
    { 256u, 224u, 256u }, /* 2: MAG +2 (Strong anti-green) */
    { 256u, 248u, 234u }, /* 3: WARM +1 */
    { 256u, 240u, 214u }, /* 4: WARM +2 */
    { 238u, 248u, 256u }, /* 5: COOL -1 */
    { 218u, 240u, 256u }, /* 6: COOL -2 */
    { 256u, 236u, 240u }, /* 7: GOLD FIX (Anti-green + warm skin) */
};

static uint32_t fc_eval_mon_knot(const struct cine_app *app, int c, int lut_idx, int k) {
    uint32_t val;
    if (lut_idx < 0 || k >= 16) {
        val = fc_get_bak_knot(app, c, k);
    } else {
        uint32_t pos = (uint32_t)kMonMap[lut_idx][k];   /* 0..256 = knot 0.0 .. 16.0 */
        int k0 = (int)(pos >> 4);
        uint32_t frac = pos & 15u;
        uint32_t v0 = fc_get_bak_knot(app, c, k0);
        if (frac == 0u || k0 >= 16) {
            val = v0;
        } else {
            uint32_t v1 = fc_get_bak_knot(app, c, k0 + 1);
            int32_t diff = (int32_t)v1 - (int32_t)v0;
            int32_t iv = (int32_t)v0 + ((diff * (int32_t)frac + 8) >> 4);
            if (iv < 0) iv = 0;
            if (iv > 2047) iv = 2047;
            val = (uint32_t)iv;
        }
    }
    int tm = app->lcd_tint_mode;
    if (tm > 0 && tm < 8) {
        val = (val * (uint32_t)kTintGain[tm][c] + 128u) >> 8;
        if (val > 2047u) val = 2047u;
    }
    return val;
}

static void fc_write_monitor_lut(struct cine_app *app, int lut_idx) {
    if (!app->fc_panel_va || lut_idx < -1 || lut_idx >= 3) return;
    /* Keep FULL COLOR: restore stock VPH chroma corrector */
    volatile uint32_t *yc = (volatile uint32_t *)(app->fc_panel_va + FC_YC_OFF);
    for (int i = 0; i < 4; i++) yc[i] = app->fc_bak_yc[i];

    /* Write composed 33-knot 1D display tone curve (+ optional LCD Tint gain) into R, G, B panel LUTs */
    for (int c = 0; c < 3; c++) {
        volatile uint32_t *lut = (volatile uint32_t *)(app->fc_panel_va + kLutChOff[c]);
        for (int w = 0; w < 17; w++) {
            int k_even = w * 2;
            int k_odd  = k_even + 1;
            uint32_t word = app->fc_bak_lut[c][w];
            uint32_t ve = fc_eval_mon_knot(app, c, lut_idx, k_even);
            word = (word & ~0x7ffu) | (ve & 0x7ffu);
            if (k_odd < 33) {
                uint32_t vo = fc_eval_mon_knot(app, c, lut_idx, k_odd);
                word = (word & ~(0x7ffu << 16)) | ((vo & 0x7ffu) << 16);
            }
            lut[w] = word;
        }
    }
    __sync_synchronize();
}

static void fc_apply_active(struct cine_app *app) {
    if (app->fc_mode >= 1 && app->fc_mode <= 4) {
        fc_write_palette(app, app->fc_mode - 1);
    } else if (app->fc_mode >= 5 && app->fc_mode <= 7) {
        fc_write_monitor_lut(app, app->fc_mode - 5);
    } else if (app->lcd_tint_mode > 0) {
        fc_write_monitor_lut(app, -1);
    }
}

static void fc_restore_stock(struct cine_app *app) {
    if (!app->fc_bak_valid) return;
    if (!fc_map_panel(app)) return;
    /* Restore LUT first, then chroma */
    for (int c = 0; c < 3; c++) {
        volatile uint32_t *lut = (volatile uint32_t *)(app->fc_panel_va + kLutChOff[c]);
        for (int w = 0; w < 17; w++) lut[w] = app->fc_bak_lut[c][w];
    }
    volatile uint32_t *yc = (volatile uint32_t *)(app->fc_panel_va + FC_YC_OFF);
    for (int i = 0; i < 4; i++) yc[i] = app->fc_bak_yc[i];
    __sync_synchronize();
}

static void fc_sync_vph(struct cine_app *app) {
    app->fc_paused = 0;
    if (app->fc_mode == 0 && app->lcd_tint_mode == 0) {
        fc_restore_stock(app);
        fc_unmap_panel(app);
        app->fc_bak_valid = 0;
        return;
    }
    if (!fc_map_panel(app)) {
        app->fc_mode = 0;
        app->lcd_tint_mode = 0;
        return;
    }
    if (!app->fc_bak_valid) {
        volatile uint32_t *yc = (volatile uint32_t *)(app->fc_panel_va + FC_YC_OFF);
        for (int i = 0; i < 4; i++) app->fc_bak_yc[i] = yc[i];
        for (int c = 0; c < 3; c++) {
            volatile uint32_t *lut = (volatile uint32_t *)(app->fc_panel_va + kLutChOff[c]);
            for (int w = 0; w < 17; w++) app->fc_bak_lut[c][w] = lut[w];
        }
        app->fc_bak_valid = 1;
    }
    /* If currently inside a menu or playback, defer applying until back on Live View */
    if (app->playback_active || app->hud_suppressed || app->active_view != CINE_VIEW_NONE) {
        fc_restore_stock(app);
        app->fc_paused = 1;
    } else {
        fc_apply_active(app);
    }
    app->fc_last_ms = cine_now_ms();
}

void cine_fc_set_mode(struct cine_app *app, int mode) {
    if (mode < 0 || mode > 7) mode = 0;
    app->fc_mode = mode;
    fc_sync_vph(app);
}

void cine_fc_set_tint(struct cine_app *app, int tint) {
    if (tint < 0 || tint > 7) tint = 0;
    app->lcd_tint_mode = tint;
    fc_sync_vph(app);
}

void cine_fc_tick(struct cine_app *app) {
    if ((app->fc_mode <= 0 && app->lcd_tint_mode <= 0) || !app->fc_panel_va || !app->fc_bak_valid) return;

    /* Instant auto-pause when Sony Menu, ABayCine Menu, or Playback is active (zero menu color bleed!) */
    int should_pause = (app->playback_active != 0u ||
                        app->hud_suppressed != 0u ||
                        app->active_view != CINE_VIEW_NONE);
    if (should_pause) {
        if (!app->fc_paused) {
            fc_restore_stock(app);
            app->fc_paused = 1;
        }
        return;
    }
    if (app->fc_paused) {
        app->fc_paused = 0;
        fc_apply_active(app);
        app->fc_last_ms = cine_now_ms();
        return;
    }

    uint32_t now = cine_now_ms();
    if (now - app->fc_last_ms < 200u) return;
    app->fc_last_ms = now;

    /* If Sony reprogrammed the LCD (e.g. after EVF switch or menu/playback), re-apply instantly */
    if (app->fc_mode >= 1 && app->fc_mode <= 4) {
        volatile uint32_t *yc = (volatile uint32_t *)(app->fc_panel_va + FC_YC_OFF);
        if (yc[0] != 0u || yc[1] != 0u) {
            fc_write_palette(app, app->fc_mode - 1);
        }
    } else {
        int lidx = (app->fc_mode >= 5 && app->fc_mode <= 7) ? (app->fc_mode - 5) : -1;
        volatile uint32_t *lut1 = (volatile uint32_t *)(app->fc_panel_va + FC_LUT_CH1_OFF);
        uint32_t want = fc_eval_mon_knot(app, 1, lidx, 8);
        if ((lut1[4] & 0x7ffu) != want) {
            fc_write_monitor_lut(app, lidx);
        }
    }
}

void cine_fc_render_legend(const struct cine_app *app, struct ui_ctx *ui) {
    if (app->fc_mode < 1 || app->fc_mode > 4) return;
    /* 15 grey steps (0..14) placed at 4 px/IRE across x=120..540 (box y=396..436) */
    static const uint16_t kStepX[16] = {
        0u, 15u, 44u, 73u, 102u, 132u, 161u, 190u,
        219u, 249u, 278u, 307u, 336u, 366u, 395u, 420u
    };
    static const unsigned char kBlack[4] = { 0, 0, 0, 220 };
    static const unsigned char kWhite[4] = { 255, 255, 255, 255 };

    ui_rect(ui, 108, 394, 444, 42, kBlack, 0, 0);
    for (int v = 0; v < 15; v++) {
        uint8_t g = (uint8_t)(v * 17);
        unsigned char col[4] = { g, g, g, 255 };
        int x0 = 120 + (int)kStepX[v];
        int w  = (int)(kStepX[v + 1] - kStepX[v]);
        ui_rect(ui, x0, 398, w, 14, col, 0, 0);
    }
    /* IRE Labels: 20, 40, 60, 80, 100 */
    ui_text(ui, 184, 414, 32, 18, "20",  kWhite, HALIGN_CENTER, 0.56f);
    ui_text(ui, 264, 414, 32, 18, "40",  kWhite, HALIGN_CENTER, 0.56f);
    ui_text(ui, 344, 414, 32, 18, "60",  kWhite, HALIGN_CENTER, 0.56f);
    ui_text(ui, 424, 414, 32, 18, "80",  kWhite, HALIGN_CENTER, 0.56f);
    ui_text(ui, 500, 414, 40, 18, "100", kWhite, HALIGN_CENTER, 0.56f);
}
