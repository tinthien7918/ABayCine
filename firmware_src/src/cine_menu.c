/*
 * CineA7C v3 — Independent 4-Tab Cinema Menu + Full ARRI/FX/BMD HUD + FX BIG 6
 * - Floating rounded-corner dialog (does NOT replace Sony stock Menu)
 * - Strict 2-column A7C navigation: Left = 4 vertical tabs, Right = 4 Items
 * - Full Cinema HUD (Top + Bottom telemetry bars, L-brackets, Matte, Tally)
 * - Full-screen Sony FX BIG 6 status view
 */
#include "cine_state.h"
#include "cine_lang.h"

/* Luxury Obsidian Glass geometry (640x480 OSD, safe 10px bezel margin) */
#define CM_X            10
#define CM_Y            10
#define CM_W            620
#define CM_H            460
#define CM_TOP_LINE_Y   58

/* Left tab rail: 5 rounded pill tabs, no harsh boxy grid */
#define CM_TAB_X        22
#define CM_TAB_Y        74
#define CM_TAB_W        144
#define CM_TAB_H        66
#define CM_TAB_GAP      8

/* Right content area: open & airy (no outer square border) */
#define CM_DIVIDER_X    178
#define CM_PANEL_X      192
#define CM_PANEL_Y      68
#define CM_PANEL_W      424
#define CM_PANEL_H      392
#define CM_HEADER_H     36

/* Spacious 62px rows with rounded focus pill */
#define CM_ITEM_X       CM_PANEL_X
#define CM_ITEM_Y       (CM_PANEL_Y + CM_HEADER_H + 10)
#define CM_ITEM_W       CM_PANEL_W
#define CM_ITEM_H       62
#define CM_ITEM_GAP     8
#define CM_ITEMS_PER_TAB 4
static inline int tab_item_count(int tab) {
    if (tab == CM_TAB_CINE)  return 7;
    if (tab == CM_TAB_PHOTO) return 6;
    return 5;
}
static inline int tab_item_h(int tab) {
    if (tab == CM_TAB_CINE)  return 39;
    if (tab == CM_TAB_PHOTO) return 44;
    return 50;
}
static inline int tab_item_gap(int tab) {
    return (tab == CM_TAB_CINE) ? 5 : 6;
}

#define CM_FOOTER_LINE_Y 424

#define CM_CLOSE_X  (CM_X + CM_W - 88)
#define CM_CLOSE_Y  (CM_Y + 10)
#define CM_CLOSE_W  74
#define CM_CLOSE_H  30

static const unsigned char CINE_COL_MATTE[4] = { 0, 0, 0, 140 };

void cine_menu_init(struct cine_app *app) {
    app->cm_tab = CM_TAB_HUD;
    app->cm_focus_col = 0;
    app->cm_item = 0;
    app->frame_guide = GUIDE_OFF;
    app->center_mark = 0;
    app->rec_tally = 0;
    app->venc_bitrate = 0;        /* STOCK (100M) */
    app->venc_422 = 0;            /* STOCK (4:2:0) */
    app->venc_gop = 0;            /* STOCK (Long-GOP) */
    app->venc_opengate = 0;       /* OFF */
    app->venc_nr_off   = 0;       /* STOCK */
    app->lcd_color_idx = 7;       /* 7 = Stock Neutral (0..15) */
    app->matte_dim = 0;
    app->opt_hold_trash = 1; /* Safe ON: hardware Playback guard (libObj+0x13E90D0) keeps Delete native in Playback */
    app->opt_swipe_picker = 1;
    app->opt_swipe_menu = 1;
}

static void sys_remove_abaycine_preload(void) {
    /* Surgical removal of ONLY '/setting/a7c_boot/a7c_preload.so' from /etc/ld.so.preload
     * (preserves any other preload entries; unlinks file cleanly if empty). */
    static const char kNeedle[] = "/setting/a7c_boot/a7c_preload.so";
    char in_buf[512], out_buf[512];
    int fd = (int)cine_sc3(5 /* __NR_open */, (long)"/etc/ld.so.preload", 0 /* O_RDONLY */, 0);
    if (fd < 0) return;
    long n = cine_sc3(3 /* __NR_read */, fd, (long)in_buf, (long)(sizeof(in_buf) - 1));
    (void)cine_sc3(6 /* __NR_close */, fd, 0, 0);
    if (n <= 0) {
        (void)cine_sc3(10 /* __NR_unlink */, (long)"/etc/ld.so.preload", 0, 0);
        (void)cine_sc0(36 /* __NR_sync */);
        return;
    }
    in_buf[n] = '\0';
    int out_pos = 0;
    int i = 0;
    while (i < (int)n) {
        int ls = i;
        while (i < (int)n && in_buf[i] != '\n') i++;
        int le = i;
        if (i < (int)n && in_buf[i] == '\n') i++;
        int len = le - ls;
        while (len > 0 && (in_buf[ls + len - 1] == '\r' || in_buf[ls + len - 1] == ' ')) len--;
        int match = (len == (int)(sizeof(kNeedle) - 1));
        if (match) {
            for (int k = 0; k < len; k++) {
                if (in_buf[ls + k] != kNeedle[k]) { match = 0; break; }
            }
        }
        if (!match && len > 0 && out_pos + len + 1 < (int)sizeof(out_buf)) {
            for (int k = 0; k < len; k++) out_buf[out_pos++] = in_buf[ls + k];
            out_buf[out_pos++] = '\n';
        }
    }
    if (out_pos == 0) {
        (void)cine_sc3(10 /* __NR_unlink */, (long)"/etc/ld.so.preload", 0, 0);
    } else {
        int wfd = (int)cine_sc3(5 /* __NR_open */, (long)"/etc/ld.so.preload.tmp",
                                0x241 /* O_WRONLY|O_CREAT|O_TRUNC */, 0644);
        if (wfd >= 0) {
            (void)cine_sc3(4 /* __NR_write */, wfd, (long)out_buf, out_pos);
            (void)cine_sc3(6 /* __NR_close */, wfd, 0, 0);
            (void)cine_sc0(36 /* __NR_sync */);
            (void)cine_sc2(38 /* __NR_rename */, (long)"/etc/ld.so.preload.tmp", (long)"/etc/ld.so.preload");
        }
    }
    (void)cine_sc0(36 /* __NR_sync */);
}

static int venc_send_cmd(char c0, char c1) {
    int fd = (int)cine_sc3(5 /* __NR_open */, (long)"/proc/cine_venc", 1 /* O_WRONLY */, 0);
    if (fd >= 0) {
        char buf[2] = { c0, c1 };
        (void)cine_sc3(4 /* __NR_write */, fd, (long)buf, 2);
        (void)cine_sc3(6 /* __NR_close */, fd, 0, 0);
        return 1;
    }
    return 0;
}

static void cine_menu_activate_item(struct cine_app *app, int tab, int item) {
    if (tab == CM_TAB_HUD) {
        if (item == 0) {
            app->frame_guide = (app->frame_guide + 1) % GUIDE_COUNT;
        } else if (item == 1) {
            app->matte_dim = !app->matte_dim;
        } else if (item == 2) {
            app->center_mark = (app->center_mark + 1) % 4;
        } else if (item == 3) {
            app->rec_tally = (app->rec_tally + 1) % 4;
            app->tel_last_ms = 0u; /* Trigger immediate telemetry refresh */
            if (app->rec_tally == 1) {
                /* Open Sony FX6 / VENICE Full-Screen BIG 6 Home Screen immediately! */
                app->active_view = CINE_VIEW_BIG6;
                app->cm_item = -1; /* Clean VENICE look with no focus box until D-pad pressed */
            }
        } else {
            cine_ana_set_mode(app, (app->ana_mode + 1) % 4);
        }
    } else if (tab == CM_TAB_LOOK) {
        if (item == 0) {
            cine_lp_open(app);
            return;
        } else if (item == 1) {
            /* Quick Strength step 10%..100% */
            int32_t slot = (app->lp_sel > 0) ? app->lp_sel : app->lp_last_sel;
            if (slot >= 1 && slot <= app->lp_active_count) {
                uint8_t st = app->slot_adj[slot].strength10;
                st = (st >= 10u) ? 2u : (uint8_t)(st + 2u);
                if (st > 10u) st = 10u;
                app->slot_adj[slot].strength10 = st;
                app->lp_sel = slot;
                app->lp_ab_orig = 0;
                (void)cine_lp_apply_slot(app, slot);
                cine_lp_update_status(app);
            }
        } else if (item == 2) {
            if (app->lp_sel > 0) {
                app->lp_ab_orig = !app->lp_ab_orig;
                (void)cine_lp_apply_slot(app, app->lp_ab_orig ? 0 : app->lp_sel);
            }
        } else if (item == 3) {
            cine_fc_set_mode(app, (app->fc_mode + 1) % 8);
        } else {
            cine_fc_set_tint(app, (app->lcd_tint_mode + 1) % 8);
        }
    } else if (tab == CM_TAB_CINE) {
        if (item == 0) {
            if (!app->tel_is_rec) {
                app->venc_bitrate = (app->venc_bitrate + 1) % 4;
                (void)venc_send_cmd('B', (char)('0' + app->venc_bitrate));
                app->cine_422_reload_pending = 1u;
            }
        } else if (item == 1) {
            if (!app->tel_is_rec) {
                app->venc_422 = (app->venc_422 + 1) % 3;
                (void)venc_send_cmd('C', (char)('0' + app->venc_422));
                app->cine_422_reload_pending = 1u;
            }
        } else if (item == 2) {
            if (!app->tel_is_rec) {
                app->venc_gop = (app->venc_gop + 1) % 3;
                (void)venc_send_cmd('I', (char)('0' + app->venc_gop));
                app->cine_422_reload_pending = 1u;
            }
        } else if (item == 3) {
            app->rec_lock_mode = (app->rec_lock_mode + 1) % 4;
            if (app->rec_lock_mode == 0) {
                cine_tel_release_locks(app);
            }
        } else if (item == 4) {
            if (!app->tel_is_rec && app->og_reload_stage == 0) {
                /* Safety guard: Open Gate R726 strictly targets 4K 24p NTSC; block enabling on other modes */
                int valid_og_mode = (app->tel_mov_fmt == 0) ||
                                    (app->tel_mov_fmt == 11 && app->tel_mov_fps == 3 && app->tel_mov_pal != 0);
                if (!app->venc_opengate && !valid_og_mode) {
                    app->dirty = 1u;
                    return;
                }
                app->venc_opengate = !app->venc_opengate;
                if (app->venc_opengate) (void)cine_ogtag_install(app);
                (void)venc_send_cmd('G', app->venc_opengate ? '1' : '0');
                app->cine_reload_pending = 1u;
            }
        } else if (item == 5) {
            if (!app->tel_is_rec) {
                app->venc_nr_off = !app->venc_nr_off;
                (void)venc_send_cmd('N', app->venc_nr_off ? '1' : '0');
            }
        } else {
            cine_vshut_open(app);
            return;
        }
    } else if (tab == CM_TAB_PHOTO) {
        if (item == 0) {
            cine_dbl_open(app);
            return;
        } else if (item == 1) {
            /* Quick toggle Auto 2-Shot right from PHOTO tab (starts immediately to Live View!) */
            cine_dbl_toggle_auto(app);
            return;
        } else if (item == 2) {
            cine_dbl_open_preview(app);
            return;
        } else if (item == 3) {
            cine_fb_open(app);
            return;
        } else if (item == 4) {
            app->frame_blink = (app->frame_blink + 1) % 5;
            app->blink_until_ms = 0u;
            app->blink_next_ms = 0u;
            app->blink_s2_trig = 0u;
            app->blink_s2_held = 0u;
        } else {
            /* Hi-Speed Silent 1/3-stop cycle (1/10K..1/32K, strictly gated to 1/8000s Silent!) */
            app->eshut_auto_scan = 0;
            app->eshut_delta = 0;
            app->eshut_mode = (app->eshut_mode + 1) % 7;
        }
    } else {
        if (item == 0) {
            app->opt_hold_trash = !app->opt_hold_trash;
        } else if (item == 1) {
            app->opt_swipe_picker = !app->opt_swipe_picker;
        } else if (item == 2) {
            app->opt_swipe_menu = !app->opt_swipe_menu;
        } else if (item == 3) {
            int had_og = (app->venc_opengate != 0);
            int had_mov = (app->venc_422 != 0 || app->venc_bitrate != 0 || app->venc_gop != 0);
            app->venc_bitrate = 0;
            app->venc_422 = 0;
            app->venc_gop = 0;
            app->venc_opengate = 0;
            app->venc_nr_off = 0;
            app->rec_lock_mode = 0;
            app->sys_uninst_confirm = 0;
            cine_tel_release_locks(app);
            app->lcd_tint_mode = 0;
            cine_fc_set_mode(app, 0);
            cine_ana_set_mode(app, 0);
            cine_fb_stop(app);
            (void)venc_send_cmd('G', '0');
            (void)venc_send_cmd('B', '0');
            (void)venc_send_cmd('C', '0');
            (void)venc_send_cmd('I', '0');
            (void)venc_send_cmd('N', '0');
            if (had_mov && !app->tel_is_rec) app->cine_422_reload_pending = 1u;
            if (had_og && !app->tel_is_rec) app->cine_reload_pending = 1u;
            app->frame_guide = GUIDE_OFF;
            app->center_mark = 0;
            app->rec_tally = 0;
            app->frame_blink = 0;
            app->blink_until_ms = 0u;
            app->eshut_mode = 0;
            app->eshut_delta = 0;
            app->eshut_applied = 0;
            (void)venc_send_cmd('V', '0');
        } else {
            /* Row 5: In-Camera 2-Tap Uninstall Auto-Boot (surgical preload removal + sync) */
            if (app->sys_uninst_confirm == 0) {
                app->sys_uninst_confirm = 1;
            } else if (app->sys_uninst_confirm == 1) {
                sys_remove_abaycine_preload();
                app->sys_uninst_confirm = 2;
            }
        }
    }
    app->settings_dirty = 1u;
    app->settings_dirty_ms = cine_now_ms();
    app->dirty = 1u;
}

void cine_menu_handle_key(struct cine_app *app, uint32_t key) {
    if (key == KEY_MENU_PRESS) {
        app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
        app->dirty = 1u;
        return;
    }

    if (app->cm_focus_col == 0) {
        if (key == KEY_UP_PRESS || key == KEY_WHEEL_CCW) {
            app->cm_tab = (app->cm_tab + CM_TAB_COUNT - 1) % CM_TAB_COUNT;
            app->cm_item = 0;
            app->dirty = 1u;
        } else if (key == KEY_DOWN_PRESS || key == KEY_WHEEL_CW) {
            app->cm_tab = (app->cm_tab + 1) % CM_TAB_COUNT;
            app->cm_item = 0;
            app->dirty = 1u;
        } else if (key == KEY_RIGHT_PRESS || key == KEY_ENTER_PRESS) {
            app->cm_focus_col = 1;
            app->dirty = 1u;
        } else if (key == KEY_LEFT_PRESS) {
            app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
            app->dirty = 1u;
        }
    } else {
        if (key == KEY_UP_PRESS || key == KEY_WHEEL_CCW) {
            int n = tab_item_count(app->cm_tab);
            app->cm_item = (app->cm_item + n - 1) % n;
            app->dirty = 1u;
        } else if (key == KEY_DOWN_PRESS || key == KEY_WHEEL_CW) {
            int n = tab_item_count(app->cm_tab);
            app->cm_item = (app->cm_item + 1) % n;
            app->dirty = 1u;
        } else if (key == KEY_LEFT_PRESS) {
            app->cm_focus_col = 0;
            app->dirty = 1u;
        } else if (key == KEY_ENTER_PRESS || key == KEY_RIGHT_PRESS) {
            cine_menu_activate_item(app, app->cm_tab, app->cm_item);
        }
    }
}

void cine_menu_handle_touch(struct cine_app *app, int x, int y, int pressed) {
    if (!pressed) return;

    if (!ui_in_rect(x, y, CM_X, CM_Y, CM_W, CM_H) ||
        ui_in_rect(x, y, CM_CLOSE_X, CM_CLOSE_Y, CM_CLOSE_W, CM_CLOSE_H)) {
        app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
        app->dirty = 1u;
        return;
    }

    for (int t = 0; t < CM_TAB_COUNT; t++) {
        int ty = CM_TAB_Y + t * (CM_TAB_H + CM_TAB_GAP);
        if (ui_in_rect(x, y, CM_TAB_X, ty, CM_TAB_W, CM_TAB_H)) {
            app->cm_tab = t;
            app->cm_focus_col = 0;
            app->cm_item = 0;
            app->dirty = 1u;
            return;
        }
    }

    int n_items = tab_item_count(app->cm_tab);
    int ih = tab_item_h(app->cm_tab);
    int ig = tab_item_gap(app->cm_tab);
    for (int i = 0; i < n_items; i++) {
        int iy = CM_ITEM_Y + i * (ih + ig);
        if (ui_in_rect(x, y, CM_ITEM_X, iy, CM_ITEM_W, ih)) {
            app->cm_focus_col = 1;
            app->cm_item = i;
            cine_menu_activate_item(app, app->cm_tab, i);
            return;
        }
    }
}

static const char *venc_br_str(int idx) {
    if (idx == 1) return "150/100/150";
    if (idx == 2) return "200/194/200";
    if (idx == 3) return "300M (V90)";
    return "STOCK";
}

static const char *guide_str(int g) {
    static const char kGuides[GUIDE_COUNT][8] = {
        "OFF",    "2.76:1", "2.39:1", "2.35:1", "2.00:1",
        "1.90:1", "1.85:1", "16:9",   "1.66:1", "3:2",
        "1.43:1", "1.37:1", "4:3",    "5:4",    "1:1",
        "4:5",    "9:16"
    };
    if (g < 0 || g >= GUIDE_COUNT) return "OFF";
    return kGuides[g];
}

/* Compute exact frame rectangle (gx, gy, gw, gh) inside 640x480 screen for all 16 ratios */
static void guide_rect(int g, int *gx, int *gy, int *gw, int *gh) {
    /* Ratio * 100 for exact integer math (screen is 640x480, 16:9 live area ~640x360, 3:2 ~640x426) */
    static const uint16_t kRatio100[GUIDE_COUNT] = {
        0, 276, 239, 235, 200, 190, 185, 178, 166, 150, 143, 137, 133, 125, 100, 80, 56
    };
    *gx = 0; *gy = 36; *gw = 640; *gh = 408;
    if (g <= GUIDE_OFF || g >= GUIDE_COUNT) return;
    int r = (int)kRatio100[g];
    if (r >= 133) {
        /* Widescreen letterbox (full width 640, compute height) */
        int h = (640 * 100) / r;
        if (h > 408) h = 408;
        if (h < 120) h = 120;
        *gx = 0;
        *gw = 640;
        *gh = h;
        *gy = 240 - (h / 2);
    } else {
        /* Portrait / Square pillarbox (height 408, compute width) */
        int w = (408 * r) / 100;
        if (w > 640) w = 640;
        if (w < 160) w = 160;
        *gy = 36;
        *gh = 408;
        *gw = w;
        *gx = 320 - (w / 2);
    }
}

static void get_item_label_val(const struct cine_app *app, int tab, int item,
                               const char **out_name, char *val_buf, int val_cap) {
    val_buf[0] = '\0';
    if (tab == CM_TAB_HUD) {
        if (item == 0) {
            *out_name = L_HUD_GUIDE;
            (void)cine_str_append(val_buf, 0, val_cap, guide_str(app->frame_guide));
        } else if (item == 1) {
            *out_name = L_HUD_MATTE;
            (void)cine_str_append(val_buf, 0, val_cap, app->matte_dim ? "DIM 50%" : "LINE");
        } else if (item == 2) {
            *out_name = L_HUD_MARKS;
            const char *mk = "OFF";
            if (app->center_mark == 1) mk = "CROSS";
            else if (app->center_mark == 2) mk = "CORNERS";
            else if (app->center_mark == 3) mk = "BOTH";
            (void)cine_str_append(val_buf, 0, val_cap, mk);
        } else if (item == 3) {
            *out_name = L_HUD_CINEMA;
            const char *hm = "OFF";
            if (app->rec_tally == 1) hm = "BIG 6 HOME";
            else if (app->rec_tally == 2) hm = "MINI HUD";
            else if (app->rec_tally == 3) hm = "TALLY";
            (void)cine_str_append(val_buf, 0, val_cap, hm);
        } else {
            *out_name = L_HUD_DESQ;
            const char *dm = "OFF";
            if (app->ana_mode == 1) dm = "1.33x";
            else if (app->ana_mode == 2) dm = "1.5x";
            else if (app->ana_mode == 3) dm = "1.6x";
            (void)cine_str_append(val_buf, 0, val_cap, dm);
        }
    } else if (tab == CM_TAB_LOOK) {
        if (item == 0) {
            *out_name = L_LOOK_PICKER;
            (void)cine_str_append(val_buf, 0, val_cap, "56 LUTS");
        } else if (item == 1) {
            *out_name = L_LOOK_STR;
            int32_t slot = (app->lp_sel > 0) ? app->lp_sel : app->lp_last_sel;
            uint32_t pct = (slot >= 1 && slot <= app->lp_active_count)
                               ? (uint32_t)app->slot_adj[slot].strength10 * 10u : 100u;
            int p = cine_uint_append(val_buf, 0, val_cap, pct);
            (void)cine_str_append(val_buf, p, val_cap, "%");
        } else if (item == 2) {
            *out_name = L_LOOK_AB;
            (void)cine_str_append(val_buf, 0, val_cap,
                (app->lp_sel == 0) ? "STOCK" : (app->lp_ab_orig ? "ORIG" : "LUT ON"));
        } else if (item == 3) {
            *out_name = L_LOOK_LCD;
            const char *fm = "OFF";
            if (app->fc_mode == 1) fm = "FC REC.709";
            else if (app->fc_mode == 2) fm = "FC S-LOG3";
            else if (app->fc_mode == 3) fm = "FC ATOMOS";
            else if (app->fc_mode == 4) fm = "FC SKIN";
            else if (app->fc_mode == 5) fm = "SLOG3 709";
            else if (app->fc_mode == 6) fm = "SLOG3 CINE";
            else if (app->fc_mode == 7) fm = "HLG 709";
            (void)cine_str_append(val_buf, 0, val_cap, fm);
        } else {
            *out_name = L_LOOK_TINT;
            const char *tl = "STOCK";
            if (app->lcd_tint_mode == 1) tl = "MAG +1";
            else if (app->lcd_tint_mode == 2) tl = "MAG +2";
            else if (app->lcd_tint_mode == 3) tl = "WARM +1";
            else if (app->lcd_tint_mode == 4) tl = "WARM +2";
            else if (app->lcd_tint_mode == 5) tl = "COOL -1";
            else if (app->lcd_tint_mode == 6) tl = "COOL -2";
            else if (app->lcd_tint_mode == 7) tl = "GOLD FIX";
            (void)cine_str_append(val_buf, 0, val_cap, tl);
        }
    } else if (tab == CM_TAB_CINE) {
        if (item == 0) {
            *out_name = L_CINE_BR;
            (void)cine_str_append(val_buf, 0, val_cap, venc_br_str(app->venc_bitrate));
        } else if (item == 1) {
            *out_name = L_CINE_422;
            const char *cm = "OFF";
            if (app->venc_422 == 1) cm = "1080p";
            else if (app->venc_422 == 2) cm = "4K + HD";
            (void)cine_str_append(val_buf, 0, val_cap, cm);
        } else if (item == 2) {
            *out_name = L_CINE_GOP;
            const char *gm = "LONG-GOP";
            if (app->venc_gop == 1) gm = "SHORT-GOP";
            else if (app->venc_gop == 2) gm = "ALL-INTRA";
            (void)cine_str_append(val_buf, 0, val_cap, gm);
        } else if (item == 3) {
            *out_name = L_CINE_LOCK;
            const char *lm = "OFF";
            if (app->rec_lock_mode == 1) lm = "AWB";
            else if (app->rec_lock_mode == 2) lm = "AE";
            else if (app->rec_lock_mode == 3) lm = "AWB+AE";
            (void)cine_str_append(val_buf, 0, val_cap, lm);
        } else if (item == 4) {
            *out_name = L_CINE_OG;
            const char *om = "OFF";
            int valid_og_mode = (app->tel_mov_fmt == 0) ||
                                (app->tel_mov_fmt == 11 && app->tel_mov_fps == 3 && app->tel_mov_pal != 0);
            if (app->venc_opengate) om = app->og_tkhd_hooked ? "3:2 + LV" : "ON + LV";
            else if (!valid_og_mode) om = "4K 24p ONLY";
            (void)cine_str_append(val_buf, 0, val_cap, om);
        } else if (item == 5) {
            *out_name = L_CINE_NR;
            (void)cine_str_append(val_buf, 0, val_cap, app->venc_nr_off ? "NR OFF" : "STOCK");
        } else {
            *out_name = L_CINE_ECS;
            if (app->eshut_delta != 0) {
                int p = 0;
                int32_t d = app->eshut_delta;
                if (d > 0) val_buf[p++] = '+';
                else { val_buf[p++] = '-'; d = -d; }
                p = cine_uint_append(val_buf, p, val_cap, (uint32_t)d);
                (void)cine_str_append(val_buf, p, val_cap, "L");
            } else {
                (void)cine_str_append(val_buf, 0, val_cap, "OPEN");
            }
        }
    } else if (tab == CM_TAB_PHOTO) {
        if (item == 0) {
            *out_name = L_PHOTO_DBL;
            (void)cine_str_append(val_buf, 0, val_cap, "24MP");
        } else if (item == 1) {
            *out_name = L_PHOTO_AUTO2;
            (void)cine_str_append(val_buf, 0, val_cap, app->dbl_auto_stage ? "ON (STOP)" : "START");
        } else if (item == 2) {
            *out_name = L_PHOTO_PREV;
            (void)cine_str_append(val_buf, 0, val_cap, "OPEN");
        } else if (item == 3) {
            *out_name = L_PHOTO_FB;
            (void)cine_str_append(val_buf, 0, val_cap, app->fb_state ? "ACTIVE" : "OPEN");
        } else if (item == 4) {
            *out_name = L_PHOTO_BLINK;
            const char *bm = "OFF";
            if (app->frame_blink == 1)      bm = "WHITE+SND";
            else if (app->frame_blink == 2) bm = "GOLD+SND";
            else if (app->frame_blink == 3) bm = "CORNER+SND";
            else if (app->frame_blink == 4) bm = "BLINK ONLY";
            (void)cine_str_append(val_buf, 0, val_cap, bm);
        } else {
            *out_name = L_PHOTO_ESHUT;
            if (app->eshut_mode == 1)      (void)cine_str_append(val_buf, 0, val_cap, "1/10000s");
            else if (app->eshut_mode == 2) (void)cine_str_append(val_buf, 0, val_cap, "1/12800s");
            else if (app->eshut_mode == 3) (void)cine_str_append(val_buf, 0, val_cap, "1/16000s");
            else if (app->eshut_mode == 4) (void)cine_str_append(val_buf, 0, val_cap, "1/20000s");
            else if (app->eshut_mode == 5) (void)cine_str_append(val_buf, 0, val_cap, "1/25600s");
            else if (app->eshut_mode == 6) (void)cine_str_append(val_buf, 0, val_cap, "1/32000s");
            else                           (void)cine_str_append(val_buf, 0, val_cap, "OFF");
        }
    } else {
        if (item == 0) {
            *out_name = L_SYS_TRASH;
            (void)cine_str_append(val_buf, 0, val_cap, app->opt_hold_trash ? "ON" : "OFF");
        } else if (item == 1) {
            *out_name = L_SYS_SW_LOOK;
            (void)cine_str_append(val_buf, 0, val_cap, app->opt_swipe_picker ? "ON" : "OFF");
        } else if (item == 2) {
            *out_name = L_SYS_SW_MENU;
            (void)cine_str_append(val_buf, 0, val_cap, app->opt_swipe_menu ? "ON" : "OFF");
        } else if (item == 3) {
            *out_name = L_SYS_RESET;
            (void)cine_str_append(val_buf, 0, val_cap, "STOCK");
        } else {
            *out_name = L_SYS_UNINST;
            const char *uv = "REMOVE";
            if (app->sys_uninst_confirm == 1) uv = "CONFIRM?";
            else if (app->sys_uninst_confirm == 2) uv = "REMOVED!";
            (void)cine_str_append(val_buf, 0, val_cap, uv);
        }
    }
}

/* 1 = feature is active/ON, 0 = idle/OFF (drives the 6x6 emerald status dot) */
static int menu_item_is_on(const struct cine_app *app, int tab, int item) {
    if (tab == CM_TAB_HUD) {
        if (item == 0) return app->frame_guide != GUIDE_OFF;
        if (item == 1) return app->matte_dim != 0;
        if (item == 2) return app->center_mark != 0;
        if (item == 3) return app->rec_tally != 0;
        return app->ana_mode != 0;
    }
    if (tab == CM_TAB_LOOK) {
        int lut_on = (app->lp_sel > 0 && !app->lp_ab_orig);
        if (item == 0) return 0; /* action row: Open LookPicker */
        if (item == 1) {
            int32_t slot = (app->lp_sel > 0) ? app->lp_sel : app->lp_last_sel;
            return lut_on && slot >= 1 && slot <= app->lp_active_count &&
                   app->slot_adj[slot].strength10 > 0u;
        }
        if (item == 2) return lut_on;
        if (item == 3) return app->fc_mode != 0;
        return app->lcd_tint_mode != 0;
    }
    if (tab == CM_TAB_CINE) {
        if (item == 0) return app->venc_bitrate != 0;
        if (item == 1) return app->venc_422 != 0;
        if (item == 2) return app->venc_gop != 0;
        if (item == 3) return app->rec_lock_mode != 0;
        if (item == 4) return app->venc_opengate != 0;
        if (item == 5) return app->venc_nr_off != 0;
        return app->eshut_delta != 0;
    }
    if (tab == CM_TAB_PHOTO) {
        if (item == 1) return app->dbl_auto_stage != 0;
        if (item == 3) return app->fb_state != 0;
        if (item == 4) return app->frame_blink != 0;
        if (item == 5) return app->eshut_mode != 0;
        return 0; /* Double Exposure / Preview are action rows */
    }
    if (item == 0) return app->opt_hold_trash != 0;
    if (item == 1) return app->opt_swipe_picker != 0;
    if (item == 2) return app->opt_swipe_menu != 0;
    return 0; /* Reset All Mods */
}

void cine_menu_render(struct cine_app *app) {
    struct ui_ctx *ui = &app->ui;
    ui_begin_frame(ui);

    /* ABayCine Luxury Obsidian Glass & Champagne Gold palette */
    static const unsigned char kMenuObsidian[4]  = {  10,  12,  16, 240 };
    static const unsigned char kMenuHairline[4]  = {  36,  42,  56, 220 };
    static const unsigned char kMenuElevated[4]  = {  28,  34,  46, 248 };
    static const unsigned char kMenuGold[4]      = { 232, 168,  56, 255 };
    static const unsigned char kMenuGoldDim[4]   = { 136, 100,  36, 255 };
    static const unsigned char kMenuGoldSoft[4]  = {  44,  36,  22, 240 };
    static const unsigned char kMenuEmerald[4]   = {  52, 211, 153, 255 };
    static const unsigned char kMenuWhite[4]     = { 248, 250, 252, 255 };
    static const unsigned char kMenuSilver[4]    = { 205, 213, 225, 255 };
    static const unsigned char kMenuSlate[4]     = { 126, 138, 156, 255 };
    static const unsigned char kMenuPill[4]      = {  20,  25,  35, 240 };
    static const unsigned char kMenuPillFocus[4] = {  38,  45,  60, 250 };
    static const unsigned char kMenuPillOn[4]    = {  18,  42,  36, 245 };

    /* 1. Rounded Obsidian Glass container (smooth stepped corners, no sharp box) */
    ui_rounded_box(ui, CM_X, CM_Y, CM_W, CM_H, kMenuObsidian, kMenuHairline);

    /* 2. Refined top bar: gold accent + ABAYCINE + v4.6 + active LUT pill + DONE */
    ui_rect(ui, CM_X + 16, CM_Y + 14, 3, 20, kMenuGold, 0, 0);
    ui_text(ui, CM_X + 28, CM_Y + 10, 150, 28, "ABAYCINE",
            kMenuWhite, HALIGN_LEFT, 0.86f);
    ui_text(ui, CM_X + 164, CM_Y + 13, 64, 24, "v5.0.0",
            kMenuSlate, HALIGN_LEFT, 0.62f);

    char badge[36];
    int bp = 0;
    if (app->lp_sel == 0 || app->lp_ab_orig) {
        bp = cine_str_append(badge, bp, 36, "STOCK");
    } else {
        bp = cine_utf8_copy(badge, bp, 36, app->look_names[app->lp_sel], 15);
    }
    {
        int lut_active = (app->lp_sel > 0 && !app->lp_ab_orig);
        ui_rounded_pill(ui, CM_CLOSE_X - 184, CM_Y + 10, 172, 30,
                        lut_active ? kMenuGoldSoft : kMenuPill);
        ui_text(ui, CM_CLOSE_X - 178, CM_Y + 10, 160, 30, badge,
                lut_active ? kMenuGold : kMenuSlate, HALIGN_CENTER, 0.68f);
    }

    ui_rounded_pill(ui, CM_CLOSE_X, CM_CLOSE_Y, CM_CLOSE_W, CM_CLOSE_H, kMenuElevated);
    ui_text(ui, CM_CLOSE_X, CM_CLOSE_Y, CM_CLOSE_W, CM_CLOSE_H, L_DONE,
            kMenuSilver, HALIGN_CENTER, 0.68f);

    ui_rect(ui, CM_X + 16, CM_TOP_LINE_Y, CM_W - 32, 1, kMenuHairline, 0, 0);

    /* 3. Left rail: 5 clean rounded-pill tabs (no harsh lines or sharp corners) */
    static const char kTabNames[CM_TAB_COUNT][24] = {
        L_TAB_HUD, L_TAB_LOOK, L_TAB_CINE, L_TAB_PHOTO, L_TAB_SYS
    };
    static const char kSecTitles[CM_TAB_COUNT][32] = {
        L_SEC_HUD, L_SEC_LOOK, L_SEC_CINE, L_SEC_PHOTO, L_SEC_SYS
    };
    for (int t = 0; t < CM_TAB_COUNT; t++) {
        int ty = CM_TAB_Y + t * (CM_TAB_H + CM_TAB_GAP);
        int selected = (app->cm_tab == t);
        if (selected) {
            ui_rounded_pill(ui, CM_TAB_X, ty, CM_TAB_W, CM_TAB_H, kMenuElevated);
            ui_rect(ui, CM_TAB_X + 4, ty + 15, 3, CM_TAB_H - 30,
                    (app->cm_focus_col == 0) ? kMenuGold : kMenuGoldDim, 0, 0);
        }
        ui_text(ui, CM_TAB_X + 18, ty, CM_TAB_W - 24, CM_TAB_H,
                kTabNames[t], selected ? kMenuWhite : kMenuSlate,
                HALIGN_LEFT, 0.80f);
    }

    /* Subtle vertical hairline separating Left Rail and Right Content */
    ui_rect(ui, CM_DIVIDER_X, CM_TOP_LINE_Y + 12, 1, CM_H - 72, kMenuHairline, 0, 0);

    /* 4. Right content header: clean luxury title (no boxy border, no raw '<') */
    ui_text(ui, CM_PANEL_X + 8, CM_PANEL_Y, CM_PANEL_W - 16, CM_HEADER_H,
            kSecTitles[app->cm_tab], (app->cm_focus_col == 1) ? kMenuGold : kMenuSilver,
            HALIGN_LEFT, 0.80f);
    ui_rect(ui, CM_PANEL_X + 6, CM_PANEL_Y + CM_HEADER_H + 1, CM_PANEL_W - 12, 1,
            kMenuHairline, 0, 0);

    /* 5. Spacious 62px rows: rounded pill highlight + floating gold bar + clean value pill */
    int n_items = tab_item_count(app->cm_tab);
    int ih = tab_item_h(app->cm_tab);
    int ig = tab_item_gap(app->cm_tab);
    int pill_y_off = (ih - 30) / 2;
    for (int i = 0; i < n_items; i++) {
        int iy = CM_ITEM_Y + i * (ih + ig);
        int focused = (app->cm_focus_col == 1 && app->cm_item == i);
        int is_on = menu_item_is_on(app, app->cm_tab, i);

        if (focused) {
            ui_rounded_pill(ui, CM_PANEL_X, iy, CM_PANEL_W, ih, kMenuElevated);
            ui_rect(ui, CM_PANEL_X + 4, iy + 12, 3, ih - 24, kMenuGold, 0, 0);
        }

        const char *nm = "";
        char vl[24];
        get_item_label_val(app, app->cm_tab, i, &nm, vl, 24);
        ui_text(ui, CM_PANEL_X + 18, iy, 224, ih, nm,
                focused ? kMenuWhite : kMenuSilver, HALIGN_LEFT, 0.78f);

        int pill_x = CM_PANEL_X + CM_PANEL_W - 16 - 152;
        if (is_on) {
            ui_rect(ui, pill_x - 16, iy + (ih - 6) / 2, 6, 6,
                    kMenuEmerald, 0, 0);
        }
        ui_rounded_pill(ui, pill_x, iy + pill_y_off, 152, 30,
                        is_on ? kMenuPillOn : (focused ? kMenuPillFocus : kMenuPill));
        ui_text(ui, pill_x + 8, iy + pill_y_off, 136, 30, vl,
                is_on ? kMenuEmerald : (focused ? kMenuWhite : kMenuSlate),
                HALIGN_CENTER, 0.70f);
    }

    /* 6. Clean footer key hints (or 4:2:2 auto-reload status in CINE tab) */
    ui_rect(ui, CM_PANEL_X + 6, CM_FOOTER_LINE_Y, CM_PANEL_W - 12, 1,
            kMenuHairline, 0, 0);
    int show_422_tip = (app->cm_tab == CM_TAB_CINE && app->cine_422_reload_pending != 0u);
    const char *hint = show_422_tip
        ? "4:2:2 / Bitrate: Auto-reloads ISP on close"
        : ((app->cm_focus_col == 0) ? L_HINT_RAIL : L_HINT_ITEM);
    ui_text(ui, CM_PANEL_X + 6, CM_FOOTER_LINE_Y + 4, CM_PANEL_W - 12, 30,
            hint, show_422_tip ? kMenuGold : kMenuSlate, HALIGN_CENTER, 0.62f);

    /* 5. Canon/Fuji Auto Double Exposure Live View Pill */
    if (app->dbl_busy || app->dbl_auto_stage > 0 || app->dbl_saved_until_ms) {
        ui_rounded_pill(ui, 130, 44, 380, 34, CINE_COL_BG_GLASS);
        char msg[56];
        int mp = 0;
        if (app->dbl_busy) {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL BLENDING... ");
            mp = cine_uint_append(msg, mp, sizeof(msg), (uint32_t)app->dbl_pct);
            (void)cine_str_append(msg, mp, sizeof(msg), "%");
            int fw = (360 * app->dbl_pct) / 100;
            if (fw < 8) fw = 8;
            ui_rounded_pill(ui, 140, 72, fw, 4, CINE_COL_AMBER);
        } else if (app->dbl_saved_until_ms) {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL SAVED /DOUBLE/");
            (void)cine_str_append(msg, mp, sizeof(msg), app->dbl_out_name);
        } else if (app->dbl_auto_stage == 1) {
            (void)cine_str_append(msg, 0, sizeof(msg), "DBL 1/2 : SHOOT PHOTO 1");
        } else {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL 2/2 : SHOOT PHOTO 2 (");
            mp = cine_str_append(msg, mp, sizeof(msg), app->dbl_name_a);
            (void)cine_str_append(msg, mp, sizeof(msg), ")");
        }
        ui_text(ui, 136, 44, 368, 30, msg, CINE_COL_AMBER, HALIGN_CENTER, 0.70f);
    }

    /* 6. Focus Bracketing Live View Progress Pill */
    if (app->fb_state != 0 || app->fb_done_until_ms != 0u) {
        ui_rounded_pill(ui, 150, 44, 340, 34, CINE_COL_BG_GLASS);
        char fmsg[48];
        if (app->fb_state != 0) {
            int fp = cine_str_append(fmsg, 0, sizeof(fmsg), "FB ");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_cur);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), "/");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_total);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), " rc=");
            if (app->fb_last_rc < 0) {
                fp = cine_str_append(fmsg, fp, sizeof(fmsg), "-");
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)(-app->fb_last_rc));
            } else {
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_last_rc);
            }
            (void)cine_str_append(fmsg, fp, sizeof(fmsg), " (MENU)");
        } else {
            (void)cine_str_append(fmsg, 0, sizeof(fmsg), app->fb_status);
        }
        ui_text(ui, 156, 44, 328, 34, fmsg, CINE_COL_AMBER, HALIGN_CENTER, 0.68f);
    }

    ui_end_frame(ui);
    ui_set_visible(ui, 1);
}


/* =========================================================================
 * Full-Screen Sony FX6 / VENICE "BIG 6 (Home) Screen" (640x480)
 * Top 3: CODEC/BR | ISO | SHUTTER
 * Mid:   TCG 00:00:00 · STBY/REC · XAVC S · AWB-L/AE-L · BAT %
 * Bot 3: IRIS     | LOOK | WB
 * ========================================================================= */
/* Verified Sony ILCE-7C FW 2.03 ViewIdSoTable integer ViewIDs */
#define SONY_VIEW_ISO      105 /* 0x69: viewIsoSensitivity.so */
#define SONY_VIEW_SHUTTER  183 /* 0xb7: viewShutterSpeed.so */
#define SONY_VIEW_WB       213 /* 0xd5: viewWhiteBalance.so */

typedef void (*fn_vm_open_view_i_t)(int view_id, int tree_id);

static void big6_open_sony_view_id(struct cine_app *app, int view_id) {
    app->active_view = CINE_VIEW_NONE;
    app->big6_return_pending = 1u;
    app->big6_open_ms = cine_now_ms();
    app->big6_reopen_at_ms = 0u;
    ui_set_visible(&app->ui, 0);
    app->dirty = 0u;
    ((fn_vm_open_view_i_t)FN_VM_OPEN_VIEW)(view_id, 0x20000001);
}

void cine_big6_handle_key(struct cine_app *app, uint32_t key) {
    if (key == KEY_MENU_PRESS) {
        app->active_view = CINE_VIEW_NONE;
        if (app->rec_tally == 1) app->rec_tally = 0;
        app->dirty = 1u;
        return;
    }
    int cur = app->cm_item;
    if (cur < 0 || cur > 5) cur = 0;
    if (key == KEY_LEFT_PRESS || key == KEY_WHEEL_CCW) {
        app->cm_item = (cur + 5) % 6;
        app->dirty = 1u;
    } else if (key == KEY_RIGHT_PRESS || key == KEY_WHEEL_CW) {
        app->cm_item = (cur + 1) % 6;
        app->dirty = 1u;
    } else if (key == KEY_UP_PRESS || key == KEY_DOWN_PRESS) {
        app->cm_item = (cur + 3) % 6;
        app->dirty = 1u;
    } else if (key == KEY_ENTER_PRESS) {
        if (cur == 0) {
            app->venc_bitrate = (app->venc_bitrate + 1) % 3;
            (void)venc_send_cmd('B', (char)('0' + app->venc_bitrate));
            app->dirty = 1u;
        } else if (cur == 1) {
            big6_open_sony_view_id(app, SONY_VIEW_ISO);
        } else if (cur == 2) {
            big6_open_sony_view_id(app, SONY_VIEW_SHUTTER);
        } else if (cur == 4) {
            cine_lp_open(app);
        } else if (cur == 5) {
            big6_open_sony_view_id(app, SONY_VIEW_WB);
        } else {
            app->dirty = 1u;
        }
    }
}

void cine_big6_handle_touch(struct cine_app *app, int x, int y, int pressed) {
    if (!pressed) return;
    /* Top 3 tiles (y = 0..138) */
    if (y < 138) {
        if (x < 213) {
            app->cm_item = 0;
            app->venc_bitrate = (app->venc_bitrate + 1) % 3;
            (void)venc_send_cmd('B', (char)('0' + app->venc_bitrate));
            app->dirty = 1u;
        } else if (x < 426) {
            app->cm_item = 1;
            big6_open_sony_view_id(app, SONY_VIEW_ISO);
        } else {
            app->cm_item = 2;
            big6_open_sony_view_id(app, SONY_VIEW_SHUTTER);
        }
        return;
    }
    /* Bottom 3 tiles (y = 342..480) */
    if (y > 342) {
        if (x < 213) {
            app->cm_item = 3;
            app->dirty = 1u;
        } else if (x < 426) {
            app->cm_item = 4;
            cine_lp_open(app);
        } else {
            app->cm_item = 5;
            big6_open_sony_view_id(app, SONY_VIEW_WB);
        }
        return;
    }
    /* Middle band: tap REC LOCK (x=360..515, y=270..335) -> cycle lock */
    if (ui_in_rect(x, y, 360, 270, 155, 65)) {
        app->rec_lock_mode = (app->rec_lock_mode + 1) % 4;
        if (app->rec_lock_mode == 0) cine_tel_release_locks(app);
        app->dirty = 1u;
        return;
    }
    /* Tap [EXIT] button (x=520..635, y=270..335) -> exit BIG 6 Home to Live View */
    if (ui_in_rect(x, y, 520, 270, 115, 65)) {
        app->active_view = CINE_VIEW_NONE;
        if (app->rec_tally == 1) app->rec_tally = 0;
        app->dirty = 1u;
    }
}

void cine_big6_render(struct cine_app *app) {
    struct ui_ctx *ui = &app->ui;
    ui_begin_frame(ui);

    static const unsigned char COL_PURE_BLK[4]  = {   0,   0,   0, 255 };
    static const unsigned char COL_VEN_MID[4]   = {  38,  38,  38, 255 }; /* Authentic Sony VENICE charcoal band */
    static const unsigned char COL_VEN_LINE[4]  = { 112, 112, 112, 255 }; /* Authentic 3px VENICE gray dividers */
    static const unsigned char COL_FX6_DIM[4]   = { 196, 200, 206, 255 };
    static const unsigned char COL_NEON_GRN[4]  = {  64, 232,  96, 255 }; /* Bright VENICE Stby green */

    /* 1. Pure Pitch-Black Top & Bottom + VENICE Charcoal Middle Band */
    ui_rect(ui, 0,   0, 640, 137, COL_PURE_BLK, 0, 0);
    ui_rect(ui, 0, 137, 640,   3, COL_VEN_LINE, 0, 0);
    ui_rect(ui, 0, 140, 640, 200, COL_VEN_MID,  0, 0);
    ui_rect(ui, 0, 340, 640,   3, COL_VEN_LINE, 0, 0);
    ui_rect(ui, 0, 343, 640, 137, COL_PURE_BLK, 0, 0);

    /* Authentic 3px Vertical Dividers (Top & Bottom bands only) */
    ui_rect(ui, 212,   0, 3, 137, COL_VEN_LINE, 0, 0);
    ui_rect(ui, 425,   0, 3, 137, COL_VEN_LINE, 0, 0);
    ui_rect(ui, 212, 343, 3, 137, COL_VEN_LINE, 0, 0);
    ui_rect(ui, 425, 343, 3, 137, COL_VEN_LINE, 0, 0);

    /* Format live strings */
    char v_cod[16], v_iso[16], v_sh[16], v_ap[12], v_lut[16], v_wb[14];

    if (app->venc_bitrate == 2)      (void)cine_str_append(v_cod, 0, sizeof(v_cod), "200M");
    else if (app->venc_bitrate == 1) (void)cine_str_append(v_cod, 0, sizeof(v_cod), "150M");
    else                             (void)cine_str_append(v_cod, 0, sizeof(v_cod), "STOCK");

    if (app->tel_iso > 0) {
        int ip = 0;
        if (app->tel_iso_auto) ip = cine_str_append(v_iso, ip, sizeof(v_iso), "A ");
        (void)cine_uint_append(v_iso, ip, sizeof(v_iso), (uint32_t)app->tel_iso);
    } else if (app->tel_iso_auto) {
        (void)cine_str_append(v_iso, 0, sizeof(v_iso), "AUTO");
    } else {
        (void)cine_str_append(v_iso, 0, sizeof(v_iso), "---");
    }

    if (app->tel_shutter_num > 0 && app->tel_shutter_den > 1) {
        int sp = cine_uint_append(v_sh, 0, sizeof(v_sh), (uint32_t)app->tel_shutter_num);
        sp = cine_str_append(v_sh, sp, sizeof(v_sh), "/");
        (void)cine_uint_append(v_sh, sp, sizeof(v_sh), (uint32_t)app->tel_shutter_den);
    } else if (app->tel_shutter_num > 0) {
        int sp = cine_uint_append(v_sh, 0, sizeof(v_sh), (uint32_t)app->tel_shutter_num);
        (void)cine_str_append(v_sh, sp, sizeof(v_sh), "\"");
    } else {
        (void)cine_str_append(v_sh, 0, sizeof(v_sh), "---");
    }

    if (app->tel_fnum100 > 0) {
        int w = app->tel_fnum100 / 100;
        int d = (app->tel_fnum100 % 100) / 10;
        int ap = cine_str_append(v_ap, 0, sizeof(v_ap), "F");
        ap = cine_uint_append(v_ap, ap, sizeof(v_ap), (uint32_t)w);
        if (w < 10) {
            ap = cine_str_append(v_ap, ap, sizeof(v_ap), ".");
            (void)cine_uint_append(v_ap, ap, sizeof(v_ap), (uint32_t)d);
        }
    } else {
        (void)cine_str_append(v_ap, 0, sizeof(v_ap), "F--");
    }

    if (app->lp_sel > 0 && !app->lp_ab_orig) {
        (void)cine_utf8_copy(v_lut, 0, sizeof(v_lut), app->look_names[app->lp_sel], 10);
    } else {
        (void)cine_str_append(v_lut, 0, sizeof(v_lut), "Stock");
    }

    if (app->tel_wb_mode == 14 && app->tel_wb_kelvin > 0) {
        int wp = cine_uint_append(v_wb, 0, sizeof(v_wb), (uint32_t)app->tel_wb_kelvin);
        (void)cine_str_append(v_wb, wp, sizeof(v_wb), "K");
    } else {
        const char *wbs = "AWB";
        switch (app->tel_wb_mode) {
            case 2:  wbs = "DAY";  break;
            case 3:  wbs = "SHD";  break;
            case 4:  wbs = "CLD";  break;
            case 5:  case 6: case 7: case 8: wbs = "FLR"; break;
            case 9:  wbs = "TNG";  break;
            case 10: wbs = "FLSH"; break;
            case 11: wbs = "C1";   break;
            case 12: wbs = "C2";   break;
            case 13: wbs = "C3";   break;
            default: wbs = (app->tel_wb_mode == 1) ? "AWB" : "---"; break;
        }
        (void)cine_str_append(v_wb, 0, sizeof(v_wb), wbs);
    }

    int cur = app->cm_item;

    /* 2. Top 3 VENICE Tiles: Small Label ON TOP, Huge Crisp White Value BELOW */
    static const char kTopHdr[3][10] = { "Bitrate", "ISO", "Shutter" };
    const char *top_vals[3] = { v_cod, v_iso, v_sh };
    for (int i = 0; i < 3; i++) {
        int bx = i * 213;
        if (cur == i) {
            ui_rect(ui, bx + 4, 4, 204, 129, COL_PURE_BLK, CINE_COL_AMBER, 2);
        }
        ui_text(ui, bx + 4, 14, 204, 26, kTopHdr[i], COL_FX6_DIM, HALIGN_CENTER, 0.78f);
        ui_text(ui, bx + 4, 48, 204, 78, top_vals[i], CINE_COL_TEXT_WHITE, HALIGN_CENTER, 1.56f);
    }

    /* 3. Middle VENICE Charcoal Telemetry Band (y = 140..340) */
    char tcg[24];
    int hh = app->tel_rec_sec / 3600;
    int mm = (app->tel_rec_sec % 3600) / 60;
    int ss = app->tel_rec_sec % 60;
    int tp = cine_str_append(tcg, 0, sizeof(tcg), "TCG  ");
    if (hh < 10) tp = cine_str_append(tcg, tp, sizeof(tcg), "0");
    tp = cine_uint_append(tcg, tp, sizeof(tcg), (uint32_t)hh);
    tp = cine_str_append(tcg, tp, sizeof(tcg), ":");
    if (mm < 10) tp = cine_str_append(tcg, tp, sizeof(tcg), "0");
    tp = cine_uint_append(tcg, tp, sizeof(tcg), (uint32_t)mm);
    tp = cine_str_append(tcg, tp, sizeof(tcg), ":");
    if (ss < 10) tp = cine_str_append(tcg, tp, sizeof(tcg), "0");
    (void)cine_uint_append(tcg, tp, sizeof(tcg), (uint32_t)ss);
    ui_text(ui, 18, 152, 330, 44, tcg, CINE_COL_TEXT_WHITE, HALIGN_LEFT, 1.18f);

    /* Right Top: Batt % */
    char bat_buf[18];
    if (app->tel_batt >= 0) {
        int bp = cine_str_append(bat_buf, 0, sizeof(bat_buf), "Batt  ");
        bp = cine_uint_append(bat_buf, bp, sizeof(bat_buf), (uint32_t)app->tel_batt);
        (void)cine_str_append(bat_buf, bp, sizeof(bat_buf), "%");
    } else {
        (void)cine_str_append(bat_buf, 0, sizeof(bat_buf), "Batt  --");
    }
    const unsigned char *bat_col = (app->tel_batt >= 0 && app->tel_batt <= 15)
        ? CINE_COL_RED : CINE_COL_TEXT_WHITE;
    ui_text(ui, 440, 150, 180, 30, bat_buf, bat_col, HALIGN_RIGHT, 0.86f);

    /* Middle Rows: STBY (neon green) / REC (red) + Sony-style SD icon + Remaining Time under STBY */
    ui_text(ui, 32, 212, 118, 38, app->tel_is_rec ? "REC" : "STBY",
            app->tel_is_rec ? CINE_COL_RED : COL_NEON_GRN, HALIGN_LEFT, 0.96f);

    if (app->tel_rem_min >= 0) {
        char rem_buf[16];
        int rp = 0;
        int rh = app->tel_rem_min / 60;
        int rm = app->tel_rem_min % 60;
        if (rh > 0) {
            rp = cine_uint_append(rem_buf, rp, sizeof(rem_buf), (uint32_t)rh);
            rp = cine_str_append(rem_buf, rp, sizeof(rem_buf), "h");
            if (rm < 10) rp = cine_str_append(rem_buf, rp, sizeof(rem_buf), "0");
            rp = cine_uint_append(rem_buf, rp, sizeof(rem_buf), (uint32_t)rm);
            (void)cine_str_append(rem_buf, rp, sizeof(rem_buf), "m");
        } else {
            rp = cine_uint_append(rem_buf, rp, sizeof(rem_buf), (uint32_t)rm);
            (void)cine_str_append(rem_buf, rp, sizeof(rem_buf), "m");
        }
        const unsigned char *rem_col = (app->tel_rem_min < 3) ? CINE_COL_RED
                                     : (app->tel_rem_min < 10) ? CINE_COL_AMBER : COL_FX6_DIM;
        /* Crisp Sony-style SD card icon (14x18 with chamfered top-right corner + 2 pin notches) */
        ui_rect(ui, 34, 258, 10,  4, rem_col,     0, 0);
        ui_rect(ui, 34, 262, 14, 14, rem_col,     0, 0);
        ui_rect(ui, 36, 264, 10, 10, COL_VEN_MID, 0, 0);
        ui_rect(ui, 37, 259,  2,  3, COL_VEN_MID, 0, 0);
        ui_rect(ui, 41, 259,  2,  3, COL_VEN_MID, 0, 0);
        ui_text(ui, 54, 254, 110, 26, rem_buf, rem_col, HALIGN_LEFT, 0.72f);
    }

    const char *fps_s = "";
    /* 100% Hardware-verified FW 2.03:
     *   0x010704fd == 1 is NTSC, 0 is PAL
     *   FPS (0x01070cd9 / 0x01071468): 1=60p/50p, 2=30p/25p, 3=24p, 4=120p/100p
     *   BR  (0x01071459 / 0x01071469): 14=100M, 11=60M, 10=50M, 6=25M, 4=16M */
    int is_ntsc = (app->tel_mov_pal != 0);
    if (app->tel_mov_fps == 1)      fps_s = is_ntsc ? "60p"  : "50p";
    else if (app->tel_mov_fps == 2) fps_s = is_ntsc ? "30p"  : "25p";
    else if (app->tel_mov_fps == 3) fps_s = "24p";
    else if (app->tel_mov_fps == 4) fps_s = is_ntsc ? "120p" : "100p";

    int br_mbps = 0;
    if (app->tel_mov_br == 14)      br_mbps = 100;
    else if (app->tel_mov_br == 11) br_mbps = 60;
    else if (app->tel_mov_br == 10) br_mbps = 50;
    else if (app->tel_mov_br == 6)  br_mbps = 25;
    else if (app->tel_mov_br == 4)  br_mbps = 16;

    /* Reflect active ABayCine upgraded VENC bitrate across ALL 25 XAVC S 4K & HD presets */
    if (app->tel_mov_fmt == 11) {
        if (app->venc_bitrate == 3)      br_mbps = 300;
        else if (app->venc_bitrate == 2) br_mbps = 200;
        else if (app->venc_bitrate == 1) br_mbps = 150;
    } else if (app->tel_mov_fmt == 10 && app->tel_mov_fps == 4) {
        if (app->venc_bitrate >= 2)      br_mbps = 200;
        else if (app->venc_bitrate == 1) br_mbps = 150;
    } else if (app->tel_mov_fmt == 10) {
        if (app->venc_bitrate >= 2)      br_mbps = 194;
        else if (app->venc_bitrate == 1) br_mbps = 100;
    }

    char row1[32], row2[36];
    int r1 = cine_str_append(row1, 0, sizeof(row1), "FF  ");
    if (app->tel_mov_fmt == 11)      r1 = cine_str_append(row1, r1, sizeof(row1), "XAVC S 4K");
    else if (app->tel_mov_fmt == 10) r1 = cine_str_append(row1, r1, sizeof(row1), "XAVC S HD");
    else if (app->tel_mov_fmt == 3)  r1 = cine_str_append(row1, r1, sizeof(row1), "AVCHD");
    else                             r1 = cine_str_append(row1, r1, sizeof(row1), "XAVC S");
    if (fps_s[0]) {
        r1 = cine_str_append(row1, r1, sizeof(row1), "  ");
        (void)cine_str_append(row1, r1, sizeof(row1), fps_s);
    }

    int r2 = 0;
    if (br_mbps > 0) {
        r2 = cine_uint_append(row2, r2, sizeof(row2), (uint32_t)br_mbps);
        r2 = cine_str_append(row2, r2, sizeof(row2), "M  ");
    }
    int is_422_active = (app->venc_422 >= 2 && app->tel_mov_fmt == 11) ||
                        (app->venc_422 >= 1 && app->tel_mov_fmt == 10);
    (void)cine_str_append(row2, r2, sizeof(row2),
                          is_422_active ? "4:2:2 10bit" : "4:2:0 8bit");

    ui_text(ui, 170, 208, 370, 28, row1, CINE_COL_TEXT_WHITE, HALIGN_LEFT, 0.78f);
    ui_text(ui, 170, 246, 370, 28, row2,
            is_422_active ? CINE_COL_AMBER : CINE_COL_TEXT_WHITE, HALIGN_LEFT, 0.78f);

    /* Vertical 2-Channel VENICE / FX6 Audio VU Meter (15 native Sony dB segments + Peak Hold) */
    static const unsigned char COL_VU_OFF[4]  = {  24,  24,  26, 255 };
    static const unsigned char COL_VU_TICK[4] = { 130, 134, 140, 255 };
    int vu_lv[2] = { app->tel_audio_l,    app->tel_audio_r };
    int vu_pk[2] = { app->tel_audio_pk_l, app->tel_audio_pk_r };
    for (int ch = 0; ch < 2; ch++) {
        int vx = 570 + ch * 24;
        for (int s = 0; s < 15; s++) {
            int sy = 260 - s * 5; /* s=0 bottom (260), s=14 top (190), 3px bar + 2px gap */
            int lit = (s < vu_lv[ch]) || (vu_pk[ch] > 0 && s == (vu_pk[ch] - 1));
            const unsigned char *sc = COL_VU_OFF;
            if (lit) {
                if (s >= 13)      sc = CINE_COL_RED;   /* -3dB .. 0dB clip */
                else if (s >= 10) sc = CINE_COL_AMBER; /* -12dB .. -6dB */
                else              sc = COL_NEON_GRN;   /* safe green zone */
            }
            ui_rect(ui, vx, sy, 16, 3, sc, 0, 0);
        }
    }
    /* Subtle VENICE center dB reference ticks between CH1 and CH2 (-12dB, -6dB, 0dB) */
    ui_rect(ui, 589, 211, 2, 2, COL_VU_TICK, 0, 0);
    ui_rect(ui, 589, 201, 2, 2, CINE_COL_AMBER, 0, 0);
    ui_rect(ui, 589, 191, 2, 2, CINE_COL_RED, 0, 0);
    ui_text(ui, 570, 267, 16, 18, "1", COL_FX6_DIM, HALIGN_CENTER, 0.56f);
    ui_text(ui, 594, 267, 16, 18, "2", COL_FX6_DIM, HALIGN_CENTER, 0.56f);

    /* Bottom-Right of Charcoal Band: REC Auto Lock + [EXIT] */
    const char *lk_str = "Lock: OFF";
    if (app->rec_lock_mode == 1)      lk_str = "Lock: AWB";
    else if (app->rec_lock_mode == 2) lk_str = "Lock: AE";
    else if (app->rec_lock_mode == 3) lk_str = "Lock: BOTH";
    ui_text(ui, 360, 298, 155, 30, lk_str,
            app->rec_lock_mode ? CINE_COL_AMBER : COL_FX6_DIM, HALIGN_RIGHT, 0.74f);
    ui_text(ui, 530, 298, 90, 30, "[EXIT]", CINE_COL_TEXT_WHITE, HALIGN_RIGHT, 0.74f);

    /* 4. Bottom 3 VENICE Tiles: Huge Crisp White Value ON TOP, Small Label BELOW */
    static const char kBotHdr[3][10] = { "Iris", "Look", "WB" };
    const char *bot_vals[3] = { v_ap, v_lut, v_wb };
    for (int i = 0; i < 3; i++) {
        int bx = i * 213;
        if (cur == (i + 3)) {
            ui_rect(ui, bx + 4, 347, 204, 129, COL_PURE_BLK, CINE_COL_AMBER, 2);
        }
        ui_text(ui, bx + 4, 356, 204, 78, bot_vals[i], CINE_COL_TEXT_WHITE, HALIGN_CENTER, (i == 1) ? 1.05f : 1.56f);
        ui_text(ui, bx + 4, 442, 204, 26, kBotHdr[i], COL_FX6_DIM, HALIGN_CENTER, 0.78f);
    }

    /* 6. Focus Bracketing Live View Progress Pill */
    if (app->fb_state != 0 || app->fb_done_until_ms != 0u) {
        ui_rounded_pill(ui, 150, 44, 340, 34, CINE_COL_BG_GLASS);
        char fmsg[48];
        if (app->fb_state != 0) {
            int fp = cine_str_append(fmsg, 0, sizeof(fmsg), "FB ");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_cur);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), "/");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_total);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), " rc=");
            if (app->fb_last_rc < 0) {
                fp = cine_str_append(fmsg, fp, sizeof(fmsg), "-");
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)(-app->fb_last_rc));
            } else {
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_last_rc);
            }
            (void)cine_str_append(fmsg, fp, sizeof(fmsg), " (MENU)");
        } else {
            (void)cine_str_append(fmsg, 0, sizeof(fmsg), app->fb_status);
        }
        ui_text(ui, 156, 44, 328, 34, fmsg, CINE_COL_AMBER, HALIGN_CENTER, 0.68f);
    }

    ui_end_frame(ui);
    ui_set_visible(ui, 1);
}


/* =========================================================================
 * Clean Cinema Live View Overlays (Guides, Markers, Tally, ARRI IRE Legend)
 * ========================================================================= */
void cine_hud_render(struct cine_app *app) {
    struct ui_ctx *ui = &app->ui;
    if (app->playback_active || app->hud_suppressed) {
        ui_set_visible(ui, 0);
        return;
    }

    int need_hud = (app->frame_guide != GUIDE_OFF ||
                    app->center_mark != 0 ||
                    app->rec_tally != 0 ||
                    (app->fc_mode >= 1 && app->fc_mode <= 4) ||
                    app->dbl_auto_stage > 0 ||
                    app->dbl_busy != 0 ||
                    app->dbl_saved_until_ms != 0u ||
                    app->fb_state != 0 ||
                    app->fb_done_until_ms != 0u ||
                    app->blink_until_ms != 0u ||
                    app->eshut_mode != 0 ||
                    app->eshut_delta != 0);
    if (!need_hud) {
        ui_set_visible(ui, 0);
        return;
    }

    ui_begin_frame(ui);

    /* 1. All 16 Real Aspect Ratio Frame Guides (+ optional 50% Cinema Matte Shading) */
    int gx = 0, gy = 36, gw = 640, gh = 408;
    guide_rect(app->frame_guide, &gx, &gy, &gw, &gh);
    if (app->frame_guide != GUIDE_OFF) {
        if (gx == 0) {
            /* Letterbox (horizontal bars) */
            if (app->matte_dim) {
                if (gy > 36) ui_rect(ui, 0, 36, 640, gy - 36, CINE_COL_MATTE, 0, 0);
                if (gy + gh < 444) ui_rect(ui, 0, gy + gh, 640, 444 - (gy + gh), CINE_COL_MATTE, 0, 0);
            }
            ui_rect(ui, 12, gy, 616, 1, CINE_COL_GUIDE, 0, 0);
            ui_rect(ui, 12, gy + gh, 616, 1, CINE_COL_GUIDE, 0, 0);
        } else {
            /* Pillarbox (vertical bars) */
            if (app->matte_dim) {
                ui_rect(ui, 0, 36, gx, 408, CINE_COL_MATTE, 0, 0);
                ui_rect(ui, gx + gw, 36, 640 - (gx + gw), 408, CINE_COL_MATTE, 0, 0);
            }
            ui_rect(ui, gx, 36, 1, 408, CINE_COL_GUIDE, 0, 0);
            ui_rect(ui, gx + gw, 36, 1, 408, CINE_COL_GUIDE, 0, 0);
        }
    }

    /* 2. 4 White L-Shaped Cinema Corner Brackets (aligned to active guide!) */
    if (app->center_mark == 2 || app->center_mark == 3) {
        int lx0 = gx + 14, lx1 = gx + gw - 14;
        int ly0 = gy + 12, ly1 = gy + gh - 12;
        ui_rect(ui, lx0, ly0, 22, 2, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx0, ly0, 2, 22, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx1 - 22, ly0, 22, 2, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx1 - 2,  ly0, 2, 22, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx0, ly1 - 2, 22, 2, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx0, ly1 - 22, 2, 22, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx1 - 22, ly1 - 2, 22, 2, CINE_COL_GUIDE, 0, 0);
        ui_rect(ui, lx1 - 2,  ly1 - 22, 2, 22, CINE_COL_GUIDE, 0, 0);
    }

    /* 3. Center Crosshair (when Markers = CROSS or BOTH) */
    if (app->center_mark == 1 || app->center_mark == 3) {
        ui_rect(ui, 311, 240, 19, 2, CINE_COL_AMBER, 0, 0);
        ui_rect(ui, 319, 231, 2, 19, CINE_COL_AMBER, 0, 0);
    }

    /* 4. Real Live 4-Edge Red REC Tally Frame (Sony FX3/FX6 style — lights up ONLY while recording!) */
    if ((app->rec_tally == 2 || app->rec_tally == 3) && app->tel_is_rec) {
        ui_rect(ui, 0, 36, 640, 3, CINE_COL_RED, 0, 0);
        ui_rect(ui, 0, 441, 640, 3, CINE_COL_RED, 0, 0);
        ui_rect(ui, 0, 36, 3, 408, CINE_COL_RED, 0, 0);
        ui_rect(ui, 637, 36, 3, 408, CINE_COL_RED, 0, 0);
    }

    /* 4a. Sony a1 / Nikon Z8 Silent Shutter Frame Blink (crisp 4px border + 2px dark shadow, 45ms) */
    if (app->blink_until_ms != 0u && app->frame_blink != 0) {
        static const unsigned char COL_BLINK_W[4]  = { 255, 255, 255, 250 };
        static const unsigned char COL_BLINK_BK[4] = {   0,   0,   0, 210 };
        const unsigned char *bc = (app->frame_blink == 2) ? CINE_COL_AMBER : COL_BLINK_W;
        if (app->frame_blink == 3) {
            /* Thick 4-corner L-brackets with dark contrast edge (zero center obstruction) */
            ui_rect(ui, 0, 0, 76, 8, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 0, 0, 8, 76, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 564, 0, 76, 8, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 632, 0, 8, 76, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 0, 472, 76, 8, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 0, 404, 8, 76, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 564, 472, 76, 8, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 632, 404, 8, 76, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 0, 0, 74, 5, bc, 0, 0);
            ui_rect(ui, 0, 0, 5, 74, bc, 0, 0);
            ui_rect(ui, 566, 0, 74, 5, bc, 0, 0);
            ui_rect(ui, 635, 0, 5, 74, bc, 0, 0);
            ui_rect(ui, 0, 475, 74, 5, bc, 0, 0);
            ui_rect(ui, 0, 406, 5, 74, bc, 0, 0);
            ui_rect(ui, 566, 475, 74, 5, bc, 0, 0);
            ui_rect(ui, 635, 406, 5, 74, bc, 0, 0);
        } else {
            /* Authentic Sony a1 / Nikon Z8 double-contrast perimeter frame (4px bright + 2px dark inner edge) */
            ui_rect(ui, 4, 4, 632, 2, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 4, 474, 632, 2, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 4, 4, 2, 472, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 634, 4, 2, 472, COL_BLINK_BK, 0, 0);
            ui_rect(ui, 0, 0, 640, 4, bc, 0, 0);
            ui_rect(ui, 0, 476, 640, 4, bc, 0, 0);
            ui_rect(ui, 0, 0, 4, 480, bc, 0, 0);
            ui_rect(ui, 636, 0, 4, 480, bc, 0, 0);
        }
    }

    /* 4b. Hardware LCD False Color 15-step IRE Legend (drawn on Live View when active) */
    if (app->fc_mode >= 1 && app->fc_mode <= 4 && app->rec_tally != 2) {
        cine_fc_render_legend(app, ui);
    }

    /* 4c. Live View MINI HUD (Top Status Bar + Bottom 6-Tile Strip) */
    if (app->rec_tally == 2) {
        /* Top Cinema Strip (y = 0..34) */
        ui_rect(ui, 0, 0, 640, 34, CINE_COL_BG_DARK, 0, 0);

        /* Left: STBY / REC + live elapsed MM:SS */
        char rec_buf[20];
        if (app->tel_is_rec) {
            int mm = app->tel_rec_sec / 60;
            int ss = app->tel_rec_sec % 60;
            int rp = cine_str_append(rec_buf, 0, sizeof(rec_buf), "REC ");
            if (mm < 10) rp = cine_str_append(rec_buf, rp, sizeof(rec_buf), "0");
            rp = cine_uint_append(rec_buf, rp, sizeof(rec_buf), (uint32_t)mm);
            rp = cine_str_append(rec_buf, rp, sizeof(rec_buf), ":");
            if (ss < 10) rp = cine_str_append(rec_buf, rp, sizeof(rec_buf), "0");
            (void)cine_uint_append(rec_buf, rp, sizeof(rec_buf), (uint32_t)ss);
            ui_rect(ui, 8, 5, 114, 24, CINE_COL_RED, 0, 0);
            ui_text(ui, 10, 5, 110, 24, rec_buf, CINE_COL_TEXT_WHITE, HALIGN_CENTER, 0.72f);
        } else {
            ui_rect(ui, 8, 5, 86, 24, CINE_COL_BG_CARD, CINE_COL_BORDER, 1);
            ui_text(ui, 10, 5, 82, 24, "STBY", CINE_COL_TEXT_DIM, HALIGN_CENTER, 0.72f);
        }

        /* Codec / VENC Badge */
        char cod_buf[24];
        int cp = 0;
        if (app->venc_bitrate == 3)      cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), "300M");
        else if (app->venc_bitrate == 2) cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), "200M");
        else if (app->venc_bitrate == 1) cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), "150M");
        else                             cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), "STOCK");
        if (app->venc_gop == 2)          cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), " S-I");
        else if (app->venc_gop == 1)     cp = cine_str_append(cod_buf, cp, sizeof(cod_buf), " SG");
        if (app->venc_422) {
            (void)cine_str_append(cod_buf, cp, sizeof(cod_buf), " 10b422");
        }
        ui_rect(ui, 130, 5, 152, 24, CINE_COL_BG_CARD,
                (app->venc_bitrate || app->venc_422) ? CINE_COL_AMBER : CINE_COL_BORDER, 1);
        ui_text(ui, 132, 5, 148, 24, cod_buf,
                (app->venc_bitrate || app->venc_422) ? CINE_COL_AMBER : CINE_COL_TEXT_WHITE,
                HALIGN_CENTER, 0.66f);

        /* Live Lock Badges (AWB-L / AE-L) */
        if (app->tel_awbl_active || app->tel_ael_active || app->rec_awb_locked || app->rec_ae_locked) {
            char lkb[20];
            int lp = 0;
            if (app->tel_awbl_active || app->rec_awb_locked) {
                lp = cine_str_append(lkb, lp, sizeof(lkb), "AWB-L");
            }
            if (app->tel_ael_active || app->rec_ae_locked) {
                if (lp > 0) lp = cine_str_append(lkb, lp, sizeof(lkb), " ");
                (void)cine_str_append(lkb, lp, sizeof(lkb), "AE-L");
            }
            ui_rect(ui, 290, 5, 120, 24, CINE_COL_AMBER, 0, 0);
            ui_text(ui, 292, 5, 116, 24, lkb, CINE_COL_TEXT_DARK, HALIGN_CENTER, 0.66f);
        }

        /* Right: Battery % */
        char bat_buf[16];
        if (app->tel_batt >= 0) {
            int bp = cine_str_append(bat_buf, 0, sizeof(bat_buf), "BAT ");
            bp = cine_uint_append(bat_buf, bp, sizeof(bat_buf), (uint32_t)app->tel_batt);
            (void)cine_str_append(bat_buf, bp, sizeof(bat_buf), "%");
        } else {
            (void)cine_str_append(bat_buf, 0, sizeof(bat_buf), "BAT --");
        }
        const unsigned char *bat_col = (app->tel_batt >= 0 && app->tel_batt <= 15)
            ? CINE_COL_RED : CINE_COL_TEAL;
        ui_rect(ui, 536, 5, 96, 24, CINE_COL_BG_CARD, CINE_COL_BORDER, 1);
        ui_text(ui, 538, 5, 92, 24, bat_buf, bat_col, HALIGN_CENTER, 0.66f);

        /* Bottom FX "Big 6" Tiles (6 tiles x 104px + 2px gaps across 640px, y = 434..478) */
        char v_sh[16], v_ap[12], v_iso[16], v_wb[14], v_lk[12], v_lut[16];

        /* 1. SHUTTER */
        if (app->tel_shutter_num > 0 && app->tel_shutter_den > 1) {
            int sp = cine_uint_append(v_sh, 0, sizeof(v_sh), (uint32_t)app->tel_shutter_num);
            sp = cine_str_append(v_sh, sp, sizeof(v_sh), "/");
            (void)cine_uint_append(v_sh, sp, sizeof(v_sh), (uint32_t)app->tel_shutter_den);
        } else if (app->tel_shutter_num > 0) {
            int sp = cine_uint_append(v_sh, 0, sizeof(v_sh), (uint32_t)app->tel_shutter_num);
            (void)cine_str_append(v_sh, sp, sizeof(v_sh), "\"");
        } else {
            (void)cine_str_append(v_sh, 0, sizeof(v_sh), "---");
        }

        /* 2. IRIS (F-number x 100) */
        if (app->tel_fnum100 > 0) {
            int w = app->tel_fnum100 / 100;
            int d = (app->tel_fnum100 % 100) / 10;
            int ap = cine_str_append(v_ap, 0, sizeof(v_ap), "F");
            ap = cine_uint_append(v_ap, ap, sizeof(v_ap), (uint32_t)w);
            if (w < 10) {
                ap = cine_str_append(v_ap, ap, sizeof(v_ap), ".");
                (void)cine_uint_append(v_ap, ap, sizeof(v_ap), (uint32_t)d);
            }
        } else {
            (void)cine_str_append(v_ap, 0, sizeof(v_ap), "F--");
        }

        /* 3. ISO */
        if (app->tel_iso > 0) {
            int ip = 0;
            if (app->tel_iso_auto) ip = cine_str_append(v_iso, ip, sizeof(v_iso), "A ");
            (void)cine_uint_append(v_iso, ip, sizeof(v_iso), (uint32_t)app->tel_iso);
        } else if (app->tel_iso_auto) {
            (void)cine_str_append(v_iso, 0, sizeof(v_iso), "AUTO");
        } else {
            (void)cine_str_append(v_iso, 0, sizeof(v_iso), "---");
        }

        /* 4. WB */
        if (app->tel_wb_mode == 14 && app->tel_wb_kelvin > 0) {
            int wp = cine_uint_append(v_wb, 0, sizeof(v_wb), (uint32_t)app->tel_wb_kelvin);
            (void)cine_str_append(v_wb, wp, sizeof(v_wb), "K");
        } else {
            const char *wbs = "AWB";
            switch (app->tel_wb_mode) {
                case 2:  wbs = "DAY";  break;
                case 3:  wbs = "SHD";  break;
                case 4:  wbs = "CLD";  break;
                case 5:  case 6: case 7: case 8: wbs = "FLR"; break;
                case 9:  wbs = "TNG";  break;
                case 10: wbs = "FLSH"; break;
                case 11: wbs = "C1";   break;
                case 12: wbs = "C2";   break;
                case 13: wbs = "C3";   break;
                default: wbs = (app->tel_wb_mode == 1) ? "AWB" : "---"; break;
            }
            (void)cine_str_append(v_wb, 0, sizeof(v_wb), wbs);
        }

        /* 5. REC LOCK */
        const char *lks = "OFF";
        if (app->rec_lock_mode == 1)      lks = "AWB";
        else if (app->rec_lock_mode == 2) lks = "AE";
        else if (app->rec_lock_mode == 3) lks = "AWB+AE";
        (void)cine_str_append(v_lk, 0, sizeof(v_lk), lks);

        /* 6. LOOK */
        if (app->lp_sel > 0 && !app->lp_ab_orig) {
            (void)cine_utf8_copy(v_lut, 0, sizeof(v_lut), app->look_names[app->lp_sel], 8);
        } else {
            (void)cine_str_append(v_lut, 0, sizeof(v_lut), "STOCK");
        }

        /* Solid opaque bottom backdrop so Sony's stock bottom exposure bar never bleeds through */
        ui_rect(ui, 0, 430, 640, 50, CINE_COL_SOLID_BLK, 0, 0);

        static const char kTileHdr[6][8] = { "SHUTTER", "IRIS", "ISO", "WB", "REC LCK", "LOOK" };
        const char *vals[6] = { v_sh, v_ap, v_iso, v_wb, v_lk, v_lut };
        for (int t = 0; t < 6; t++) {
            int tx = 4 + t * 106;
            const unsigned char *vcol = CINE_COL_TEXT_WHITE;
            if (t == 4 && app->rec_lock_mode > 0) vcol = CINE_COL_AMBER;
            if (t == 5 && app->lp_sel > 0 && !app->lp_ab_orig) vcol = CINE_COL_AMBER;
            ui_rect(ui, tx, 434, 102, 42, CINE_COL_BG_DARK, CINE_COL_BORDER, 1);
            ui_text(ui, tx + 2, 435, 98, 16, kTileHdr[t], CINE_COL_TEXT_DIM, HALIGN_CENTER, 0.52f);
            ui_text(ui, tx + 2, 450, 98, 25, vals[t], vcol, HALIGN_CENTER, 0.72f);
        }
    }

    /* 5. Canon/Fuji Auto Double Exposure Live View Pill */
    if (app->dbl_busy || app->dbl_auto_stage > 0 || app->dbl_saved_until_ms) {
        ui_rounded_pill(ui, 130, 44, 380, 34, CINE_COL_BG_GLASS);
        char msg[56];
        int mp = 0;
        if (app->dbl_busy) {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL BLENDING... ");
            mp = cine_uint_append(msg, mp, sizeof(msg), (uint32_t)app->dbl_pct);
            (void)cine_str_append(msg, mp, sizeof(msg), "%");
            int fw = (360 * app->dbl_pct) / 100;
            if (fw < 8) fw = 8;
            ui_rounded_pill(ui, 140, 72, fw, 4, CINE_COL_AMBER);
        } else if (app->dbl_saved_until_ms) {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL SAVED /DOUBLE/");
            (void)cine_str_append(msg, mp, sizeof(msg), app->dbl_out_name);
        } else if (app->dbl_auto_stage == 1) {
            (void)cine_str_append(msg, 0, sizeof(msg), "DBL 1/2 : SHOOT PHOTO 1");
        } else {
            mp = cine_str_append(msg, mp, sizeof(msg), "DBL 2/2 : SHOOT PHOTO 2 (");
            mp = cine_str_append(msg, mp, sizeof(msg), app->dbl_name_a);
            (void)cine_str_append(msg, mp, sizeof(msg), ")");
        }
        ui_text(ui, 136, 44, 368, 30, msg, CINE_COL_AMBER, HALIGN_CENTER, 0.70f);
    }

    /* 6. Focus Bracketing Live View Progress Pill */
    if (app->fb_state != 0 || app->fb_done_until_ms != 0u) {
        ui_rounded_pill(ui, 150, 44, 340, 34, CINE_COL_BG_GLASS);
        char fmsg[48];
        if (app->fb_state != 0) {
            int fp = cine_str_append(fmsg, 0, sizeof(fmsg), "FB ");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_cur);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), "/");
            fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_shot_total);
            fp = cine_str_append(fmsg, fp, sizeof(fmsg), " rc=");
            if (app->fb_last_rc < 0) {
                fp = cine_str_append(fmsg, fp, sizeof(fmsg), "-");
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)(-app->fb_last_rc));
            } else {
                fp = cine_uint_append(fmsg, fp, sizeof(fmsg), (uint32_t)app->fb_last_rc);
            }
            (void)cine_str_append(fmsg, fp, sizeof(fmsg), " (MENU)");
        } else {
            (void)cine_str_append(fmsg, 0, sizeof(fmsg), app->fb_status);
        }
        ui_text(ui, 156, 44, 328, 34, fmsg, CINE_COL_AMBER, HALIGN_CENTER, 0.68f);
    }

    /* 7. Mini Cinema ECS / Hi-Speed Silent Active Badge (so DP never forgets it's armed!) */
    if (app->eshut_mode != 0 || app->eshut_delta != 0) {
        static const unsigned char kEcsBg[4] = { 16, 18, 24, 210 };
        ui_rounded_pill(ui, 232, 8, 176, 26, kEcsBg);
        char ebuf[28];
        int ep = 0;
        if (app->eshut_mode >= 1 && app->eshut_mode <= 6) {
            const char *hl = "1/10K";
            if (app->eshut_mode == 2)      hl = "1/12.8K";
            else if (app->eshut_mode == 3) hl = "1/16K";
            else if (app->eshut_mode == 4) hl = "1/20K";
            else if (app->eshut_mode == 5) hl = "1/25.6K";
            else if (app->eshut_mode == 6) hl = "1/32K";
            ep = cine_str_append(ebuf, 0, sizeof(ebuf), "SILENT ");
            (void)cine_str_append(ebuf, ep, sizeof(ebuf), hl);
        } else {
            ep = cine_str_append(ebuf, 0, sizeof(ebuf), "ECS ");
            int32_t d = app->eshut_delta;
            if (d > 0) ebuf[ep++] = '+';
            else { ebuf[ep++] = '-'; d = -d; }
            ep = cine_uint_append(ebuf, ep, sizeof(ebuf), (uint32_t)d);
            (void)cine_str_append(ebuf, ep, sizeof(ebuf), "L");
        }
        ui_text(ui, 236, 8, 168, 26, ebuf, CINE_COL_AMBER, HALIGN_CENTER, 0.64f);
    }

    ui_end_frame(ui);
    ui_set_visible(ui, 1);
}

/* =========================================================================
 * Live View Cinema ECS Dock (Safe-Zone Touch Layout — avoids A7C dead bezel!)
 * - Upper 70% (y=0..333) is 100% pure unobstructed Live View
 * - Dock sits inside safe touch margins (x=36..604, y=334..452 — 28px above bottom!)
 * - Large 88..124px x 30..32px buttons + fat 18px slider track (38px hitbox)
 * ========================================================================= */
#define VS_BAR_X      36
#define VS_BAR_Y      334
#define VS_BAR_W      568
#define VS_BAR_H      118
#define VS_TRK_X      52
#define VS_TRK_Y      384
#define VS_TRK_W      536
#define VS_TRK_H      18

void cine_vshut_open(struct cine_app *app) {
    app->active_view = CINE_VIEW_VSHUT;
    app->tel_last_ms = 0u;
    app->tel_slow_last_ms = 0u;
    app->dirty = 1u;
}

static int32_t vshut_vis_max(const struct cine_app *app) {
    if (app->tel_shutter_den >= 4000) return 16;
    if (app->tel_shutter_den >= 500)  return 250;
    return 800;
}

static void vshut_step(struct cine_app *app, int32_t step) {
    app->eshut_auto_scan = 0;
    app->eshut_mode = 0;
    int32_t nd = app->eshut_delta + step;
    if (nd < -2000) nd = -2000;
    if (nd >  2000) nd =  2000;
    app->eshut_delta = nd;
    app->dirty = 1u;
}

/* Compute exact line delta to target frequency (e.g. 50Hz/100Hz or 60Hz/120Hz) from current base shutter */
static void vshut_snap_hz(struct cine_app *app, uint32_t target_hz) {
    app->eshut_auto_scan = 0;
    app->eshut_mode = 0;
    int32_t num = app->tel_shutter_num;
    int32_t den = app->tel_shutter_den;
    if (num > 0 && den > 0) {
        uint32_t u_num = (num > 30) ? 30u : (uint32_t)num;
        uint32_t base_l = (u_num * 112500u) / (uint32_t)den;
        /* Pick nearest harmonic (1x, 2x, 4x) of target_hz >= base shutter */
        uint32_t hz = target_hz;
        while (hz * 2u <= (uint32_t)den && hz < 400u) hz *= 2u;
        uint32_t tgt_l = 112500u / hz;
        int32_t d = (int32_t)base_l - (int32_t)tgt_l;
        if (d < -1800) d = -1800;
        if (d >  1800) d =  1800;
        app->eshut_delta = d;
    } else {
        app->eshut_delta = (target_hz == 50u) ? 180 : -180;
    }
    app->dirty = 1u;
}

void cine_vshut_handle_key(struct cine_app *app, uint32_t key) {
    if (key == KEY_MENU_PRESS) {
        app->eshut_auto_scan = 0;
        app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
        app->dirty = 1u;
        return;
    }
    int32_t fine = (app->tel_shutter_den >= 4000) ? 1 :
                   (app->tel_shutter_den >= 500)  ? 3 : 5;
    int32_t fast = (app->tel_shutter_den >= 4000) ? 2 :
                   (app->tel_shutter_den >= 500)  ? 20 : 50;
    if (key == KEY_RIGHT_PRESS || key == KEY_WHEEL_CW) {
        vshut_step(app, fine);
    } else if (key == KEY_LEFT_PRESS || key == KEY_WHEEL_CCW) {
        vshut_step(app, -fine);
    } else if (key == KEY_UP_PRESS) {
        vshut_step(app, fast);
    } else if (key == KEY_DOWN_PRESS) {
        vshut_step(app, -fast);
    } else if (key == KEY_ENTER_PRESS) {
        if (app->eshut_auto_scan) {
            app->eshut_auto_scan = 0;
        } else if (app->tel_shutter_den >= 8000) {
            app->eshut_mode = (app->eshut_mode + 1) % 7;
            app->eshut_delta = 0;
        } else {
            app->eshut_mode = 0;
            app->eshut_auto_scan = 1;
            app->eshut_auto_dir = 1;
            app->eshut_auto_ms = 0u;
        }
        app->dirty = 1u;
    }
}

void cine_vshut_handle_touch(struct cine_app *app, int x, int y, int pressed) {
    if (!pressed) return;
    /* Tap above floating dock -> close back to Live View (keep locked shutter!) */
    if (y < VS_BAR_Y - 12) {
        app->eshut_auto_scan = 0;
        app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
        app->dirty = 1u;
        return;
    }
    /* Row 1 (y = 338..378): [AUTO] (412..500)  [DONE] (506..594) */
    if (y >= 338 && y <= 378) {
        if (x >= 408 && x < 502) {
            app->eshut_mode = 0;
            app->eshut_auto_scan = !app->eshut_auto_scan;
            app->eshut_auto_dir = 1;
            app->eshut_auto_ms = 0u;
            app->dirty = 1u;
            return;
        }
        if (x >= 502 && x <= 604) {
            app->eshut_auto_scan = 0;
            app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
            app->dirty = 1u;
            return;
        }
    }
    /* Row 2 (y = 378..412): Fat slider track hitbox */
    if (y > 378 && y <= 412 && x >= VS_TRK_X - 10 && x <= VS_TRK_X + VS_TRK_W + 10) {
        int rel = x - VS_TRK_X;
        if (rel < 0) rel = 0;
        if (rel > VS_TRK_W) rel = VS_TRK_W;
        int32_t vmax = vshut_vis_max(app);
        int32_t d = ((rel * (vmax * 2)) / VS_TRK_W) - vmax;
        if (vmax >= 100 && d > -10 && d < 10) d = 0;
        app->eshut_auto_scan = 0;
        app->eshut_mode = 0;
        app->eshut_delta = d;
        app->dirty = 1u;
        return;
    }
    /* Row 3 (y = 412..452): [50Hz] [60Hz] [RESET] [HI-SPD] — all 124x30px inside safe zone! */
    if (y > 412 && y <= 454) {
        if (x >= 48 && x < 182) {
            vshut_snap_hz(app, 50u);
            return;
        }
        if (x >= 182 && x < 318) {
            vshut_snap_hz(app, 60u);
            return;
        }
        if (x >= 318 && x < 454) {
            app->eshut_auto_scan = 0;
            app->eshut_mode = 0;
            app->eshut_delta = 0;
            app->dirty = 1u;
            return;
        }
        if (x >= 454 && x <= 594) {
            app->eshut_auto_scan = 0;
            app->eshut_mode = (app->eshut_mode + 1) % 7;
            app->eshut_delta = 0;
            app->dirty = 1u;
            return;
        }
    }
}

void cine_vshut_render(struct cine_app *app) {
    struct ui_ctx *ui = &app->ui;
    ui_begin_frame(ui);

    static const unsigned char kVsBg[4]       = {  12,  14,  20, 218 };
    static const unsigned char kVsTrack[4]    = {  54,  60,  76, 230 };
    static const unsigned char kVsThumb[4]    = { 255, 255, 255, 255 };
    static const unsigned char kMenuGold[4]   = { 232, 168,  56, 255 };
    static const unsigned char kMenuEmerald[4]= {  52, 211, 153, 255 };
    static const unsigned char kMenuWhite[4]  = { 248, 250, 252, 255 };
    static const unsigned char kMenuSilver[4] = { 205, 213, 225, 255 };
    static const unsigned char kMenuPill[4]   = {  24,  30,  42, 245 };
    static const unsigned char kMenuPillOn[4] = {  18,  46,  38, 248 };

    /* 1. Safe-zone Cinema ECS floating dock (upper 70% = pure unobstructed Live View) */
    ui_rounded_pill(ui, VS_BAR_X, VS_BAR_Y, VS_BAR_W, VS_BAR_H, kVsBg);
    ui_rect(ui, VS_BAR_X + 12, VS_BAR_Y, VS_BAR_W - 24, 2, kMenuGold, 0, 0);

    /* 2. Row 1: ECS gold badge + BIG decimal shutter & angle + [AUTO] + [DONE] */
    ui_text(ui, 52, 342, 54, 32, "ECS", kMenuGold, HALIGN_LEFT, 0.82f);

    char sbuf[40];
    int sp = 0;
    if (app->eshut_mode >= 1 && app->eshut_mode <= 6) {
        const char *hl = "1/10000s";
        if (app->eshut_mode == 2)      hl = "1/12800s";
        else if (app->eshut_mode == 3) hl = "1/16000s";
        else if (app->eshut_mode == 4) hl = "1/20000s";
        else if (app->eshut_mode == 5) hl = "1/25600s";
        else if (app->eshut_mode == 6) hl = "1/32000s";
        sp = cine_str_append(sbuf, 0, sizeof(sbuf), hl);
        sp = cine_str_append(sbuf, sp, sizeof(sbuf),
            (app->tel_shutter_den >= 8000) ? " SILENT" : " (DIAL 1/8K)");
    } else {
        int32_t num = app->tel_shutter_num;
        int32_t den = app->tel_shutter_den;
        if (num > 0 && den > 0) {
            uint32_t u_num = (num > 30) ? 30u : (uint32_t)num;
            int32_t base_l = (int32_t)((u_num * 112500u) / (uint32_t)den);
            if (base_l < 4) base_l = 4;
            int32_t eff_l = base_l - app->eshut_delta;
            if (eff_l < 1) eff_l = 1;
            uint32_t den10 = (1125000u + (uint32_t)(eff_l >> 1)) / (uint32_t)eff_l;
            sp = cine_str_append(sbuf, 0, sizeof(sbuf), "1/");
            sp = cine_uint_append(sbuf, sp, sizeof(sbuf), (uint32_t)(den10 / 10));
            sbuf[sp++] = '.';
            sbuf[sp++] = (char)('0' + (den10 % 10));
            sbuf[sp++] = 's';
            /* Show shutter angle (deg) for cinema speeds <= 1/250s (24p reference) */
            if (den10 >= 150u && den10 <= 2500u) {
                uint32_t ang10 = (864000u + (den10 >> 1)) / den10;
                if (ang10 <= 3600u) {
                    sp = cine_str_append(sbuf, sp, sizeof(sbuf), "  ");
                    sp = cine_uint_append(sbuf, sp, sizeof(sbuf), ang10 / 10u);
                    sbuf[sp++] = '.';
                    sbuf[sp++] = (char)('0' + (ang10 % 10u));
                    sbuf[sp++] = 'd';
                }
            }
        } else {
            sp = cine_str_append(sbuf, 0, sizeof(sbuf), "STOCK");
        }
        if (app->eshut_auto_scan) {
            sp = cine_str_append(sbuf, sp, sizeof(sbuf), " SCAN");
        }
    }
    const unsigned char *vcol = app->eshut_auto_scan ? kMenuGold :
        ((app->eshut_mode != 0 || app->eshut_delta != 0) ? kMenuEmerald : kMenuWhite);
    ui_text(ui, 108, 342, 298, 32, sbuf, vcol, HALIGN_LEFT, 0.86f);

    /* Big safe-zone Row 1 buttons: [AUTO / LOCK!] (88x32) + [DONE] (88x32) */
    ui_rounded_pill(ui, 412, 342, 88, 32, app->eshut_auto_scan ? kMenuPillOn : kMenuPill);
    ui_text(ui, 412, 342, 88, 32, app->eshut_auto_scan ? "LOCK!" : "AUTO",
            app->eshut_auto_scan ? kMenuGold : kMenuWhite, HALIGN_CENTER, 0.68f);

    ui_rounded_pill(ui, 506, 342, 88, 32, kMenuPillOn);
    ui_text(ui, 506, 342, 88, 32, L_DONE, kMenuEmerald, HALIGN_CENTER, 0.68f);

    /* 3. Row 2: Fat horizontal slider track (18px tall) with center notch & 20x26 thumb */
    ui_rounded_pill(ui, VS_TRK_X, VS_TRK_Y, VS_TRK_W, VS_TRK_H, kVsTrack);
    int mid_x = VS_TRK_X + (VS_TRK_W / 2);
    ui_rect(ui, mid_x - 1, VS_TRK_Y - 3, 2, VS_TRK_H + 6, kMenuSilver, 0, 0);

    int32_t vmax = vshut_vis_max(app);
    int32_t vis_d = app->eshut_delta;
    if (app->eshut_mode >= 1 && app->eshut_mode <= 6) vis_d = (app->eshut_mode * vmax) / 6;
    if (vis_d < -vmax) vis_d = -vmax;
    if (vis_d >  vmax) vis_d =  vmax;

    int thumb_x = mid_x + (int)((vis_d * (VS_TRK_W / 2)) / vmax);
    if (thumb_x > mid_x) {
        ui_rect(ui, mid_x, VS_TRK_Y + 3, thumb_x - mid_x, VS_TRK_H - 6, kMenuGold, 0, 0);
    } else if (thumb_x < mid_x) {
        ui_rect(ui, thumb_x, VS_TRK_Y + 3, mid_x - thumb_x, VS_TRK_H - 6, kMenuGold, 0, 0);
    }
    ui_rounded_pill(ui, thumb_x - 10, VS_TRK_Y - 4, 20, VS_TRK_H + 8, kVsThumb);

    /* 4. Row 3: 4 BIG fat-finger buttons (124x30px), 28px above bottom dead edge! */
    ui_rounded_pill(ui, 52,  414, 124, 30, kMenuPill);
    ui_text(ui, 52,  414, 124, 30, "50Hz LED", kMenuSilver, HALIGN_CENTER, 0.64f);

    ui_rounded_pill(ui, 188, 414, 124, 30, kMenuPill);
    ui_text(ui, 188, 414, 124, 30, "60Hz LED", kMenuSilver, HALIGN_CENTER, 0.64f);

    ui_rounded_pill(ui, 324, 414, 124, 30, kMenuPill);
    ui_text(ui, 324, 414, 124, 30, "RESET", kMenuSilver, HALIGN_CENTER, 0.64f);

    ui_rounded_pill(ui, 460, 414, 128, 30, (app->eshut_mode != 0) ? kMenuPillOn : kMenuPill);
    ui_text(ui, 460, 414, 128, 30, "HI-SPD 1/3",
            (app->eshut_mode != 0) ? kMenuEmerald : kMenuSilver, HALIGN_CENTER, 0.62f);

    ui_end_frame(ui);
    ui_set_visible(ui, 1);
}


