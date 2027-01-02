/*
 * CineA7C v3 — Safe Context-Aware Event Router & Lifecycle Entry (mlv2 SMOD v2)
 * - Isolates Live View vs Sony Stock Menu vs Playback (never hijacks Playback Trash or Stock Menu)
 * - Routes keys & direct touch cleanly to CineMenu or CineLookPicker on the UI thread
 */
#include "cine_state.h"

static void inq_push(struct cine_app *app, uint32_t key) {
    uint32_t h = app->inq.head;
    uint32_t next = (h + 1u) % INPUT_Q_CAP;
    if (next == __atomic_load_n(&app->inq.tail, __ATOMIC_ACQUIRE)) return; /* full */
    app->inq.keys[h] = key;
    __atomic_store_n(&app->inq.head, next, __ATOMIC_RELEASE);
}

static int inq_pop(struct cine_app *app, uint32_t *out_key) {
    uint32_t t = app->inq.tail;
    if (t == __atomic_load_n(&app->inq.head, __ATOMIC_ACQUIRE)) return 0;
    *out_key = app->inq.keys[t];
    __atomic_store_n(&app->inq.tail, (t + 1u) % INPUT_Q_CAP, __ATOMIC_RELEASE);
    return 1;
}

static void destroy_ticker_layer(void *sys, uint32_t id) {
    if (!sys || !id) return;
    if (((create_layer_fn)FN_WS_GET_LAYER)(sys, (const uint32_t *)&id)) {
        ((create_layer_fn)FN_WS_DESTROY_LAYER)(sys, (const uint32_t *)&id);
    }
}

void cine_push_native_key(struct cine_app *app, uint32_t event_id) {
    void *mgr = app->evmgr_ptr;
    if (!mgr) mgr = *(void *const *)FN_EVMGR_SLOT;
    if (!mgr || !event_id) return;
    void *ev = ((void *(*)(uint32_t))FN_EVENT_NEW)(16u);
    if (!ev) return;
    ((void (*)(void *, uint32_t, uint8_t, uint8_t))FN_EVENT_CTOR)(ev, event_id, 4u, 1u);
    (void)cine_orig_event_push(mgr, ev, 1);
}

static int sony_menu_is_open(void) {
    uint32_t err = ~0u;
    typedef uint32_t (*fn_wgt_lookup_t)(uint32_t, uint32_t, uint32_t, uint32_t *);
    uint32_t menu = ((fn_wgt_lookup_t)FN_WGT_LOOKUP)(0xaadca2c7u, 0xdfdc8dddu, 0xa056f604u, &err);
    if (err || !menu || menu < 0x10000u) return 0;
    return (*(const volatile uint8_t *)(menu + 0x21u) == 2u) ? 1 : 0;
}

static void cine_mov_reload_tick(struct cine_app *app, uint32_t now) {
    if (app->mov_reload_stage == 0) return;
    if (app->tel_is_rec || app->playback_active) {
        app->mov_reload_stage = 0;
        return;
    }
    if (app->mov_reload_stage == 1) {
        if ((app->active_view != CINE_VIEW_NONE && app->active_view != CINE_VIEW_BIG6) ||
            (now - app->mov_reload_t0) > 2500u) {
            app->mov_reload_stage = 0;
            return;
        }
        if ((int32_t)(now - app->mov_reload_next_ms) >= 0) {
            /* Temporarily open Manual Still view (0xbf, 0x80000003) in RAM to tear down Movie ISP Table A */
            typedef void (*fn_vm_open_view_i_t)(int view_id, int tree_id);
            ((fn_vm_open_view_i_t)FN_VM_OPEN_VIEW)(0xbf, (int)0x80000003u);
            app->mov_reload_stage = 2;
            app->mov_reload_next_ms = now + 420u;
        }
    } else if (app->mov_reload_stage == 2) {
        if ((int32_t)(now - app->mov_reload_next_ms) >= 0 || (now - app->mov_reload_t0) > 2200u) {
            /* Re-open real physical Mode Dial recording view -> reallocates Table A with 4:2:2/Bitrate */
            cine_tel_reopen_rec_view(app);
            app->mov_reload_stage = 0;
            app->hud_suppressed = 0u;
            app->tel_last_ms = 0u;
            app->tel_slow_last_ms = 0u;
            app->dirty = 1u;
        }
    }
}

static void cine_og_reload_tick(struct cine_app *app, uint32_t now) {
    if (app->og_reload_stage == 0) return;
    /* Abort immediately if recording starts, user opens another overlay, or 2.5s safety timeout expires */
    if (app->tel_is_rec || (app->active_view != CINE_VIEW_NONE && app->active_view != CINE_VIEW_BIG6) ||
        (now - app->og_reload_t0) > 2500u) {
        app->og_reload_stage = 0;
        return;
    }
    if (app->og_reload_stage == 1) {
        if ((int32_t)(now - app->og_reload_next_ms) >= 0) {
            cine_push_native_key(app, KEY_PLAY_PRESS);
            cine_push_native_key(app, KEY_PLAY_REL);
            app->og_reload_stage = 2;
            app->og_reload_next_ms = now + 260u;
        }
    } else if (app->og_reload_stage == 2) {
        int pb_ok = (app->playback_active != 0u && (int32_t)(now - app->og_reload_next_ms) >= 0);
        int fb_timeout = ((now - app->og_reload_t0) >= 850u);
        if (pb_ok || fb_timeout) {
            app->og_reload_stage = 3;
            app->og_reload_next_ms = now + 160u;
        }
    } else if (app->og_reload_stage == 3) {
        if ((int32_t)(now - app->og_reload_next_ms) >= 0) {
            cine_push_native_key(app, KEY_SHUTTER_HALF);
            app->og_reload_stage = 4;
            app->og_reload_next_ms = now + 320u;
        }
    } else if (app->og_reload_stage == 4) {
        /* Verify Sony exited Playback back to Live View; retry Half-Shutter once if still in Playback */
        if (!app->playback_active) {
            app->og_reload_stage = 0;
            app->hud_suppressed = 0u;
            app->dirty = 1u;
        } else if ((int32_t)(now - app->og_reload_next_ms) >= 0) {
            cine_push_native_key(app, KEY_SHUTTER_HALF);
            app->og_reload_stage = 0;
            app->hud_suppressed = 0u;
            app->dirty = 1u;
        }
    }
}

/* =========================================================================
 * UI Thread 60fps Ticker (ALL GPU widget calls happen strictly here)
 * ========================================================================= */
static void cine_tick(void *self) {
    struct cine_app *app = CINE_APP;
    if (app->magic != CINE_MAGIC || !app->attached) return;
    if (self != (void *)app->ticker_buf || cine_tid() != app->ui_tid) return;

    uint32_t now = cine_now_ms();

    /* 1. Drain thread-safe key event queue */
    uint32_t key = 0u;
    while (inq_pop(app, &key)) {
        if (app->active_view == CINE_VIEW_MENU) {
            cine_menu_handle_key(app, key);
        } else if (app->active_view == CINE_VIEW_PICKER) {
            cine_lp_handle_key(app, key);
        } else if (app->active_view == CINE_VIEW_DOUBLE || app->active_view == CINE_VIEW_DBL_PREV) {
            cine_dbl_handle_key(app, key);
        } else if (app->active_view == CINE_VIEW_BIG6) {
            cine_big6_handle_key(app, key);
        } else if (app->active_view == CINE_VIEW_FOCUS) {
            cine_fb_handle_key(app, key);
        }
    }

    /* Rate-limit polling to ~100Hz (10ms) */
    if ((now - app->last_tick_ms) < 10u) return;
    app->last_tick_ms = now;

    /* Sync real hardware Playback state (libObj + 0x13E90D0 == 0x100) */
    uint32_t pb_now = ((*(const volatile uint32_t *)PLAYBACK_STATE_ADDR) == 0x100u) ? 1u : 0u;
    if (pb_now != app->playback_active) {
        app->playback_active = pb_now;
        if (pb_now) {
            app->active_view = CINE_VIEW_NONE;
            app->hud_suppressed = 1u;
            cine_dbl_bmp_set_visible(app, 0);
        } else {
            app->hud_suppressed = 0u;
        }
        app->dirty = 1u;
    }

    int on_liveview = (!app->playback_active && !app->hud_suppressed);

    /* 3. Direct Touchscreen & Edge-Swipe Gestures (independent of Menu Touch Full) */
    if (app->ws_sys) {
        short tx = 32767, ty = 32767;
        ((mouse_pos_fn)FN_WS_MOUSE_POS)(app->ws_sys, 0u, &tx, &ty);
        int st = ((mouse_state_fn)FN_WS_MOUSE_STATE)(app->ws_sys, 0u, 0u);

        if (app->active_view == CINE_VIEW_NONE) {
            if (on_liveview && st == 5) {
                if (app->last_touch_state != 5u) {
                    app->last_touch_state = 5u;
                    app->swipe_x0 = (int32_t)tx;
                    app->swipe_y0 = (int32_t)ty;
                    app->swipe_t0 = now;
                    if (app->opt_swipe_picker && tx >= 0 && tx <= 110 && ty >= 20 && ty <= 460) {
                        app->swipe_mode = 1u; /* Left edge -> LookPicker */
                    } else if (app->opt_swipe_menu && ty >= 0 && ty <= 72 && tx >= 50 && tx <= 590) {
                        app->swipe_mode = 2u; /* Top edge -> Cine Menu */
                    } else {
                        app->swipe_mode = 0u;
                    }
                } else if (app->swipe_mode != 0u && tx >= 0 && tx < 640 && ty >= 0 && ty < 480) {
                    int32_t dx = (int32_t)tx - app->swipe_x0;
                    int32_t dy = (int32_t)ty - app->swipe_y0;
                    if ((now - app->swipe_t0) > 650u) {
                        app->swipe_mode = 0u;
                    } else if (app->swipe_mode == 1u && dx >= 24 && dy > -85 && dy < 85) {
                        app->swipe_mode = 0u;
                        app->wait_touch_release = 1u;
                        app->touch_down = 0;
                        app->hud_suppressed = 0u;
                        cine_lp_open(app);
                    } else if (app->swipe_mode == 2u && dy >= 24 && dx > -95 && dx < 95) {
                        app->swipe_mode = 0u;
                        app->wait_touch_release = 1u;
                        app->touch_down = 0;
                        app->hud_suppressed = 0u;
                        app->active_view = CINE_VIEW_MENU;
                        app->cm_focus_col = 0;
                        app->dirty = 1u;
                    }
                }
            } else {
                app->last_touch_state = (uint32_t)st;
                app->swipe_mode = 0u;
            }
        } else {
            /* Wait until finger lifts after swipe-open so lifting never closes the menu! */
            if (app->wait_touch_release) {
                if (st != 5) {
                    app->wait_touch_release = 0u;
                    app->touch_down = 0;
                }
                app->last_touch_state = (uint32_t)st;
            } else if (st == 5 && tx >= 0 && tx < 640 && ty >= 0 && ty < 480) {
                if (!app->touch_down) {
                    app->touch_down = 1;
                    app->touch_x = (int32_t)tx;
                    app->touch_y = (int32_t)ty;
                }
            } else if (st != 5 && app->touch_down) {
                app->touch_down = 0;
                if (app->active_view == CINE_VIEW_MENU) {
                    cine_menu_handle_touch(app, app->touch_x, app->touch_y, 1);
                } else if (app->active_view == CINE_VIEW_PICKER) {
                    cine_lp_handle_touch(app, app->touch_x, app->touch_y, 1);
                } else if (app->active_view == CINE_VIEW_DOUBLE || app->active_view == CINE_VIEW_DBL_PREV) {
                    cine_dbl_handle_touch(app, app->touch_x, app->touch_y, 1);
                } else if (app->active_view == CINE_VIEW_BIG6) {
                    cine_big6_handle_touch(app, app->touch_x, app->touch_y, 1);
                } else if (app->active_view == CINE_VIEW_FOCUS) {
                    cine_fb_handle_touch(app, app->touch_x, app->touch_y, 1);
                }
            }
            app->last_touch_state = (uint32_t)st;
        }
    }

    /* 3b. Auto-return to BIG 6 HOME after user confirms/cancels Sony ISO/WB/Shutter or closes Sony Menu */
    if (app->big6_menu_watch != 0u) {
        if (app->rec_tally != 1 || app->active_view != CINE_VIEW_NONE || app->playback_active) {
            app->big6_menu_watch = 0u;
        } else {
            int mopen = sony_menu_is_open();
            if (app->big6_menu_watch == 1u) {
                if (mopen) {
                    app->big6_menu_watch = 2u;
                } else if ((now - app->big6_menu_t0) > 1200u) {
                    app->big6_menu_watch = 0u;
                }
            } else if (app->big6_menu_watch == 2u && !mopen) {
                app->big6_menu_watch = 0u;
                app->big6_reopen_at_ms = now + 120u;
            }
        }
    }
    if (app->big6_reopen_at_ms && now >= app->big6_reopen_at_ms) {
        app->big6_reopen_at_ms = 0u;
        if (!app->playback_active && app->active_view == CINE_VIEW_NONE) {
            app->hud_suppressed = 0u;
            app->active_view = CINE_VIEW_BIG6;
            app->tel_last_ms = 0u;
            app->tel_slow_last_ms = 0u;
            app->dirty = 1u;
        }
    }

    /* 3c. Non-blocking incremental Double Exposure worker & Auto 2-Shot watcher */
    if (app->dbl_busy || app->dbl_auto_stage > 0 || app->dbl_saved_until_ms) {
        cine_dbl_tick(app);
    }

    /* 3c2. Non-blocking Focus Bracketing state machine */
    if (app->fb_state != 0 || app->fb_done_until_ms) {
        cine_fb_tick(app);
    }

    /* 3c. Live Big 6 Telemetry, REC Auto AWB/AE Lock & Open Gate mode guard (~250ms throttle) */
    if (app->rec_tally != 0 || app->rec_lock_mode != 0 || app->venc_opengate != 0 ||
        app->active_view == CINE_VIEW_BIG6 || app->active_view == CINE_VIEW_MENU) {
        cine_tel_tick(app);
    }

    /* 3d. Hardware LCD False Color & Tint watcher (auto-pauses in menus, re-applies on Live View) */
    if (app->fc_mode > 0 || app->lcd_tint_mode > 0) {
        cine_fc_tick(app);
    }

    /* 3d2. Hardware LCD Anamorphic Desqueeze watcher (auto-pauses in Playback) */
    if (app->ana_mode > 0) {
        cine_ana_tick(app);
    }

    /* 3d3. One-shot boot-time load of A:/ABAYCINE/settings.bin (~600ms after attach so SD is ready) */
    if (!app->settings_loaded && (now - app->attach_ms) >= 600u) {
        app->settings_loaded = 1u;
        cine_settings_load(app);
    }

    /* 3d4. Debounced SD settings.bin flush (writes once on menu/picker close or 1.5s after last toggle) */
    if (app->settings_dirty &&
        ((app->active_view != CINE_VIEW_MENU && app->active_view != CINE_VIEW_PICKER) ||
         (now - app->settings_dirty_ms) >= 1500u)) {
        app->settings_dirty = 0u;
        cine_settings_save(app);
    }

    /* 3e. Non-blocking In-Movie 4:2:2 / Bitrate Table A auto-reload (one-shot when Cine Menu closes) */
    int idle_or_big6 = (app->active_view == CINE_VIEW_NONE || app->active_view == CINE_VIEW_BIG6);
    if (app->cine_422_reload_pending && idle_or_big6) {
        app->cine_422_reload_pending = 0u;
        if (!app->playback_active && !app->tel_is_rec && app->mov_reload_stage == 0 &&
            cine_tel_in_movie_mode(app)) {
            app->mov_reload_stage = 1;
            app->mov_reload_t0 = now;
            app->mov_reload_next_ms = now + 80u;
            /* Still->Movie reload also re-inits Open Gate sensor readout; no need to blink twice */
            app->cine_reload_pending = 0u;
        }
    }
    if (app->mov_reload_stage != 0) {
        cine_mov_reload_tick(app, now);
    }

    /* 3f. Non-blocking Open Gate sensor auto-reload (one-shot when Cine Menu closes) */
    if (app->cine_reload_pending && idle_or_big6 && app->mov_reload_stage == 0) {
        app->cine_reload_pending = 0u;
        if (!app->playback_active && !app->tel_is_rec && app->og_reload_stage == 0) {
            app->og_reload_stage = 1;
            app->og_reload_t0 = now;
            app->og_reload_next_ms = now + 120u;
        }
    }
    if (app->og_reload_stage != 0) {
        cine_og_reload_tick(app, now);
    }

    /* 3f. Debounced SD LUT recipe flush (writes once on close or 1.5s after last dial tick) */
    if (app->lp_recipes_dirty &&
        (app->active_view != CINE_VIEW_PICKER || (now - app->lp_recipes_dirty_ms) >= 1500u)) {
        app->lp_recipes_dirty = 0;
        cine_lp_save_recipes(app);
    }

    /* 4. Redraw only when dirty */
    if (app->dirty) {
        app->dirty = 0u;
        if (app->active_view == CINE_VIEW_MENU) {
            cine_dbl_bmp_set_visible(app, 0);
            cine_menu_render(app);
        } else if (app->active_view == CINE_VIEW_PICKER) {
            cine_dbl_bmp_set_visible(app, 0);
            cine_lp_render(app);
        } else if (app->active_view == CINE_VIEW_DOUBLE || app->active_view == CINE_VIEW_DBL_PREV) {
            cine_dbl_render(app);
        } else if (app->active_view == CINE_VIEW_BIG6) {
            cine_dbl_bmp_set_visible(app, 0);
            cine_big6_render(app);
        } else if (app->active_view == CINE_VIEW_FOCUS) {
            cine_dbl_bmp_set_visible(app, 0);
            cine_fb_render(app);
        } else {
            if (app->hud_suppressed || app->playback_active || app->dbl_auto_stage != 2) {
                cine_dbl_bmp_set_visible(app, 0);
            }
            cine_hud_render(app);
        }
    }
}

/* =========================================================================
 * EventManager::push Hook (libObj.so + 0x008a1894)
 * Runs on input thread -> NEVER calls GPU functions directly!
 * ========================================================================= */
uint32_t cine_event_push_hook(void *mgr, void *ev, int notify) {
    struct cine_app *app = CINE_APP;
    if (app->magic != CINE_MAGIC || !ev) {
        return cine_orig_event_push(mgr, ev, notify);
    }
    if (mgr && !app->evmgr_ptr) app->evmgr_ptr = mgr;

    uint32_t id = *(const volatile uint32_t *)((const uint8_t *)ev + 4u);

    /* When Cine Menu or LookPicker is open, swallow navigation & Trash toggle cleanly */
    if (app->active_view != CINE_VIEW_NONE) {
        if (id == KEY_TRASH_PRESS && app->opt_hold_trash) {
            if (app->active_view == CINE_VIEW_BIG6) {
                /* From BIG 6 Home: Trash opens Cine Menu; closing Cine Menu returns to BIG 6! */
                app->active_view = CINE_VIEW_MENU;
                app->cm_focus_col = 0;
            } else {
                app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
            }
            app->dirty = 1u;
            return 0u;
        }
        /* From BIG 6 Home: MENU opens Sony Menu / MenuA7C2 (returns to BIG 6 on MENU close OR Half-Shutter!) */
        if (app->active_view == CINE_VIEW_BIG6 && id == KEY_MENU_PRESS) {
            app->active_view = CINE_VIEW_NONE;
            app->hud_suppressed = 1u;
            app->big6_menu_watch = 1u;
            app->big6_menu_t0 = cine_now_ms();
            app->dirty = 1u;
            return cine_orig_event_push(mgr, ev, notify);
        }
        /* In BIG 6 when Iris tile (cm_item == 3) is selected, pass Control Wheel straight to Sony for live F-stop! */
        if (app->active_view == CINE_VIEW_BIG6 && app->cm_item == 3 &&
            (id == KEY_WHEEL_CW || id == KEY_WHEEL_CCW)) {
            app->tel_slow_last_ms = 0u;
            return cine_orig_event_push(mgr, ev, notify);
        }
        if (id == KEY_UP_PRESS || id == KEY_DOWN_PRESS ||
            id == KEY_LEFT_PRESS || id == KEY_RIGHT_PRESS ||
            id == KEY_WHEEL_CW || id == KEY_WHEEL_CCW ||
            id == KEY_ENTER_PRESS || id == KEY_MENU_PRESS) {
            inq_push(app, id);
            return 0u;
        }
        if (id == KEY_UP_REL || id == KEY_DOWN_REL ||
            id == KEY_LEFT_REL || id == KEY_RIGHT_REL ||
            id == KEY_ENTER_REL || id == KEY_MENU_REL ||
            id == KEY_TRASH_REL) {
            return 0u;
        }
        /* Half-press shutter keeps BIG 6 Home sticky (autofocus on BIG 6), exits other overlays */
        if (id == KEY_SHUTTER_HALF) {
            if (app->active_view != CINE_VIEW_BIG6) {
                app->active_view = (app->rec_tally == 1) ? CINE_VIEW_BIG6 : CINE_VIEW_NONE;
            }
            app->playback_active = 0u;
            app->dirty = 1u;
        } else if (id == KEY_PLAY_PRESS) {
            app->active_view = CINE_VIEW_NONE;
            app->playback_active = 1u;
            app->hud_suppressed = 1u;
            app->dirty = 1u;
        }
        return cine_orig_event_push(mgr, ev, notify);
    }

    /* Abort running Focus Bracketing immediately if user presses MENU on Live View */
    if (app->fb_state != 0 && id == KEY_MENU_PRESS) {
        cine_fb_stop(app);
        return 0u;
    }

    /* Record last physical press key ID (0x15010xx2) for 4 SYS key inspector */
    if ((id & 0xffff000fu) == 0x15010002u) {
        app->last_key_id = id;
    }

    int pb_live = ((*(const volatile uint32_t *)PLAYBACK_STATE_ADDR) == 0x100u);

    /* Overlay closed: if user was in Sony ISO/WB/Shutter launched from BIG 6, return to BIG 6 on OK/MENU */
    if (app->big6_return_pending) {
        if (id == KEY_ENTER_PRESS || id == KEY_MENU_PRESS) {
            uint32_t now_k = cine_now_ms();
            if ((now_k - app->big6_open_ms) >= 220u) {
                app->big6_return_pending = 0u;
                app->big6_reopen_at_ms = now_k + 180u;
            }
            return cine_orig_event_push(mgr, ev, notify);
        } else if (id == KEY_SHUTTER_HALF || id == KEY_PLAY_PRESS) {
            app->big6_return_pending = 0u;
            app->big6_reopen_at_ms = 0u;
        }
    }

    /* Overlay closed: immediately hide HUD when entering Sony Menu / Playback / Settings */
    if (id == KEY_PLAY_PRESS) {
        app->playback_active = pb_live ? 0u : 1u;
        app->hud_suppressed = app->playback_active ? 1u : 0u;
        app->dirty = 1u;
    } else if (id == KEY_MENU_PRESS) {
        app->playback_active = pb_live ? 1u : 0u;
        /* Always drop HUD when pressing MENU so Sony Stock Menu is NEVER covered! */
        app->hud_suppressed = 1u;
        app->dirty = 1u;
    } else if (id == KEY_SHUTTER_HALF) {
        app->playback_active = 0u;
        app->hud_suppressed = 0u;
        if (app->rec_tally == 1) {
            /* Return cleanly to sticky BIG 6 Home after exiting Sony Menu / Playback */
            app->active_view = CINE_VIEW_BIG6;
            app->tel_last_ms = 0u;
            app->tel_slow_last_ms = 0u;
        }
        app->dirty = 1u;
    } else if (!pb_live && !app->playback_active && app->opt_hold_trash) {
        if (id == KEY_TRASH_PRESS) {
            /* Instant short-press Trash/C -> open Cine Menu (works in Photo & Movie modes!) */
            app->hud_suppressed = 0u;
            app->active_view = CINE_VIEW_MENU;
            app->cm_focus_col = 0;
            app->dirty = 1u;
            return 0u;
        } else if (id == KEY_TRASH_REL) {
            return 0u;
        }
    }

    return cine_orig_event_push(mgr, ev, notify);
}

/* =========================================================================
 * Ticker Setup & SMOD v2 Lifecycle Entry
 * ========================================================================= */
static int setup_runtime(struct cine_app *app) {
    if (app->attached) return 0;

    void *sys = ((ws_inst_fn)FN_WS_GET_INSTANCE)();
    if ((uintptr_t)sys < 0x10000u) return -1;
    void *keys = ((ws_inst_fn)FN_INFRA_GET_INST)();
    if ((uintptr_t)keys < 0x10000u) return -2;

    app->ws_sys = sys;
    app->infra_keys = keys;
    app->ui_tid = cine_tid();

    int urc = ui_init(&app->ui, sys, "CINE_A7C_V3_UI");
    if (urc != 0) return urc;

    cine_memset(app->ticker_buf, 0, UI_PANEL_BYTES);
    ((ctor_fn)FN_WIDGET_CTOR)(app->ticker_buf);
    uintptr_t *orig_vt = *(uintptr_t *const *)app->ticker_buf;
    if (!orig_vt || orig_vt[32] != (uintptr_t)FN_WGT_ON_ANIMATE) return -5;
    app->orig_ticker_vptr = (uintptr_t)orig_vt;
    cine_memcpy(app->ticker_vtable, orig_vt - 2, sizeof(app->ticker_vtable));
    app->ticker_vtable[34] = (uintptr_t)cine_tick;
    *(uintptr_t **)app->ticker_buf = (uintptr_t *)app->ticker_vtable + 2;

    app->ticker_layer_id = ((id_fn)FN_ID_GEN)("CINE_A7C_V3_TICK");
    destroy_ticker_layer(sys, app->ticker_layer_id);
    app->ticker_layer = ((create_layer_fn)FN_WS_CREATE_LAYER)(sys, &app->ticker_layer_id);
    if (!app->ticker_layer) return -6;
    ((bool_fn)FN_LAYER_SET_CLEAR)(app->ticker_layer, 0);
    ((layer_id_fn)FN_WIDGET_SET_LAYER)(app->ticker_buf, &app->ticker_layer_id);
    ((bool_fn)FN_LAYER_SET_ACTIVE)(app->ticker_layer, 1);

    app->attached = 1;
    app->attach_ms = cine_now_ms();
    ((bool_fn)FN_WGT_SET_ANIMATE)(app->ticker_buf, 1);
    return 0;
}

static void teardown_runtime(struct cine_app *app) {
    if (!app->attached) return;
    if (app->ticker_layer) ((bool_fn)FN_LAYER_SET_ACTIVE)(app->ticker_layer, 0);
    ((bool_fn)FN_WGT_SET_ANIMATE)(app->ticker_buf, 0);
    ui_teardown(&app->ui);
    if (app->orig_ticker_vptr) *(uintptr_t **)app->ticker_buf = (uintptr_t *)app->orig_ticker_vptr;
    ((unary_fn)FN_WIDGET_DTOR)(app->ticker_buf);
    destroy_ticker_layer(app->ws_sys, app->ticker_layer_id);
    app->attached = 0;
    app->ticker_layer = 0;
}

int cine_life(int on) {
    struct cine_app *app = CINE_APP;
    if (!on) {
        if (app->magic == CINE_MAGIC) {
            app->magic = 0u; /* Stop input hook & ticker immediately before destroying widgets */
            app->status_magic = 0u;
            app->active_view = CINE_VIEW_NONE;
            app->og_reload_stage = 0;
            cine_fb_stop(app);
            app->lcd_tint_mode = 0;
            cine_fc_set_mode(app, 0); /* Restore stock VPH LCD & unmap /dev/mem */
            cine_ana_set_mode(app, 0); /* Restore stock LCD YUV layout */
            cine_tel_release_locks(app);
            cine_dbl_teardown(app);
            teardown_runtime(app);
            (void)cine_lp_apply_slot(app, 0);
        }
        return 0;
    }

    if (app->magic == CINE_MAGIC && app->attached) {
        /* Re-entering from Mods tab: open Cine Menu cleanly */
        app->hud_suppressed = 0u;
        app->playback_active = 0u;
        app->active_view = CINE_VIEW_MENU;
        app->cm_focus_col = 0;
        app->dirty = 1u;
        return 0;
    }

    cine_memset(app, 0, sizeof(*app));
    cine_menu_init(app);
    cine_lp_init(app);
    cine_dbl_init(app);
    cine_fb_init(app);
    cine_tel_init(app);

    int rc = setup_runtime(app);
    if (rc != 0) return rc;

    app->magic = CINE_MAGIC;
    app->active_view = CINE_VIEW_NONE; /* Never hijack Sony Menu on boot! */
    app->dirty = 1u;
    return 0;
}
