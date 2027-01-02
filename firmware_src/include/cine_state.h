/*
 * CineA7C v3 — Unified Clean State (Context Guard + CineMenu + CineLookPicker)
 */
#ifndef CINE_STATE_H
#define CINE_STATE_H

#include <stdint.h>
#include "a7c_fw203.h"
#include "ui_cine.h"

#define CINE_MAGIC          0x43413733u /* "CA73" */
#define CINE_HOLD_MS        550u

/* LookPicker data layer supports up to 64 look slots (0 = Stock, 1..64 = LUT slots).
 * zvc_fl4 RTOS currently populates the first ZVC_LOOK_COUNT (18) slots; the
 * 56-slot 3D LUT FilmSims3D RTOS backend can fill the remaining slots later. */
#define LP_MAX_SLOTS        64
#define LP_TOTAL_ITEMS      (LP_MAX_SLOTS + 1)
#define LP_ROWS             6
#define LP_NUM_PARAMS       10
#define LP_PKT_BYTES        2048u
#define LP_SD_BUF_BYTES     4096u

/* Active overlay view (mutually exclusive floating dialogs) */
enum {
    CINE_VIEW_NONE     = 0,  /* Stock Live View (+ optional Cine HUD overlay) */
    CINE_VIEW_MENU     = 1,  /* Independent floating Cine Menu (does NOT replace Sony Menu) */
    CINE_VIEW_PICKER   = 2,  /* Independent Cine LookPicker (Layout A: 4-edge HUD, 10-axis Tune + SD Import) */
    CINE_VIEW_DOUBLE   = 3,  /* In-Camera 24MP Double Exposure Studio */
    CINE_VIEW_DBL_PREV = 4,  /* In-Camera Full-Color Preview of /DOUBLE/DBL_XXXX.JPG */
    CINE_VIEW_BIG6     = 5,  /* Full-Screen Sony FX6 / VENICE BIG 6 (Home) Screen */
    CINE_VIEW_FOCUS    = 6,  /* In-Camera Focus Bracketing Studio */
    CINE_VIEW_VSHUT    = 7   /* Floating Live View Variable Shutter Slider (decimal + 1/16K-32K) */
};

/* Cine HUD overlay style on Live View */
enum {
    HUD_OFF     = 0,
    HUD_ARRI    = 1,
    HUD_SONY_FX = 2,
    HUD_BMD     = 3,
    HUD_BIG_SIX = 4,
    HUD_COUNT   = 5
};

/* 16 real Aspect Ratio frame guides (+ OFF) */
enum {
    GUIDE_OFF   = 0,
    GUIDE_276   = 1,  /* 2.76:1 Ultra Panavision */
    GUIDE_239   = 2,  /* 2.39:1 Anamorphic Scope */
    GUIDE_235   = 3,  /* 2.35:1 Cinemascope */
    GUIDE_200   = 4,  /* 2.00:1 Univisium */
    GUIDE_190   = 5,  /* 1.90:1 DCI Full */
    GUIDE_185   = 6,  /* 1.85:1 Cinema Flat */
    GUIDE_169   = 7,  /* 16:9   Widescreen */
    GUIDE_166   = 8,  /* 1.66:1 European Flat */
    GUIDE_32    = 9,  /* 3:2    Full Sensor */
    GUIDE_143   = 10, /* 1.43:1 IMAX */
    GUIDE_137   = 11, /* 1.37:1 Academy */
    GUIDE_43    = 12, /* 4:3    Classic */
    GUIDE_54    = 13, /* 5:4    Large Format */
    GUIDE_11    = 14, /* 1:1    Square */
    GUIDE_45    = 15, /* 4:5    Social Vertical */
    GUIDE_916   = 16, /* 9:16   Reels / Vertical */
    GUIDE_COUNT = 17
};

/* Cine Menu Tabs (5 vertical tabs on left column) */
enum {
    CM_TAB_HUD    = 0,
    CM_TAB_LOOK   = 1,
    CM_TAB_CINE   = 2,
    CM_TAB_PHOTO  = 3,
    CM_TAB_SYSTEM = 4,
    CM_TAB_COUNT  = 5
};

/* LookPicker Tabs (3 clear tabs) */
enum {
    LP_TAB_LOOKS  = 0,
    LP_TAB_TUNE   = 1,
    LP_TAB_IMPORT = 2,
    LP_TAB_COUNT  = 3
};

/* LookPicker Category Filter Pills (ALL / FUJI / SONY / CINE / FILM) */
enum {
    LP_FILTER_ALL  = 0,
    LP_FILTER_FUJI = 1,
    LP_FILTER_SONY = 2,
    LP_FILTER_CINE = 3,
    LP_FILTER_FILM = 4,
    LP_FILTER_COUNT = 5
};

/* 6 active hardware ISP axes (zvc_fl4_fw203.ko) + 4 extended axes (ready for
 * the upcoming 10-axis kernel driver; UI-live & state-persisted now). */
enum {
    PAR_CONTRAST   = 0,
    PAR_HIGHLIGHT  = 1,
    PAR_SHADOW     = 2,
    PAR_FADE       = 3,
    PAR_SATURATION = 4,
    PAR_STRENGTH   = 5,
    PAR_WB_BA      = 6,  /* -5..+5 Blue <-> Amber */
    PAR_WB_GM      = 7,  /* -5..+5 Green <-> Magenta */
    PAR_SPLIT_SH   = 8,  /* -5..+5 Shadow Split Tone */
    PAR_SPLIT_HI   = 9   /* -5..+5 Highlight Split Tone */
};

/* Per-slot 10-axis Tune memory (keep 4-byte alignment) */
struct lp_slot_adj {
    int8_t  contrast;   /* -9..+9 */
    int8_t  saturation; /* -9..+9 */
    int8_t  highlight;  /* -9..+9 */
    int8_t  shadow;     /* -9..+9 */
    uint8_t fade;       /*  0..9  */
    uint8_t strength10; /*  1..10 */
    int8_t  wb_ba;      /* -5..+5 */
    int8_t  wb_gm;      /* -5..+5 */
    int8_t  split_sh;   /* -5..+5 */
    int8_t  split_hi;   /* -5..+5 */
    uint8_t pad[2];
} __attribute__((aligned(4)));

/* Thread-safe input event ring (written by EventManager::push hook, drained on UI thread) */
#define INPUT_Q_CAP 16
struct input_queue {
    volatile uint32_t head;
    volatile uint32_t tail;
    volatile uint32_t keys[INPUT_Q_CAP];
};

struct cine_app {
    /* mlv2 Mods menu live status header (must stay at offset 0) */
    uint32_t status_magic;     /* 0x46534c31u ("FSL1") */
    char     status_text[16];

    uint32_t magic;
    int32_t  attached;
    uint32_t ui_tid;
    uint32_t last_tick_ms;

    /* System handles & Ticker widget */
    void    *ws_sys;
    void    *infra_keys;
    void    *ticker_layer;
    uint32_t ticker_layer_id;
    uintptr_t orig_ticker_vptr;
    uintptr_t ticker_vtable[42];
    uint8_t  ticker_buf[UI_PANEL_BYTES];

    /* Shared Cine Rounded UI Engine */
    struct ui_ctx ui;

    /* Context Isolation (Live View vs Sony Menu vs Playback) */
    volatile uint32_t hud_suppressed;     /* 1 while user opened Sony Menu / Settings / Playback */
    volatile uint32_t playback_active;    /* 1 while user is inside Sony Playback */
    volatile uint32_t active_view;        /* CINE_VIEW_NONE / MENU / PICKER */
    uint32_t dirty;                       /* 1 = redraw needed on UI thread */

    /* Hold-Trash detector (short press = Sony EVF/LCD intact; hold >= 550ms = Cine Menu) */
    volatile uint32_t trash_down;
    volatile uint32_t trash_down_ms;
    volatile uint32_t trash_hold_fired;
    volatile uint32_t trash_replaying;    /* 1 while re-injecting short Trash to Sony */
    void             *evmgr_ptr;          /* captured EventManager* for safe short-press replay */

    /* Input queue (input thread -> UI thread) */
    struct input_queue inq;

    /* Touch & Swipe state (independent of Menu Touch Full) */
    uint32_t last_touch_state;
    uint32_t swipe_mode;       /* 0=none, 1=left->right (Picker), 2=top->down (Menu) */
    int32_t  swipe_x0;
    int32_t  swipe_y0;
    uint32_t swipe_t0;
    int32_t  touch_down;
    int32_t  touch_x;
    int32_t  touch_y;
    uint32_t wait_touch_release; /* Prevents swipe-lift from immediately closing overlay */

    /* ---------------- Cine Menu State (2-column A7C nav) ---------------- */
    int32_t  cm_tab;           /* 0..2 (HUD / LOOK / SYSTEM) */
    int32_t  cm_focus_col;     /* 0 = Tab column (left), 1 = Item list (right) */
    int32_t  cm_item;          /* 0..3 selected item inside current tab */

    /* Cine HUD & Video Recording Settings */
    int32_t  frame_guide;      /* GUIDE_OFF .. GUIDE_916 */
    int32_t  center_mark;      /* 0=OFF, 1=CROSS, 2=CORNERS, 3=BOTH */
    int32_t  rec_tally;        /* 0=OFF, 1=BIG 6 HUD, 2=REC TALLY, 3=BIG6+TALLY */
    int32_t  rec_lock_mode;    /* 0=OFF, 1=AWB, 2=AE, 3=AWB+AE (Auto lock on REC!) */
    int32_t  venc_bitrate;     /* 0=STOCK(100M), 1=150M, 2=200M, 3=300M V90 (real /proc/cine_venc B0..B3) */
    int32_t  venc_422;         /* 0=4:2:0, 1=1080p, 2=4K+HD 10-bit 4:2:2 (real /proc/cine_venc C0..C2) */
    int32_t  venc_gop;         /* 0=LONG-GOP, 1=SHORT-GOP, 2=ALL-INTRA (real /proc/cine_venc I0..I2) */
    int32_t  venc_opengate;    /* 0=OFF, 1=Open Gate 3:2 6K 24p/25p (real /proc/cine_venc G0..G1) */
    int32_t  venc_nr_off;      /* 0=STOCK, 1=Movie NR OFF (CAMNRMOV OnOff[0..4]=0 via N0..N1) */
    int32_t  lcd_color_idx;    /* 0..15 (7 = Stock Neutral) Monitor-Only LCD/EVF PanelColor */
    int32_t  matte_dim;        /* 0=LINE, 1=DIM 50% */

    /* ---------------- Live Telemetry & REC Auto-Lock (Wave 2 Big 6) ---------------- */
    uintptr_t vu2_base;        /* runtime r-xp base of /usr/lib/viewUnified2.so */
    uint32_t  tel_last_ms;     /* fast tick (~33ms in BIG 6 for 30fps Audio VU) */
    uint32_t  tel_slow_last_ms;/* slow tick (~200ms for ISO/WB/Shutter/Batt) */
    uint32_t  tel_rec_start_ms;
    int32_t   tel_is_rec;      /* 0=STBY, 1=REC */
    int32_t   tel_rec_sec;     /* elapsed seconds while recording */
    int32_t   tel_shutter_num;
    int32_t   tel_shutter_den;
    int32_t   tel_fnum100;     /* e.g. 180 -> F1.8, 280 -> F2.8, 0 -> -- */
    int32_t   tel_iso;         /* e.g. 800, 0 -> -- */
    int32_t   tel_iso_auto;    /* 1 if ISO AUTO */
    int32_t   tel_wb_mode;     /* 1=AWB, 2=DAY, ..., 14=CTEMP */
    int32_t   tel_wb_kelvin;   /* e.g. 5500 */
    int32_t   tel_batt;        /* 0..100, -1=unknown */
    int32_t   tel_audio_l;     /* CH1 audio level (0..15 segments, PPM smoothed) */
    int32_t   tel_audio_r;     /* CH2 audio level (0..15 segments, PPM smoothed) */
    int32_t   tel_audio_pk_l;  /* CH1 Sony hardware peak hold (0..15) */
    int32_t   tel_audio_pk_r;  /* CH2 Sony hardware peak hold (0..15) */
    int32_t   tel_mov_fmt;     /* 11=XAVC S 4K, 10=XAVC S HD, 3=AVCHD, 4=MP4 */
    int32_t   tel_mov_fps;     /* 10=60p/50p, 14=30p/25p, 11=24p, 4/6=120p/100p */
    int32_t   tel_mov_br;      /* 2=100M, 3=60M, 1=50M, 4=25M, 5/6=16M */
    int32_t   tel_mov_pal;     /* 0=NTSC, 1=PAL (0x010704fd) */
    int32_t   tel_ael_active;  /* 1 if AE locked */
    int32_t   tel_awbl_active; /* 1 if AWB locked */
    int32_t   rec_ae_locked;   /* 1 if WE locked AE on REC start */
    int32_t   rec_awb_locked;  /* 1 if WE locked AWB on REC start */
    volatile uint32_t big6_return_pending; /* 1 while inside Sony native ISO/WB/Shutter view */
    volatile uint32_t big6_open_ms;        /* timestamp when Sony native view was opened */
    volatile uint32_t big6_reopen_at_ms;   /* non-zero: reopen BIG 6 at this timestamp */
    volatile uint8_t  big6_menu_watch;     /* 0=idle, 1=wait Sony Menu open, 2=watch Sony Menu close -> return BIG 6 */
    uint32_t          big6_menu_t0;        /* timeout base for big6_menu_watch==1 */
    volatile uint32_t last_key_id; /* Live hex key detector */
    int32_t  opt_hold_trash;   /* 1 = Short-press Trash opens Cine Menu */
    int32_t  opt_swipe_picker; /* 1 = Swipe Left opens LookPicker */
    int32_t  opt_swipe_menu;   /* 1 = Swipe Top opens Cine Menu */

    /* ---------------- Cine LookPicker State (Up to 64 LUTs + 10 Tune + SD) ---------------- */
    int32_t  lp_tab;           /* LP_TAB_LOOKS / IMPORT */
    int32_t  lp_focus_col;     /* 2-Zone Hardware Focus: 0 = Zone 1 (Brand & Look List), 1 = Zone 2 (Bottom Tune Bar) */
    int32_t  lp_cursor;        /* 0 = Stock, 1..lp_active_count */
    int32_t  lp_scroll;        /* rolling 5-row window (index inside active category filter) */
    int32_t  lp_sel;           /* currently applied LUT slot (0..64) */
    int32_t  lp_last_sel;      /* last non-zero LUT slot (1..64) */
    int32_t  lp_filter;        /* LP_FILTER_ALL / FUJI / SONY / CINE / FILM */
    int32_t  lp_nav_dir;       /* -1/0/+1 last D-pad direction (hold-repeat fast jump) */
    uint32_t lp_nav_ms;        /* timestamp of last D-pad nav press */
    int32_t  lp_ab_orig;       /* 1 = A/B comparing original Stock */
    int32_t  lp_tune_idx;      /* 0..9 active Tune axis (PAR_*) */
    int32_t  lp_tune_scroll;   /* Bottom Tune Page: 0 = Page 1/2, 1 = Page 2/2 */
    int32_t  lp_pack_cursor;   /* 0 = Built-in 56 (3D), 1..sd.pack_count */
    int32_t  lp_pack_scroll;
    int32_t  lp_pack_applied;
    int32_t  lp_catalog_ready;
    int32_t  lp_last_rc;
    int32_t  lp_active_count;  /* 1..LP_MAX_SLOTS */
    int32_t  lp_custom_pack;   /* 0 = Built-in, 1 = SD Pack */
    uint32_t lp_cur_digest;
    uint8_t *lp_sd_pkts;       /* mmap2 buffer, up to 18 x 2048 B SD pack packets */

    struct lp_slot_adj slot_adj[LP_TOTAL_ITEMS];
    uint8_t  sd_buf[LP_SD_BUF_BYTES] __attribute__((aligned(8)));
    uint8_t  pkt_buf[LP_PKT_BYTES];
    char     look_names[LP_TOTAL_ITEMS][32];
    uint8_t  look_cat[LP_TOTAL_ITEMS]; /* 0=uncategorized, 1..4 = LP_FILTER_FUJI..FILM */
    char     pack_banner[36];

    /* ---------------- In-Camera Double Exposure Studio ---------------- */
    int32_t  dbl_mode;         /* 0=SCREEN, 1=AVERAGE, 2=LIGHTEN, 3=ADD, 4=DARKEN */
    int32_t  dbl_mix_idx;      /* 0..4 (50/50, 60/40, 70/30, 40/60, 30/70) */
    int32_t  dbl_cursor;       /* 0..3 */
    int32_t  dbl_busy;         /* 1 while streaming MCU blend in progress */
    int32_t  dbl_pct;          /* 0..100 */
    int32_t  dbl_pair_ok;      /* 1 if 2 newest JPGs found */
    int32_t  dbl_auto_stage;   /* 0=OFF, 1=WAIT_SHOT1, 2=WAIT_SHOT2 (Canon/Fuji Auto 2-Shot!) */
    uint32_t dbl_last_poll_ms; /* throttle SD poll to ~700ms in Auto 2-Shot mode */
    uint32_t dbl_saved_until_ms; /* show brief SAVED toast on Live View */
    void    *dbl_work;         /* temporary mmap2 workspace (freed on finish/abort) */
    char     dbl_baseline[32]; /* newest JPG filename when Auto 2-Shot started */
    char     dbl_path_a[96];
    char     dbl_path_b[96];
    char     dbl_name_a[32];
    char     dbl_name_b[32];
    char     dbl_out_name[20];
    char     dbl_out_path[64];
    char     dbl_status[64];
    char     dbl_pending[32];       /* Burst-safe debounce: wait for SD quiescence before decode/blend */
    uint32_t dbl_pending_since_ms;  /* Timestamp when dbl_pending was first observed unchanged */

    /* GPU Bitmap Layer (GEN_CacheInsImg 480x320) for Ghost Overlay & Preview */
    void    *dbl_bmp_layer;
    uint32_t dbl_bmp_layer_id;
    int32_t  dbl_bmp_ready;
    int32_t  dbl_bmp_visible;
    uint8_t  dbl_bmp_wgt[640] __attribute__((aligned(8)));

    /* ---------------- Hardware LCD False Color & Tint (VPH 0xF3445000) ---------------- */
    int32_t   fc_mode;          /* 0=OFF, 1=Rec.709, 2=S-Log3, 3=Atomos, 4=Skin, 5..7=Mon LUT */
    int32_t   lcd_tint_mode;    /* 0=STOCK, 1..7=LCD WB/Tint compensation (shared VPH owner!) */
    int32_t   fc_bak_valid;     /* 1 if stock LCD chroma + LUT backed up */
    int32_t   fc_paused;        /* 1 while auto-paused in Sony Menu / ABayCine Menu / Playback */
    uintptr_t fc_panel_va;      /* mmap2 VA of 0xF3445000 */
    uint32_t  fc_last_ms;       /* watcher tick throttle */
    uint32_t  fc_bak_yc[4];     /* backup of 0xF344512C..0xF3445138 */
    uint32_t  fc_bak_lut[3][17];/* backup of 0xF3445400/450/4A0 */

    /* ---------------- Hardware LCD Anamorphic Desqueeze (VdfCh target=1) ---------------- */
    int32_t   ana_mode;         /* 0=OFF, 1=1.33x, 2=1.5x, 3=1.6x */
    int32_t   ana_paused;       /* 1 while paused in Playback */
    int32_t   ana_bak_valid;    /* 1 if stock 40-byte VdfCh LCD layout backed up */
    uint32_t  ana_last_ms;      /* watcher tick throttle */
    uint8_t   ana_bak[40];      /* backup of VDF_PRM_INPUT_GET_YUV_LAYOUT_COMP */

    /* ---------------- SD Settings Persistence (A:/ABAYCINE/settings.bin) ---------------- */
    uint8_t   settings_loaded;  /* 1 after boot-time auto-load attempted */
    uint8_t   settings_dirty;   /* 1 = pending debounced write to settings.bin */
    uint32_t  settings_dirty_ms;
    uint32_t  attach_ms;        /* attach timestamp (wait ~600ms before first SD load) */

    /* ---------------- Open Gate 3:2 libmpr.so tkhd File Tag Hook + Auto-Reload ---------------- */
    int32_t   og_tkhd_hooked;   /* 1 if libmpr.so tkhd serializer hooked */
    uintptr_t og_tkhd_site;     /* live VA in libmpr.so */
    uintptr_t og_tkhd_tramp;    /* mmap2 RWX replay trampoline */
    int32_t   og_reload_stage;  /* 0=IDLE, 1=SEND_PLAY, 2=WAIT_PLAY, 3=SEND_HALF, 4=VERIFY */
    uint32_t  og_reload_t0;     /* start timestamp for 2.5s safety timeout */
    uint32_t  og_reload_next_ms;/* next step timestamp */
    uint8_t   cine_reload_pending;     /* 1 = run one-shot Playback->Half-Shutter reload when Cine Menu closes */
    uint8_t   cine_422_reload_pending; /* 1 = run in-Movie Still->Movie Table A reload when Cine Menu closes */
    int32_t   mov_reload_stage;        /* 0=IDLE, 1=OPEN_STILL, 2=REOPEN_MOVIE */
    uint32_t  mov_reload_t0;
    uint32_t  mov_reload_next_ms;
    int32_t   tel_rem_min;      /* BIG 6 remaining recording time in minutes (-1 = unknown) */
    uint32_t  tel_sd_last_ms;   /* statfs64 throttle (~3000ms) */
    uint8_t   lp_fav[LP_TOTAL_ITEMS]; /* 1 = Starred favorite LUT slot (persisted to SD) */
    int32_t   lp_recipes_dirty;       /* 1 = pending debounced write to A:/ABAYCINE/recipes.bin */
    uint32_t  lp_recipes_dirty_ms;    /* last tune edit timestamp (flushes after 1500ms or on close) */
    int32_t   sys_uninst_confirm;     /* 0=idle, 1=press again to confirm Uninstall Auto-Boot */

    /* ---------------- Focus Bracketing (Pure-RAM State Machine) ---------------- */
    int32_t   fb_shots_idx;     /* 0..6 -> 3, 5, 7, 10, 15, 25, 40 */
    int32_t   fb_step_idx;      /* 0..5 -> 1, 2, 4, 6, 8, 10 steps */
    int32_t   fb_dir_far;       /* 1=FAR (+), 0=NEAR (-) */
    int32_t   fb_cursor;        /* 0..3 row in Focus Bracket Studio */
    int32_t   fb_state;         /* 0=IDLE, 1=SHOOT, 2=WAIT_CAP, 3=STEPPING */
    int32_t   fb_shot_cur;      /* current shot index 0..total-1 */
    int32_t   fb_shot_total;    /* total shots */
    int32_t   fb_step_rem;      /* remaining micro-steps for current shift */
    int32_t   fb_last_rc;       /* last IssueCommandSync rc (0=OK) */
    uint32_t  fb_next_ms;       /* next action timestamp */
    uint32_t  fb_shot_t0;       /* timestamp when sircsCapture() was fired */
    uint32_t  fb_done_until_ms; /* banner display expiry */
    uint8_t   fb_released;      /* 1 after stopCapture(0) sent for current shot */
    uint8_t   fb_retries;       /* consecutive ignored-trigger retries */
    char      fb_last_file[32]; /* newest A:/DCIM/ .JPG/.ARW filename before current shot */
    char      fb_status[48];

    /* ---------------- Rear LCD 60fps (libbackup.so Backup_read hook) ---------------- */
    int32_t   rlcd60_enabled;   /* 0=Stock 30fps (in High Quality), 1=60fps */
    int32_t   rlcd60_hooked;    /* 1 if libbackup.so Backup_read hooked */
    uintptr_t rlcd60_site;
    uintptr_t rlcd60_tramp;

    /* ---------------- Standalone Silent Z8 Pro (Frame Blink + Native Shutter Sound) ---------------- */
    int32_t   frame_blink;      /* 0=OFF, 1=WHITE+SND, 2=GOLD+SND, 3=CORNER+SND, 4=BLINK ONLY */
    uint32_t  blink_until_ms;   /* non-zero while 55ms blink border is lit */
    uint32_t  blink_next_ms;    /* next rhythmic pulse timestamp during continuous burst */
    uint8_t   blink_prev_busy;  /* previous captureStatus() for rising-edge trigger */
    volatile uint8_t blink_s2_trig; /* instant 0ms trigger from KEY_S2_PRESS */
    volatile uint8_t blink_s2_held; /* 1 while physical S2 shutter is held down */
    int32_t   snd_ready;        /* 0=uninit, 1=ready, -1=unavailable */
    void     *snd_obj;          /* cached MWF::ObjSystemSound instance */
    uintptr_t snd_fn_issue;     /* MWF::ObjIf::IssueCommandAsync */
    uintptr_t snd_fn_pu_ctor;   /* MWF::ParamStd_Template<uint>::ctor */
    uintptr_t snd_fn_pu_dtor;   /* MWF::ParamStd_Template<uint>::dtor */

    /* ---------------- Variable Shutter & Elec. Shutter Pro (IMX410 SHR) ---------------- */
    int32_t   eshut_mode;       /* 0=Slider/Custom, 1..6=1/10K..1/32K (Silent 1/8000 gate) */
    int32_t   eshut_delta;      /* -2000..+2000 fine IMX410 SHR line offset (0 = STOCK) */
    int32_t   eshut_applied;    /* last delta_shr sent to /proc/cine_venc */
    int32_t   eshut_auto_scan;  /* 0=idle, 1=live Auto-Match sweep active */
    int32_t   eshut_auto_dir;   /* +1 or -1 sweep direction */
    uint32_t  eshut_auto_ms;    /* next auto-sweep step timestamp */
};

/* Global BSS state (linker places __smod_bss right after .text) */
extern uint8_t __smod_bss[] __attribute__((visibility("hidden")));
#define CINE_APP ((struct cine_app *)(void *)__smod_bss)
_Static_assert(sizeof(struct cine_app) <= 98304, "struct cine_app exceeds 98304-byte SMOD BSS budget");

/* Module APIs */
void cine_menu_init(struct cine_app *app);
void cine_menu_handle_key(struct cine_app *app, uint32_t key);
void cine_menu_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_menu_render(struct cine_app *app);
void cine_hud_render(struct cine_app *app);
void cine_big6_render(struct cine_app *app);
void cine_big6_handle_key(struct cine_app *app, uint32_t key);
void cine_big6_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_vshut_open(struct cine_app *app);
void cine_vshut_handle_key(struct cine_app *app, uint32_t key);
void cine_vshut_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_vshut_render(struct cine_app *app);

void cine_lp_init(struct cine_app *app);
void cine_lp_open(struct cine_app *app);
void cine_lp_handle_key(struct cine_app *app, uint32_t key);
void cine_lp_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_lp_render(struct cine_app *app);
void cine_lp_update_status(struct cine_app *app);
int32_t cine_lp_apply_slot(struct cine_app *app, int32_t slot);
void cine_lp_reset_active_adj(struct cine_app *app);

void cine_dbl_init(struct cine_app *app);
void cine_dbl_open(struct cine_app *app);
void cine_dbl_open_preview(struct cine_app *app);
void cine_dbl_toggle_auto(struct cine_app *app);
void cine_dbl_teardown(struct cine_app *app);
void cine_dbl_tick(struct cine_app *app);
void cine_dbl_handle_key(struct cine_app *app, uint32_t key);
void cine_dbl_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_dbl_render(struct cine_app *app);
void cine_dbl_bmp_set_visible(struct cine_app *app, int vis);

void cine_tel_init(struct cine_app *app);
void cine_tel_tick(struct cine_app *app);
void cine_tel_release_locks(struct cine_app *app);
int  cine_tel_still_busy(struct cine_app *app);
void cine_tel_trigger_shutter(struct cine_app *app);
void cine_tel_stop_shutter(struct cine_app *app);
void cine_tel_apply_ee_fps(struct cine_app *app);
int  cine_tel_in_movie_mode(struct cine_app *app);
void cine_tel_reopen_rec_view(struct cine_app *app);

void cine_fc_set_mode(struct cine_app *app, int mode);
void cine_fc_set_tint(struct cine_app *app, int tint);
void cine_fc_tick(struct cine_app *app);
void cine_fc_render_legend(const struct cine_app *app, struct ui_ctx *ui);

void cine_ana_set_mode(struct cine_app *app, int mode);
void cine_ana_tick(struct cine_app *app);

void cine_push_native_key(struct cine_app *app, uint32_t event_id);
void cine_lp_save_recipes(struct cine_app *app);
void cine_lp_load_recipes(struct cine_app *app);
void cine_settings_save(struct cine_app *app);
void cine_settings_load(struct cine_app *app);

int  cine_ogtag_install(struct cine_app *app);

void cine_fb_init(struct cine_app *app);
void cine_fb_open(struct cine_app *app);
void cine_fb_stop(struct cine_app *app);
void cine_fb_tick(struct cine_app *app);
void cine_fb_handle_key(struct cine_app *app, uint32_t key);
void cine_fb_handle_touch(struct cine_app *app, int x, int y, int pressed);
void cine_fb_render(struct cine_app *app);

int  cine_rlcd60_set(struct cine_app *app, int enable);
void cine_snd_play_shutter(struct cine_app *app);

#endif /* CINE_STATE_H */
