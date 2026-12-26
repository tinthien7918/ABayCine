/*
 * CineA7C v4.7 — Rear LCD 60fps Mod (Pure-RAM libbackup.so Backup_read Hook)
 *
 * When Menu -> Setup -> Display Quality is set to High, Sony throttles Rear LCD Live-View
 * (BK4 0x01071489) to 29.97 fps (0x02) even though the panel runs at 59.94 Hz.
 * This hook overrides ONLY id == 0x01071489 in RAM to 0x01 (59.94 fps) without ever
 * touching /setting/Backup.bin, then triggers setCameraDispResolutionEEFrameRateNoAdapter(1).
 *
 * Credits: Hardware audit & mechanism from AlphaPrism-dev/prism-research (E0740, MIT).
 */
#include "cine_state.h"

#define RL_NR_READ        3
#define RL_NR_OPEN        5
#define RL_NR_CLOSE       6
#define RL_NR_MPROTECT    125
#define RL_NR_MMAP2       192
#define RL_NR_CACHEFLUSH  0xf0002

#define RL_PROT_RX        5
#define RL_PROT_RWX       7
#define RL_MAP_PRIV_ANON  0x22

#define RL_BKID_LCD_HIGH_FPS 0x01071489

typedef int (*rl_bkup_read_fn)(int id, void *buf);

static inline long rl_sc6(long n, long a, long b, long c, long d, long e, long f) {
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

static uint32_t rl_parse_hex(const char *s, int len) {
    uint32_t v = 0;
    for (int i = 0; i < len; i++) {
        char c = s[i];
        uint32_t d;
        if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (uint32_t)(c - 'A' + 10);
        else return 0;
        v = (v << 4) | d;
    }
    return v;
}

static int rl_find_libbackup(uintptr_t *out_lo, uintptr_t *out_hi) {
    static const char kName[] = "/libbackup.so";
    const int nlen = 13;
    int fd = (int)cine_sc3(RL_NR_OPEN, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return 0;

    char buf[512], line[256];
    int ll = 0, found = 0;
    for (;;) {
        int r = (int)cine_sc3(RL_NR_READ, fd, (long)buf, sizeof(buf));
        if (r <= 0) break;
        for (int i = 0; i < r; i++) {
            char c = buf[i];
            if (c != '\n') {
                if (ll < (int)sizeof(line) - 1) line[ll++] = c;
                continue;
            }
            line[ll] = '\0';
            if (ll >= nlen) {
                int match = 1;
                for (int k = 0; k < nlen; k++) {
                    if (line[ll - nlen + k] != kName[k]) { match = 0; break; }
                }
                if (match) {
                    int dash = 0;
                    while (dash < ll && line[dash] != '-') dash++;
                    int sp = dash + 1;
                    while (sp < ll && line[sp] != ' ') sp++;
                    if (dash == 8 && sp == 17 && sp + 4 < ll &&
                        line[sp + 1] == 'r' && line[sp + 3] == 'x') {
                        *out_lo = (uintptr_t)rl_parse_hex(line, 8);
                        *out_hi = (uintptr_t)rl_parse_hex(line + 9, 8);
                        if (*out_lo && *out_hi > *out_lo) { found = 1; break; }
                    }
                }
            }
            ll = 0;
        }
        if (found) break;
    }
    (void)cine_sc3(RL_NR_CLOSE, fd, 0, 0);
    return found;
}

static int rl_backup_read_hook(int id, void *buf) {
    struct cine_app *app = CINE_APP;
    rl_bkup_read_fn orig = (rl_bkup_read_fn)(app->rlcd60_tramp | 1u);
    if (!orig) return -1;
    int rc = orig(id, buf);
    if (rc == 0 && buf && id == RL_BKID_LCD_HIGH_FPS && app->rlcd60_enabled) {
        *(volatile uint8_t *)buf = 0x01u; /* 59.94 fps (NTSC) / 50.00 fps (PAL) */
    }
    return rc;
}

static int rl_install_hook(struct cine_app *app) {
    if (app->rlcd60_hooked) return 1;

    uintptr_t lo = 0, hi = 0;
    if (!rl_find_libbackup(&lo, &hi)) return 0;

    /* Exact 14-byte Thumb-2 Backup_read prologue (verified across Sony BIONZ X bodies):
     * push {r7, lr}; sub sp, #16; add r7, sp, #8; add.w r3, r7, #8; mov.w r2, #-1 */
    static const uint8_t kSig[14] = {
        0x80u, 0xb5u, 0x84u, 0xb0u, 0x02u, 0xafu,
        0x07u, 0xf1u, 0x08u, 0x03u, 0x4fu, 0xf0u, 0xffu, 0x32u
    };

    uintptr_t site = 0;
    for (uintptr_t p = lo; p + 14u <= hi; p += 2u) {
        const uint8_t *b = (const uint8_t *)p;
        int ok = 1;
        for (int k = 0; k < 14; k++) {
            if (b[k] != kSig[k]) { ok = 0; break; }
        }
        if (ok) { site = p; break; }
    }
    if (!site) return 0;

    /* Allocate 4KB RWX trampoline: replay first 10 bytes + nop + ldr pc,[pc,#0] + (site+10)|1 */
    long tva = rl_sc6(RL_NR_MMAP2, 0, 4096, RL_PROT_RWX, RL_MAP_PRIV_ANON, -1, 0);
    if ((unsigned long)tva >= 0xfffff000UL || tva == 0) return 0;

    uint8_t *tr = (uint8_t *)(uintptr_t)tva;
    const uint8_t *src = (const uint8_t *)site;
    for (int i = 0; i < 10; i++) tr[i] = src[i];
    tr[10] = 0x00u; tr[11] = 0xbfu; /* nop (align PC to 12) */
    tr[12] = 0xdfu; tr[13] = 0xf8u; tr[14] = 0x00u; tr[15] = 0xf0u; /* ldr.w pc, [pc, #0] */
    uint32_t ret_va = (uint32_t)(site + 10u) | 1u;
    tr[16] = (uint8_t)(ret_va & 0xffu);
    tr[17] = (uint8_t)((ret_va >> 8) & 0xffu);
    tr[18] = (uint8_t)((ret_va >> 16) & 0xffu);
    tr[19] = (uint8_t)((ret_va >> 24) & 0xffu);
    (void)cine_sc3(RL_NR_CACHEFLUSH, (long)tva, (long)(tva + 32), 0);

    app->rlcd60_tramp = (uintptr_t)tva;
    app->rlcd60_site  = site;

    /* Patch Backup_read entry with absolute jump to rl_backup_read_hook */
    uintptr_t page = site & ~(uintptr_t)0xfffu;
    if (cine_sc3(RL_NR_MPROTECT, (long)page, 4096, RL_PROT_RWX) != 0) return 0;

    uint8_t *dst = (uint8_t *)site;
    uint32_t hook_va = ((uint32_t)(uintptr_t)&rl_backup_read_hook) | 1u;
    if ((site & 2u) == 0u) {
        dst[0] = 0xdfu; dst[1] = 0xf8u; dst[2] = 0x00u; dst[3] = 0xf0u;
        dst[4] = (uint8_t)(hook_va & 0xffu);
        dst[5] = (uint8_t)((hook_va >> 8) & 0xffu);
        dst[6] = (uint8_t)((hook_va >> 16) & 0xffu);
        dst[7] = (uint8_t)((hook_va >> 24) & 0xffu);
        dst[8] = 0x00u; dst[9] = 0xbfu; /* nop */
    } else {
        dst[0] = 0x00u; dst[1] = 0xbfu; /* nop (align PC to site+2) */
        dst[2] = 0xdfu; dst[3] = 0xf8u; dst[4] = 0x00u; dst[5] = 0xf0u;
        dst[6] = (uint8_t)(hook_va & 0xffu);
        dst[7] = (uint8_t)((hook_va >> 8) & 0xffu);
        dst[8] = (uint8_t)((hook_va >> 16) & 0xffu);
        dst[9] = (uint8_t)((hook_va >> 24) & 0xffu);
    }
    (void)cine_sc3(RL_NR_CACHEFLUSH, (long)site, (long)(site + 16), 0);
    (void)cine_sc3(RL_NR_MPROTECT, (long)page, 4096, RL_PROT_RX);

    app->rlcd60_hooked = 1;
    return 1;
}

int cine_rlcd60_set(struct cine_app *app, int enable) {
    if (enable) {
        if (!rl_install_hook(app)) {
            app->rlcd60_enabled = 0;
            return 0;
        }
        app->rlcd60_enabled = 1;
    } else {
        app->rlcd60_enabled = 0;
    }
    /* Apply immediately on Rear LCD Live View without needing EVF switch */
    cine_tel_apply_ee_fps(app);
    return 1;
}
