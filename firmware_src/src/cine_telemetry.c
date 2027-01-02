/*
 * CineA7C v3 — Live Camera Telemetry & REC Auto AWB/AE Lock (Sony ILCE-7C FW 2.03)
 *
 * Uses verified FW 2.03 libObj.so (RLC1 relocated) + viewUnified2.so (resolved once
 * via /proc/self/maps) getters & setters:
 *   - DataService::read(0, buf36)             -> live F-number x 100
 *   - viewManagerIf::getModelInfo(11, 0x48)   -> live ISO + AUTO flag
 *   - viewManagerIf::getModelInfo(11, 0x13)   -> live WB mode + Kelvin
 *   - viewManagerIf::getModelInfo(7, 5)       -> live Battery %
 *   - viewUnified2.so:
 *       0x004a525c CmnForUseMultipleViewStatus::getMovieRunningStatus()
 *       0x004adb08 CmnViewModelWrpCameraShutter::getShutterSpeed()
 *       0x004adb52 CmnViewModelWrpCameraShutter::getShutterSpeedDenom()
 *       0x0055a984 CmnViewIsoUtil::getISOtoInt(int)
 *       0x0049f680 CmnViewModelWrpCameraAel::getAel()
 *       0x0049f638 CmnViewModelWrpCameraAel::setAel(int)
 *       0x0042d404 CmnViewModelWrpCameraAwb::getAwb()
 *       0x0042d3bc CmnViewModelWrpCameraAwb::setAwbl(int) [2=ON, 1=OFF]
 */
#include "cine_state.h"

/* Verified Sony ILCE-7C FW 2.03 viewUnified2.so Thumb offsets */
#define VU2_OFF_MOVIE_RUN     0x004a525du
#define VU2_OFF_SHUTTER_NUM   0x004adb09u
#define VU2_OFF_SHUTTER_DEN   0x004adb53u
#define VU2_OFF_ISO_TO_INT    0x0055a985u
#define VU2_OFF_GET_AEL       0x0049f681u
#define VU2_OFF_SET_AEL       0x0049f639u
#define VU2_OFF_GET_AWBL      0x0042d405u
#define VU2_OFF_SET_AWBL      0x0042d3bdu
#define VU2_OFF_BKUP_READ     0x0055771bu /* CmnViewModelIfWrapper::backupRead(int, void*) */
#define VU2_OFF_CAP_STATUS    0x0047ff75u /* CmnViewModelWrpStlRecCapture::captureStatus() */
#define VU2_OFF_SIRCS_CAP     0x0047fcd3u /* CmnViewModelWrpStlRecCapture::sircsCapture() */
#define VU2_OFF_STOP_CAP      0x0047fe0du /* CmnViewModelWrpStlRecCapture::stopCapture(int) */
#define VU2_OFF_EE_FPS_NOADP  0x00437665u /* CmnViewModelWrpCameraEeStatus::setCameraDispResolutionEEFrameRateNoAdapter(int) */
#define VU2_OFF_MOVIE_MODE_ST 0x004a49e9u /* CmnForUseMultipleViewStatus::getMovieModeStatus() */
#define VU2_OFF_REOPEN_RECVIEW 0x006ad1c9u /* CmnViewProcessDataElementCustomMovieRecordingSetting::reopenRecView() */

typedef int   (*fn_vu2_get_i_t)(void);
typedef int   (*fn_vu2_set_i_t)(int);
typedef int   (*fn_vu2_iso_i_t)(int);
typedef void  (*fn_ds_read_t)(int id, void *buf);
typedef void *(*fn_plist_ctor_t)(void *self, uint32_t reserve);
typedef void  (*fn_plist_dtor_t)(void *self);
typedef void  (*fn_plist_add_t)(void *self, uint32_t key, void *param);
typedef void *(*fn_plist_get_t)(const void *self, uint32_t key, uint32_t type);
typedef int   (*fn_vm_get_info_t)(int model_id, int info_id, void *out_list, const void *in_list);
typedef int   (*fn_vm_get_info_str_t)(const char *model_name, int info_id, void *out_list, const void *in_list);
typedef void *(*fn_param_clone_t)(const void *self);
typedef int   (*fn_bkup_read_t)(int id, void *out);

static int tel_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static int tel_str_has(const char *line, int len, const char *sub) {
    int sl = 0;
    while (sub[sl]) sl++;
    if (sl <= 0 || len < sl) return 0;
    for (int i = 0; i <= len - sl; i++) {
        int ok = 1;
        for (int j = 0; j < sl; j++) {
            if (line[i + j] != sub[j]) { ok = 0; break; }
        }
        if (ok) return 1;
    }
    return 0;
}

/* Parse /proc/self/maps once to locate a loaded shared library's r-xp base address */
static uintptr_t tel_find_lib_base(const char *lib_name) {
    long fd = cine_sc3(5 /* open */, (long)"/proc/self/maps", 0 /* O_RDONLY */, 0);
    if (fd < 0) return 0u;

    char buf[512];
    char line[200];
    int lpos = 0;
    uintptr_t found = 0u;

    for (;;) {
        long n = cine_sc3(3 /* read */, fd, (long)buf, (long)sizeof(buf));
        if (n <= 0) break;
        for (long i = 0; i < n; i++) {
            char c = buf[i];
            if (c == '\n') {
                line[lpos] = '\0';
                if (tel_str_has(line, lpos, lib_name) &&
                    tel_str_has(line, lpos, " r-xp ")) {
                    uintptr_t addr = 0u;
                    for (int k = 0; k < lpos; k++) {
                        int hv = tel_hex_val(line[k]);
                        if (hv < 0) break;
                        addr = (addr << 4) | (uintptr_t)hv;
                    }
                    if (addr >= 0x00100000u) {
                        found = addr;
                        break;
                    }
                }
                lpos = 0;
            } else if (lpos < (int)sizeof(line) - 1) {
                line[lpos++] = c;
            }
        }
        if (found) break;
    }
    (void)cine_sc3(6 /* close */, fd, 0, 0);
    return found;
}

static uintptr_t tel_find_vu2_base(void) {
    return tel_find_lib_base("viewUnified2.so");
}

static int tel_model_get_int2(int model_id, int info_id,
                              uint32_t key1, int *out1,
                              uint32_t key2, int *out2) {
    uint32_t plist[8];
    cine_memset(plist, 0, sizeof(plist));
    ((fn_plist_ctor_t)FN_PLIST_CTOR)(plist, 0u);
    int ok = ((fn_vm_get_info_t)FN_VM_GET_INFO)(model_id, info_id, plist, (const void *)0);
    int got = 0;
    if (ok) {
        if (out1 && key1) {
            void *p1 = ((fn_plist_get_t)FN_PLIST_GET)(plist, key1, 1u);
            if (p1 && (uintptr_t)p1 >= 0x10000u) {
                *out1 = *(const int32_t *)((const uint8_t *)p1 + 16);
                got |= 1;
            }
        }
        if (out2 && key2) {
            void *p2 = ((fn_plist_get_t)FN_PLIST_GET)(plist, key2, 1u);
            if (p2 && (uintptr_t)p2 >= 0x10000u) {
                *out2 = *(const int32_t *)((const uint8_t *)p2 + 16);
                got |= 2;
            }
        }
    }
    ((fn_plist_dtor_t)FN_PLIST_DTOR)(plist);
    return got;
}

/* Read exact 0..100% battery via Model 7, Info 1 (in: Key 0x107 = 1 -> out: Key 0x10c) */
static int tel_read_battery_pct(void) {
    /* Clone a valid PrmNumber from Model 7 Info 0 Key 0x100 so we never need operator new */
    uint32_t sample_list[8];
    cine_memset(sample_list, 0, sizeof(sample_list));
    ((fn_plist_ctor_t)FN_PLIST_CTOR)(sample_list, 0u);
    void *cloned = (void *)0;
    if (((fn_vm_get_info_t)FN_VM_GET_INFO)(7, 0, sample_list, (const void *)0)) {
        void *s = ((fn_plist_get_t)FN_PLIST_GET)(sample_list, 0x100u, 1u);
        if (s && (uintptr_t)s >= 0x10000u) {
            void **vptr = *(void ***)s;
            if (vptr && vptr[0]) {
                cloned = ((fn_param_clone_t)vptr[0])(s);
            }
        }
    }
    ((fn_plist_dtor_t)FN_PLIST_DTOR)(sample_list);
    if (!cloned) return -1;

    *(int32_t *)((uint8_t *)cloned + 16) = 1; /* Battery slot 1 */

    uint32_t in_list[8], out_list[8];
    cine_memset(in_list, 0, sizeof(in_list));
    cine_memset(out_list, 0, sizeof(out_list));
    ((fn_plist_ctor_t)FN_PLIST_CTOR)(in_list, 0u);
    ((fn_plist_ctor_t)FN_PLIST_CTOR)(out_list, 0u);
    ((fn_plist_add_t)FN_PLIST_ADD)(in_list, 0x107u, cloned);

    int pct = -1;
    if (((fn_vm_get_info_t)FN_VM_GET_INFO)(7, 1, out_list, in_list)) {
        void *p = ((fn_plist_get_t)FN_PLIST_GET)(out_list, 0x10cu, 1u);
        if (p && (uintptr_t)p >= 0x10000u) {
            int v = *(const int32_t *)((const uint8_t *)p + 16);
            if (v >= 0 && v <= 100) pct = v;
        }
    }
    ((fn_plist_dtor_t)FN_PLIST_DTOR)(out_list);
    ((fn_plist_dtor_t)FN_PLIST_DTOR)(in_list); /* frees cloned automatically */
    return pct;
}

/* Read live Audio L/R level + hardware Peak Hold via Model 154 (0x9a)
 * Verified FW 2.03 viewUnified2.so (0x7378e6..0x73796a):
 *   - Info 2, Key 0x104 (ParamType 6): uint16_t ch[5] live level (ch[0]=CH1, ch[1]=CH2)
 *   - Info 3, Key 0x105 (ParamType 6): uint16_t pk[5] peak hold  (pk[0]=CH1, pk[1]=CH2)
 */
static int tel_read_audio_lr(int *out_l, int *out_r, int *pk_l, int *pk_r) {
    uint32_t out_list[8];
    cine_memset(out_list, 0, sizeof(out_list));
    ((fn_plist_ctor_t)FN_PLIST_CTOR)(out_list, 0u);
    int got = 0;
    if (((fn_vm_get_info_t)FN_VM_GET_INFO)(154, 2, out_list, (const void *)0)) {
        void *p = ((fn_plist_get_t)FN_PLIST_GET)(out_list, 0x104u, 6u);
        if (p && (uintptr_t)p >= 0x10000u) {
            const uint16_t *arr = *(const uint16_t * const *)((const uint8_t *)p + 16);
            if (arr && (uintptr_t)arr >= 0x10000u) {
                *out_l = (int)arr[0];
                *out_r = (int)arr[1];
                got |= 1;
            }
        }
    }
    ((fn_plist_dtor_t)FN_PLIST_DTOR)(out_list);

    if (got && pk_l && pk_r) {
        cine_memset(out_list, 0, sizeof(out_list));
        ((fn_plist_ctor_t)FN_PLIST_CTOR)(out_list, 0u);
        if (((fn_vm_get_info_t)FN_VM_GET_INFO)(154, 3, out_list, (const void *)0)) {
            void *p = ((fn_plist_get_t)FN_PLIST_GET)(out_list, 0x105u, 6u);
            if (p && (uintptr_t)p >= 0x10000u) {
                const uint16_t *arr = *(const uint16_t * const *)((const uint8_t *)p + 16);
                if (arr && (uintptr_t)arr >= 0x10000u) {
                    *pk_l = (int)arr[0];
                    *pk_r = (int)arr[1];
                    got |= 2;
                }
            }
        }
        ((fn_plist_dtor_t)FN_PLIST_DTOR)(out_list);
    }
    return got;
}

/* 15-segment 3dB/step logarithmic scale (-42dB .. 0dB full scale 32767),
 * matching Sony ACT_AudioLevelMeter's native 15-bar meter */
static int tel_audio_to_segs(int raw) {
    static const uint16_t kThr[15] = {
        260u, 370u, 520u, 740u, 1050u,
        1480u, 2100u, 2960u, 4180u, 5900u,
        8350u, 11800u, 16650u, 23500u, 30500u
    };
    int s = 0;
    while (s < 15 && raw >= (int)kThr[s]) s++;
    return s;
}

static int tel_stock_br_mbps(const struct cine_app *app) {
    if (app->tel_mov_br == 14) return 100;
    if (app->tel_mov_br == 11) return 60;
    if (app->tel_mov_br == 10) return 50;
    if (app->tel_mov_br == 6)  return 25;
    if (app->tel_mov_br == 4)  return 16;
    return 100;
}

static int tel_active_br_mbps(const struct cine_app *app) {
    int br = tel_stock_br_mbps(app);
    if (app->tel_mov_fmt == 11) {
        if (app->venc_bitrate == 3)      br = 300;
        else if (app->venc_bitrate == 2) br = 200;
        else if (app->venc_bitrate == 1) br = 150;
    } else if (app->tel_mov_fmt == 10 && app->tel_mov_fps == 4) {
        if (app->venc_bitrate >= 2)      br = 200;
        else if (app->venc_bitrate == 1) br = 150;
    } else if (app->tel_mov_fmt == 10) {
        if (app->venc_bitrate >= 2)      br = 194;
        else if (app->venc_bitrate == 1) br = 100;
    }
    return br > 0 ? br : 100;
}

/* Read Sony's native live Movie Remaining Seconds (Model 212, Info 0x23 -> Key 0x303)
 * verified in FW 2.03 viewUnified2.so ACT_LabelMovieRemain (0x75caa2..0x75cc14),
 * then scale proportionally by (stock_bitrate / active_cine_bitrate). */
static int32_t tel_read_sony_remain_min(const struct cine_app *app) {
    int sec = -1;
    if ((tel_model_get_int2(212, 0x23, 0x303u, &sec, 0u, (int *)0) & 1) == 0 || sec < 0) {
        return -1;
    }
    uint32_t s = (uint32_t)sec;
    if (s > 3599999u) s = 3599999u; /* Cap at ~999h to prevent u32 mul overflow */
    uint32_t stock_br  = (uint32_t)tel_stock_br_mbps(app);
    uint32_t active_br = (uint32_t)tel_active_br_mbps(app);
    if (active_br == 0u) active_br = stock_br;
    return (int32_t)((s * stock_br) / (active_br * 60u));
}

void cine_tel_init(struct cine_app *app) {
    app->vu2_base = tel_find_vu2_base();
    app->tel_last_ms = 0u;
    app->tel_slow_last_ms = 0u;
    app->tel_rec_start_ms = 0u;
    app->tel_is_rec = 0;
    app->tel_rec_sec = 0;
    app->tel_shutter_num = 0;
    app->tel_shutter_den = 0;
    app->tel_fnum100 = 0;
    app->tel_iso = 0;
    app->tel_iso_auto = 0;
    app->tel_wb_mode = 0;
    app->tel_wb_kelvin = 0;
    app->tel_batt = -1;
    app->tel_rem_min = -1;
    app->tel_sd_last_ms = 0u;
    app->tel_ael_active = 0;
    app->tel_awbl_active = 0;
    app->rec_ae_locked = 0;
    app->rec_awb_locked = 0;
}

void cine_tel_release_locks(struct cine_app *app) {
    if (!app->vu2_base) {
        app->rec_ae_locked = 0;
        app->rec_awb_locked = 0;
        return;
    }
    if (app->rec_ae_locked) {
        (void)((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_SET_AEL))(1 /* UNLOCKED */);
        app->rec_ae_locked = 0;
    }
    if (app->rec_awb_locked) {
        (void)((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_SET_AWBL))(1 /* AWBL_OFF */);
        app->rec_awb_locked = 0;
    }
}

void cine_tel_tick(struct cine_app *app) {
    uint32_t now = cine_now_ms();
    int in_big6 = (app->active_view == CINE_VIEW_BIG6);
    uint32_t fast_period = in_big6 ? 33u : 220u;
    if ((now - app->tel_last_ms) < fast_period) return;
    app->tel_last_ms = now;

    if (!app->vu2_base) {
        app->vu2_base = tel_find_vu2_base();
    }

    int changed = 0;

    /* 0. 30fps Smooth Audio VU + Hardware Peak Hold (BIG 6 only) */
    if (in_big6) {
        int al = 0, ar = 0, pl = 0, pr = 0;
        int agot = tel_read_audio_lr(&al, &ar, &pl, &pr);
        if (agot & 1) {
            int tl = tel_audio_to_segs(al);
            int tr = tel_audio_to_segs(ar);
            /* Broadcast PPM ballistics: instant attack, smooth 1-seg/frame decay */
            int nl = (tl >= app->tel_audio_l) ? tl : (app->tel_audio_l - 1);
            int nr = (tr >= app->tel_audio_r) ? tr : (app->tel_audio_r - 1);
            if (nl < 0) nl = 0;
            if (nr < 0) nr = 0;
            int npl = (agot & 2) ? tel_audio_to_segs(pl) : nl;
            int npr = (agot & 2) ? tel_audio_to_segs(pr) : nr;
            if (nl != app->tel_audio_l || nr != app->tel_audio_r ||
                npl != app->tel_audio_pk_l || npr != app->tel_audio_pk_r) {
                app->tel_audio_l = nl;
                app->tel_audio_r = nr;
                app->tel_audio_pk_l = npl;
                app->tel_audio_pk_r = npr;
                changed = 1;
            }
        }
    }

    /* Slow telemetry (~200ms) for REC status, Shutter, Iris, ISO, WB, Battery, Locks */
    int do_slow = (!in_big6) || (app->tel_slow_last_ms == 0u) || ((now - app->tel_slow_last_ms) >= 200u);
    if (!do_slow) {
        if (changed) app->dirty = 1u;
        return;
    }
    app->tel_slow_last_ms = now;

    /* 1. Live Movie Recording Status (STBY vs REC) */
    int is_rec = 0;
    if (app->vu2_base) {
        is_rec = (((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_MOVIE_RUN))() != 0) ? 1 : 0;
    }

    if (is_rec != app->tel_is_rec) {
        app->tel_is_rec = is_rec;
        changed = 1;
        if (is_rec) {
            app->tel_rec_start_ms = now;
            app->tel_rec_sec = 0;
            /* REC Auto AWB/AE Lock on REC start */
            if (app->vu2_base && app->rec_lock_mode > 0) {
                if ((app->rec_lock_mode == 1 || app->rec_lock_mode == 3) && !app->rec_awb_locked) {
                    (void)((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_SET_AWBL))(2 /* AWBL_ON */);
                    app->rec_awb_locked = 1;
                }
                if ((app->rec_lock_mode == 2 || app->rec_lock_mode == 3) && !app->rec_ae_locked) {
                    (void)((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_SET_AEL))(0 /* AEL_LOCKED */);
                    app->rec_ae_locked = 1;
                }
            }
        } else {
            app->tel_rec_sec = 0;
            /* Release locks automatically when recording stops */
            cine_tel_release_locks(app);
        }
    } else if (is_rec) {
        int32_t sec = (int32_t)((now - app->tel_rec_start_ms) / 1000u);
        if (sec != app->tel_rec_sec) {
            app->tel_rec_sec = sec;
            changed = 1;
        }
    }

    /* 2. Full Big 6 Telemetry (when BIG 6 HOME, MINI HUD, Cine Menu, or Open Gate guard is active) */
    int need_tel = (app->active_view == CINE_VIEW_BIG6) ||
                   (app->active_view == CINE_VIEW_MENU) ||
                   (app->active_view == CINE_VIEW_VSHUT) ||
                   (app->venc_opengate != 0) ||
                   (app->eshut_mode != 0) ||
                   (app->rec_tally == 2 && app->active_view == CINE_VIEW_NONE &&
                    !app->hud_suppressed && !app->playback_active);
    if (need_tel) {

        /* Shutter speed (num / denom) */
        if (app->vu2_base) {
            int snum = ((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_SHUTTER_NUM))();
            int sden = ((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_SHUTTER_DEN))();
            if (snum != app->tel_shutter_num || sden != app->tel_shutter_den) {
                int had_prev = (app->tel_shutter_den > 0);
                app->tel_shutter_num = snum;
                app->tel_shutter_den = sden;
                /* Auto-reload Variable Shutter cleanly whenever user dials a new base shutter! */
                if (had_prev && (app->eshut_delta != 0 || app->eshut_auto_scan != 0 ||
                                 (app->eshut_mode != 0 && sden < 8000))) {
                    app->eshut_delta = 0;
                    app->eshut_auto_scan = 0;
                    if (sden < 8000) app->eshut_mode = 0;
                }
                changed = 1;
            }
        }

        /* Aperture (DataService::read(0) -> uint16[0] = fnum * 100, uint16[5] = valid) */
        uint8_t ds_buf[40];
        cine_memset(ds_buf, 0, sizeof(ds_buf));
        ((fn_ds_read_t)FN_DATA_SERVICE_READ)(0, ds_buf);
        uint16_t ap_valid = *(const uint16_t *)(ds_buf + 10);
        int32_t fnum100 = ap_valid ? (int32_t)(*(const uint16_t *)(ds_buf + 0)) : 0;
        if (fnum100 != app->tel_fnum100) {
            app->tel_fnum100 = fnum100;
            changed = 1;
        }

        /* ISO (Model 11 Info 0x48 -> key 0x1f4 raw, key 0x428 auto) */
        int iso_raw = 0, iso_auto_raw = 0;
        int igot = tel_model_get_int2(11, 0x48, 0x1f4u, &iso_raw, 0x428u, &iso_auto_raw);
        if (igot & 1) {
            int iso_val = app->vu2_base
                ? ((fn_vu2_iso_i_t)(app->vu2_base + VU2_OFF_ISO_TO_INT))(iso_raw)
                : iso_raw;
            int is_auto = ((iso_val == 0) || ((igot & 2) && (iso_auto_raw == 2))) ? 1 : 0;
            if (iso_val != app->tel_iso || is_auto != app->tel_iso_auto) {
                app->tel_iso = iso_val;
                app->tel_iso_auto = is_auto;
                changed = 1;
            }
        }

        /* WB (Model 11 Info 0x13 -> key 0x138 mode, key 0x141 kelvin) */
        int wb_m = 0, wb_k = 0;
        int wgot = tel_model_get_int2(11, 0x13, 0x138u, &wb_m, 0x141u, &wb_k);
        if (wgot & 1) {
            if (wb_m != app->tel_wb_mode || ((wgot & 2) && wb_k != app->tel_wb_kelvin)) {
                app->tel_wb_mode = wb_m;
                if (wgot & 2) app->tel_wb_kelvin = wb_k;
                changed = 1;
            }
        }

        /* Battery % (Model 7 Info 1 -> key 0x10c = exact 0..100%) */
        int batt = tel_read_battery_pct();
        if (batt >= 0 && batt <= 100 && batt != app->tel_batt) {
            app->tel_batt = batt;
            changed = 1;
        }

        /* Live Movie File Format (4K/HD/AVCHD), FPS, Bitrate & NTSC/PAL
         * Uses CmnViewModelIfWrapper::backupRead (vu2 + 0x0055771b -> CmnMRUtil::Bkup_Read)
         * so it reads live RAM/MR values in all modes (M, Movie, MR1/2/3). */
        fn_bkup_read_t bkup_fn = app->vu2_base
            ? (fn_bkup_read_t)(app->vu2_base + VU2_OFF_BKUP_READ)
            : (fn_bkup_read_t)FN_BKUP_READ;
        uint32_t mfmt = 0u;
        uint8_t  mfps = 0u, mbr = 0u, mpal = 0u;
        if (bkup_fn(0x01071452, &mfmt) == 0) {
            int fmt = (int)(mfmt & 0xFFu);
            (void)bkup_fn(0x010704fd, &mpal);
            if (fmt == 11) {
                /* Verified FW 2.03: 0x01071459 = Bitrate (14=100M, 11=60M), 0x01070cd9 = FPS (2=30p/25p, 3=24p) */
                (void)bkup_fn(0x01071459, &mbr);
                (void)bkup_fn(0x01070cd9, &mfps);
            } else if (fmt == 10) {
                /* Verified FW 2.03: 0x01071469 = Bitrate (14=100M, 11=60M, 10=50M, 6=25M, 4=16M),
                 *                   0x01071468 = FPS (1=60p/50p, 2=30p/25p, 3=24p, 4=120p/100p) */
                (void)bkup_fn(0x01071469, &mbr);
                (void)bkup_fn(0x01071468, &mfps);
            }
            if (fmt != app->tel_mov_fmt || (int)mfps != app->tel_mov_fps ||
                (int)mbr != app->tel_mov_br || (int)(mpal != 0u) != app->tel_mov_pal) {
                app->tel_mov_fmt = fmt;
                app->tel_mov_fps = (int)mfps;
                app->tel_mov_br  = (int)mbr;
                app->tel_mov_pal = (mpal != 0u) ? 1 : 0;
                changed = 1;
            }
        }

        /* Auto-disarm Open Gate R726 if user switches out of 4K 24p NTSC (prevents sensor freeze!) */
        if (app->venc_opengate != 0 && !app->tel_is_rec && app->tel_mov_fmt != 0 &&
            (app->tel_mov_fmt != 11 || app->tel_mov_fps != 3 || app->tel_mov_pal == 0)) {
            int vfd = (int)cine_sc3(5 /* __NR_open */, (long)"/proc/cine_venc", 1 /* O_WRONLY */, 0);
            if (vfd >= 0) {
                char g0[2] = { 'G', '0' };
                (void)cine_sc3(4 /* __NR_write */, vfd, (long)g0, 2);
                (void)cine_sc3(6 /* __NR_close */, vfd, 0, 0);
            }
            app->venc_opengate = 0;
            changed = 1;
        }

        /* Remaining SD Recording Time via Sony Model 15 Info 0xC9 (ONLY when BIG 6 is visible — avoids SD polling!) */
        if (app->active_view == CINE_VIEW_BIG6) {
            int32_t rem_min = tel_read_sony_remain_min(app);
            if (rem_min != app->tel_rem_min) {
                app->tel_rem_min = rem_min;
                changed = 1;
            }
        }

        /* Live AEL / AWBL active badges */
        if (app->vu2_base) {
            int ael_on  = (((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_GET_AEL))() == 0) ? 1 : 0;
            int awbl_on = (((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_GET_AWBL))() == 2) ? 1 : 0;
            if (ael_on != app->tel_ael_active || awbl_on != app->tel_awbl_active) {
                app->tel_ael_active = ael_on;
                app->tel_awbl_active = awbl_on;
                changed = 1;
            }
        }
    }

    if (changed && ((app->active_view == CINE_VIEW_BIG6) ||
                    (app->active_view == CINE_VIEW_VSHUT) ||
                    (app->active_view == CINE_VIEW_NONE &&
                     !app->hud_suppressed && !app->playback_active))) {
        app->dirty = 1u;
    }
}

/* 1 if Sony still-capture / burst pipeline is currently busy, 0 when idle */
int cine_tel_still_busy(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return 0;
    return (((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_CAP_STATUS))() != 0) ? 1 : 0;
}

/* Trigger 1 still capture cleanly via Sony's native sircsCapture() */
void cine_tel_trigger_shutter(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return;
    typedef void (*fn_vu2_void_t)(void);
    ((fn_vu2_void_t)(app->vu2_base + VU2_OFF_SIRCS_CAP))();
}

/* Release still capture cleanly via Sony's native stopCapture(0) */
void cine_tel_stop_shutter(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return;
    ((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_STOP_CAP))(0);
}

/* Re-apply Rear LCD EE Frame Rate immediately (used by RearLcd60fps toggle) */
void cine_tel_apply_ee_fps(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return;
    ((fn_vu2_set_i_t)(app->vu2_base + VU2_OFF_EE_FPS_NOADP))(1);
}

/* 1 if camera is currently in Movie / S&Q recording mode, 0 otherwise */
int cine_tel_in_movie_mode(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return 0;
    return (((fn_vu2_get_i_t)(app->vu2_base + VU2_OFF_MOVIE_MODE_ST))() != 0) ? 1 : 0;
}

/* Re-open current recording view matching physical Mode Dial (re-inits ISP Table A in RAM) */
void cine_tel_reopen_rec_view(struct cine_app *app) {
    if (!app->vu2_base) app->vu2_base = tel_find_vu2_base();
    if (!app->vu2_base) return;
    typedef void (*fn_vu2_reopen_t)(void *);
    ((fn_vu2_reopen_t)(app->vu2_base + VU2_OFF_REOPEN_RECVIEW))((void *)0);
}
