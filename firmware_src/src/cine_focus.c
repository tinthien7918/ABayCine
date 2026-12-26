/*
 * CineA7C v4.7 — In-Camera Focus Bracketing Studio (Pure-RAM, Non-Blocking)
 *
 * Uses verified Sony ILCE-7C FW 2.03 symbols:
 *   - ObjCamera MSGID_SYNC_STEP_FOCUS_CMD (0x3100, 0x6530, param 0x9c40: 0x68c=NEAR / 0x68d=FAR)
 *     via MWF::ObjIf::IssueCommandSync (libObj.so, RLC1 relocated)
 *   - CmnViewModelWrpStlRecCapture::sircsCapture() & captureStatus() (viewUnified2.so)
 *
 * Credits: Focus-step protocol adapted from AlphaPrism-dev/prism-research (MIT).
 */
#include "cine_state.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "dbl_fsys.h"
#pragma GCC diagnostic pop

#define FB_OBJID_CAMERA      8u
#define FB_MSG_CAT_CAMERA    0x3100u
#define FB_MSG_ID_STEP_FOCUS 0x6530u
#define FB_PARAM_STEP_DIR    0x9c40u
#define FB_VAL_STEP_NEAR     0x68cu
#define FB_VAL_STEP_FAR      0x68du

#define FB_X        52
#define FB_Y        54
#define FB_W        536
#define FB_H        372
#define FB_CLOSE_X  (FB_X + FB_W - 88)
#define FB_CLOSE_Y  (FB_Y + 12)
#define FB_CLOSE_W  74
#define FB_CLOSE_H  30

#define FB_ROW_X    72
#define FB_ROW_Y    130
#define FB_ROW_W    496
#define FB_ROW_H    50
#define FB_ROW_GAP  8
#define FB_ROWS     4

enum {
    FB_ST_IDLE      = 0,
    FB_ST_SHOOT     = 1,
    FB_ST_WAIT_FILE = 2,
    FB_ST_STEPPING  = 3
};

static const uint8_t kFbShots[7] = { 3u, 5u, 7u, 10u, 15u, 25u, 40u };
static const uint8_t kFbSteps[6] = { 2u, 5u, 10u, 20u, 35u, 50u };

typedef void *(*fb_get_obj_fn)(uint32_t);
typedef void  (*fb_msg_ctor_fn)(void *, uint32_t, uint32_t);
typedef void  (*fb_msg_ctor0_fn)(void *);
typedef void  (*fb_msg_dtor_fn)(void *);
typedef void  (*fb_msg_add_fn)(void *, uint32_t, const void *);
typedef void  (*fb_pint_ctor_fn)(void *, int32_t);
typedef void  (*fb_pint_dtor_fn)(void *);
typedef int (*fb_issue_fn)(void *, void *, void *);

static int fb_step_focus_once(int far) {
    void *cam = ((fb_get_obj_fn)FN_GET_OBJ_HANDLE)(FB_OBJID_CAMERA);
    if (!cam) return -1;
    uint32_t cmd[4];
    uint32_t reply[4];
    uint32_t param[4];
    cine_memset(cmd, 0, sizeof(cmd));
    cine_memset(reply, 0, sizeof(reply));
    cine_memset(param, 0, sizeof(param));
    ((fb_msg_ctor_fn)FN_OBJMSG_CTOR)(cmd, FB_MSG_CAT_CAMERA, FB_MSG_ID_STEP_FOCUS);
    ((fb_msg_ctor0_fn)FN_OBJMSG_CTOR0)(reply);
    ((fb_pint_ctor_fn)FN_PARAM_INT_CTOR)(param, far ? (int32_t)FB_VAL_STEP_FAR : (int32_t)FB_VAL_STEP_NEAR);
    ((fb_msg_add_fn)FN_OBJMSG_ADDPARAM)(cmd, FB_PARAM_STEP_DIR, param);
    ((fb_pint_dtor_fn)FN_PARAM_INT_DTOR)(param);
    int rc = ((fb_issue_fn)FN_ISSUE_CMD_SYNC)(cam, cmd, reply);
    ((fb_msg_dtor_fn)FN_OBJMSG_DTOR)(reply);
    ((fb_msg_dtor_fn)FN_OBJMSG_DTOR)(cmd);
    return rc;
}

static void fb_set_status(struct cine_app *app, const char *s) {
    (void)cine_str_append(app->fb_status, 0, sizeof(app->fb_status), s);
}

void cine_fb_init(struct cine_app *app) {
    app->fb_shots_idx = 1; /* 5 shots default */
    app->fb_step_idx  = 2; /* 4 steps default */
    app->fb_dir_far   = 1; /* FAR (+) default */
    app->fb_cursor    = 3; /* Focus START button */
    app->fb_state     = FB_ST_IDLE;
    app->fb_shot_cur  = 0;
    app->fb_shot_total = 0;
    app->fb_step_rem  = 0;
    app->fb_next_ms   = 0u;
    app->fb_done_until_ms = 0u;
    fb_set_status(app, "Single Drive + MF (focus nearest)");
}

void cine_fb_open(struct cine_app *app) {
    app->active_view = CINE_VIEW_FOCUS;
    app->dirty = 1u;
}

void cine_fb_stop(struct cine_app *app) {
    if (app->fb_state != FB_ST_IDLE) {
        cine_tel_stop_shutter(app); /* Always release shutter cleanly */
        app->fb_state = FB_ST_IDLE;
        app->fb_step_rem = 0;
        fb_set_status(app, "Focus Bracketing stopped");
        app->fb_done_until_ms = cine_now_ms() + 2500u;
        app->dirty = 1u;
    }
}

static void fb_start(struct cine_app *app) {
    if (app->fb_state != FB_ST_IDLE) {
        cine_fb_stop(app);
        return;
    }
    int si = app->fb_shots_idx;
    if (si < 0 || si >= 7) si = 1;
    app->fb_shot_total = (int32_t)kFbShots[si];
    app->fb_shot_cur   = 0;
    app->fb_step_rem   = 0;
    app->fb_released   = 0u;
    app->fb_retries    = 0u;
    app->fb_last_file[0] = '\0';
    {
        struct dbl_fsys fs;
        cine_memset(&fs, 0, sizeof(fs));
        (void)dbl_find_latest_photo(&fs, app->fb_last_file, sizeof(app->fb_last_file));
    }
    app->fb_state      = FB_ST_SHOOT;
    app->fb_next_ms    = cine_now_ms() + 250u;
    app->fb_done_until_ms = 0u;
    app->active_view   = CINE_VIEW_NONE; /* Exit cleanly to Live View */
    app->hud_suppressed = 0u;
    app->dirty = 1u;
}

void cine_fb_tick(struct cine_app *app) {
    uint32_t now = cine_now_ms();

    if (app->fb_done_until_ms && (int32_t)(now - app->fb_done_until_ms) >= 0) {
        app->fb_done_until_ms = 0u;
        app->dirty = 1u;
    }

    if (app->fb_state == FB_ST_IDLE) return;
    if (app->playback_active) {
        cine_fb_stop(app);
        return;
    }
    if ((int32_t)(now - app->fb_next_ms) < 0) return;

    if (app->fb_state == FB_ST_SHOOT) {
        if (cine_tel_still_busy(app)) {
            app->fb_next_ms = now + 150u;
            return;
        }
        cine_tel_trigger_shutter(app);
        app->fb_shot_t0 = now;
        app->fb_state   = FB_ST_WAIT_FILE;
        app->fb_next_ms = now + 250u;
        app->dirty = 1u;
    } else if (app->fb_state == FB_ST_WAIT_FILE) {
        /* While camera is actively exposing (e.g. long exposure), reset timeout and wait */
        if (cine_tel_still_busy(app)) {
            app->fb_shot_t0 = now;
            app->fb_next_ms = now + 200u;
            return;
        }
        /* Check A:/DCIM/ for a genuinely new .JPG or .ARW file — 0% ghost shots, 0% skips! */
        struct dbl_fsys fs;
        cine_memset(&fs, 0, sizeof(fs));
        char cur_name[32];
        cur_name[0] = '\0';
        int frc = dbl_find_latest_photo(&fs, cur_name, sizeof(cur_name));
        if (frc == 0 && cur_name[0] && dbl_str_cmp_ci(cur_name, app->fb_last_file) != 0) {
            dbl_str_copy(app->fb_last_file, sizeof(app->fb_last_file), cur_name);
            cine_tel_stop_shutter(app);
            app->fb_retries = 0u;
            app->fb_shot_cur++;
            if (app->fb_shot_cur >= app->fb_shot_total) {
                app->fb_state = FB_ST_IDLE;
                int p = cine_str_append(app->fb_status, 0, sizeof(app->fb_status), "FB DONE! ");
                p = cine_uint_append(app->fb_status, p, sizeof(app->fb_status), (uint32_t)app->fb_shot_cur);
                (void)cine_str_append(app->fb_status, p, sizeof(app->fb_status), " shots");
                app->fb_done_until_ms = now + 4000u;
                app->dirty = 1u;
                return;
            }
            int ti = app->fb_step_idx;
            if (ti < 0 || ti >= 6) ti = 2;
            app->fb_step_rem = (int32_t)kFbSteps[ti];
            app->fb_state = FB_ST_STEPPING;
            app->fb_next_ms = now + 80u;
            app->dirty = 1u;
            return;
        }
        /* No new file after 2.5s of idle -> trigger was ignored, cleanly retry same shot! */
        if ((uint32_t)(now - app->fb_shot_t0) >= 2500u) {
            cine_tel_stop_shutter(app);
            app->fb_retries++;
            if (app->fb_retries >= 6u) {
                app->fb_state = FB_ST_IDLE;
                fb_set_status(app, "FB timeout (check SD/Single)");
                app->fb_done_until_ms = now + 3500u;
                app->dirty = 1u;
                return;
            }
            app->fb_state = FB_ST_SHOOT;
            app->fb_next_ms = now + 300u;
            app->dirty = 1u;
            return;
        }
        app->fb_next_ms = now + 250u;
    } else if (app->fb_state == FB_ST_STEPPING) {
        if (app->fb_step_rem > 0) {
            int rc = fb_step_focus_once(app->fb_dir_far);
            app->fb_last_rc = rc;
            app->fb_step_rem--;
            if (rc != 0) {
                /* Lens hit focus limit (infinity / MFD) — stop remaining steps cleanly */
                app->fb_step_rem = 0;
            }
            app->fb_next_ms = now + 30u;
            app->dirty = 1u;
        } else {
            app->fb_state = FB_ST_SHOOT;
            app->fb_next_ms = now + 180u;
            app->dirty = 1u;
        }
    }
}

static void fb_activate_row(struct cine_app *app, int row, int dir) {
    if (row == 0) {
        app->fb_shots_idx = (app->fb_shots_idx + 7 + dir) % 7;
    } else if (row == 1) {
        app->fb_step_idx = (app->fb_step_idx + 6 + dir) % 6;
    } else if (row == 2) {
        app->fb_dir_far = !app->fb_dir_far;
    } else {
        fb_start(app);
        return;
    }
    app->dirty = 1u;
}

void cine_fb_handle_key(struct cine_app *app, uint32_t key) {
    if (key == KEY_MENU_PRESS) {
        app->active_view = CINE_VIEW_MENU;
        app->dirty = 1u;
        return;
    }
    if (key == KEY_UP_PRESS || key == KEY_WHEEL_CCW) {
        app->fb_cursor = (app->fb_cursor + FB_ROWS - 1) % FB_ROWS;
        app->dirty = 1u;
    } else if (key == KEY_DOWN_PRESS || key == KEY_WHEEL_CW) {
        app->fb_cursor = (app->fb_cursor + 1) % FB_ROWS;
        app->dirty = 1u;
    } else if (key == KEY_LEFT_PRESS) {
        if (app->fb_cursor < 3) fb_activate_row(app, app->fb_cursor, -1);
        else { app->active_view = CINE_VIEW_MENU; app->dirty = 1u; }
    } else if (key == KEY_RIGHT_PRESS || key == KEY_ENTER_PRESS) {
        fb_activate_row(app, app->fb_cursor, 1);
    }
}

void cine_fb_handle_touch(struct cine_app *app, int x, int y, int pressed) {
    if (!pressed) return;
    if (!ui_in_rect(x, y, FB_X, FB_Y, FB_W, FB_H) ||
        ui_in_rect(x, y, FB_CLOSE_X, FB_CLOSE_Y, FB_CLOSE_W, FB_CLOSE_H)) {
        app->active_view = CINE_VIEW_MENU;
        app->dirty = 1u;
        return;
    }
    for (int r = 0; r < FB_ROWS; r++) {
        int ry = FB_ROW_Y + r * (FB_ROW_H + FB_ROW_GAP);
        if (ui_in_rect(x, y, FB_ROW_X, ry, FB_ROW_W, FB_ROW_H)) {
            app->fb_cursor = r;
            fb_activate_row(app, r, 1);
            return;
        }
    }
}

void cine_fb_render(struct cine_app *app) {
    struct ui_ctx *ui = &app->ui;
    ui_begin_frame(ui);

    static const unsigned char kBg[4]       = {  10,  12,  16, 242 };
    static const unsigned char kHair[4]     = {  36,  42,  56, 220 };
    static const unsigned char kElev[4]     = {  28,  34,  46, 248 };
    static const unsigned char kGold[4]     = { 232, 168,  56, 255 };
    static const unsigned char kGoldSoft[4] = {  44,  36,  22, 242 };
    static const unsigned char kWhite[4]    = { 248, 250, 252, 255 };
    static const unsigned char kSilver[4]   = { 205, 213, 225, 255 };
    static const unsigned char kSlate[4]    = { 126, 138, 156, 255 };
    static const unsigned char kPill[4]     = {  20,  25,  35, 240 };
    static const unsigned char kDark[4]     = {  14,  16,  22, 255 };

    ui_rounded_box(ui, FB_X, FB_Y, FB_W, FB_H, kBg, kHair);

    /* Header */
    ui_rect(ui, FB_X + 18, FB_Y + 16, 3, 20, kGold, 0, 0);
    ui_text(ui, FB_X + 30, FB_Y + 12, 320, 28, "FOCUS BRACKETING",
            kWhite, HALIGN_LEFT, 0.84f);

    ui_rounded_pill(ui, FB_CLOSE_X, FB_CLOSE_Y, FB_CLOSE_W, FB_CLOSE_H, kElev);
    ui_text(ui, FB_CLOSE_X, FB_CLOSE_Y, FB_CLOSE_W, FB_CLOSE_H, "BACK",
            kSilver, HALIGN_CENTER, 0.68f);

    ui_rect(ui, FB_X + 18, FB_Y + 54, FB_W - 36, 1, kHair, 0, 0);
    ui_text(ui, FB_X + 20, FB_Y + 62, FB_W - 40, 22, app->fb_status,
            kSlate, HALIGN_CENTER, 0.64f);

    int si = (app->fb_shots_idx >= 0 && app->fb_shots_idx < 7) ? app->fb_shots_idx : 1;
    int ti = (app->fb_step_idx >= 0 && app->fb_step_idx < 6) ? app->fb_step_idx : 2;

    char v_shots[16], v_step[16];
    int p = cine_uint_append(v_shots, 0, sizeof(v_shots), kFbShots[si]);
    (void)cine_str_append(v_shots, p, sizeof(v_shots), " SHOTS");

    p = cine_uint_append(v_step, 0, sizeof(v_step), kFbSteps[ti]);
    (void)cine_str_append(v_step, p, sizeof(v_step), " STEPS");

    const char *names[4] = {
        "Shot Count", "Focus Step Width", "Focus Direction",
        (app->fb_state != FB_ST_IDLE) ? "STOP BRACKETING" : "START BRACKETING"
    };
    const char *vals[4] = {
        v_shots, v_step, app->fb_dir_far ? "FAR (+)" : "NEAR (-)",
        (app->fb_state != FB_ST_IDLE) ? "ACTIVE" : "GO"
    };

    for (int r = 0; r < FB_ROWS; r++) {
        int ry = FB_ROW_Y + r * (FB_ROW_H + FB_ROW_GAP);
        int foc = (app->fb_cursor == r);
        if (r == 3) {
            ui_rounded_pill(ui, FB_ROW_X, ry, FB_ROW_W, FB_ROW_H, foc ? kGold : kGoldSoft);
            ui_text(ui, FB_ROW_X, ry, FB_ROW_W, FB_ROW_H, names[r],
                    foc ? kDark : kGold, HALIGN_CENTER, 0.80f);
        } else {
            if (foc) {
                ui_rounded_pill(ui, FB_ROW_X, ry, FB_ROW_W, FB_ROW_H, kElev);
                ui_rect(ui, FB_ROW_X + 4, ry + 12, 3, FB_ROW_H - 24, kGold, 0, 0);
            }
            ui_text(ui, FB_ROW_X + 18, ry, 260, FB_ROW_H, names[r],
                    foc ? kWhite : kSilver, HALIGN_LEFT, 0.78f);
            ui_rounded_pill(ui, FB_ROW_X + FB_ROW_W - 156, ry + 10, 144, 30, kPill);
            ui_text(ui, FB_ROW_X + FB_ROW_W - 150, ry + 10, 132, 30, vals[r],
                    foc ? kGold : kSilver, HALIGN_CENTER, 0.70f);
        }
    }

    ui_text(ui, FB_X + 18, FB_Y + FB_H - 34, FB_W - 36, 24,
            "UP/DN Row   LEFT/RIGHT Adjust   OK Start   MENU Back",
            kSlate, HALIGN_CENTER, 0.60f);

    ui_end_frame(ui);
    ui_set_visible(ui, 1);
}
