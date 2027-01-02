/*
 * CineA7C v5.1 — Standalone Native Electronic Shutter Sound (Nikon Z8 / Sony a1 style)
 *
 * Plays Sony's built-in crisp electronic shutter sound natively via MWF::ObjSystemSound
 * (ObjMsg 0x3410 / 0x1120, params 0x1000=2, 0x1001=1, 0x1002=0) — ZERO ShutterSound.mod
 * dependency and ZERO /dev/mem patching required!
 */
#include "cine_state.h"

#define SND_NR_OPEN   5
#define SND_NR_READ   3
#define SND_NR_CLOSE  6

static int snd_streq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static int snd_contains(const char *hay, const char *needle) {
    for (int i = 0; hay[i]; i++) {
        int j = 0;
        while (needle[j] && hay[i + j] == needle[j]) j++;
        if (!needle[j]) return 1;
    }
    return 0;
}

static uintptr_t snd_parse_hex(const char *s) {
    uintptr_t v = 0u;
    while (*s) {
        char c = *s++;
        if (c >= '0' && c <= '9')      v = (v << 4) | (uintptr_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v = (v << 4) | (uintptr_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v = (v << 4) | (uintptr_t)(c - 'A' + 10);
        else break;
    }
    return v;
}

static uintptr_t snd_find_so_base(const char *so_name) {
    long fd = cine_sc3(SND_NR_OPEN, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return 0u;
    char buf[512];
    char line[256];
    int lpos = 0;
    uintptr_t found = 0u;
    for (;;) {
        long n = cine_sc3(SND_NR_READ, fd, (long)buf, (long)sizeof(buf));
        if (n <= 0) break;
        for (long i = 0; i < n; i++) {
            char c = buf[i];
            if (c == '\n') {
                line[lpos] = '\0';
                if (snd_contains(line, so_name) && snd_contains(line, " r-xp ")) {
                    found = snd_parse_hex(line);
                    break;
                }
                lpos = 0;
            } else if (lpos < (int)sizeof(line) - 1) {
                line[lpos++] = c;
            }
        }
        if (found) break;
    }
    (void)cine_sc3(SND_NR_CLOSE, fd, 0, 0);
    return found;
}

/* Minimal ELF32 dynamic symbol lookup inside an already-mapped shared object */
static uintptr_t snd_elf_lookup(uintptr_t base, const char *sym_name) {
    if (!base) return 0u;
    const uint8_t *eh = (const uint8_t *)base;
    if (eh[0] != 0x7fu || eh[1] != 'E' || eh[2] != 'L' || eh[3] != 'F') return 0u;

    uint32_t e_phoff   = *(const uint32_t *)(eh + 28);
    uint16_t e_phentsz = *(const uint16_t *)(eh + 42);
    uint16_t e_phnum   = *(const uint16_t *)(eh + 44);
    if (!e_phoff || e_phentsz < 32u || e_phnum == 0u || e_phnum > 32u) return 0u;

    uintptr_t dyn_va = 0u;
    uintptr_t load_min = 0xffffffffu;
    for (uint16_t i = 0; i < e_phnum; i++) {
        const uint32_t *ph = (const uint32_t *)(eh + e_phoff + (uint32_t)i * e_phentsz);
        if (ph[0] == 1u /* PT_LOAD */ && ph[2] < load_min) load_min = ph[2];
        if (ph[0] == 2u /* PT_DYNAMIC */) dyn_va = ph[2];
    }
    if (!dyn_va || load_min == 0xffffffffu) return 0u;
    uintptr_t bias = base - load_min;
    const uint32_t *dyn = (const uint32_t *)(bias + dyn_va);

    uintptr_t symtab_va = 0u, strtab_va = 0u, hash_va = 0u;
    for (int i = 0; i < 128; i++) {
        uint32_t tag = dyn[i * 2];
        uint32_t val = dyn[i * 2 + 1];
        if (tag == 0u) break;
        if (tag == 4u)      hash_va   = (val >= base) ? val : (bias + val);
        else if (tag == 5u) strtab_va = (val >= base) ? val : (bias + val);
        else if (tag == 6u) symtab_va = (val >= base) ? val : (bias + val);
    }
    if (!symtab_va || !strtab_va || !hash_va) return 0u;

    uint32_t nchain = ((const uint32_t *)hash_va)[1];
    if (nchain == 0u || nchain > 65536u) return 0u;

    const char *strtab = (const char *)strtab_va;
    const uint8_t *sym = (const uint8_t *)symtab_va;
    for (uint32_t i = 0; i < nchain; i++) {
        uint32_t st_name  = *(const uint32_t *)(sym + i * 16u + 0u);
        uint32_t st_value = *(const uint32_t *)(sym + i * 16u + 4u);
        if (st_value && snd_streq(strtab + st_name, sym_name)) {
            return bias + st_value;
        }
    }
    return 0u;
}

static uintptr_t snd_resolve_any(uintptr_t b1, uintptr_t b2, const char *name) {
    uintptr_t a = snd_elf_lookup(b1, name);
    if (!a && b2) a = snd_elf_lookup(b2, name);
    return a;
}

static int snd_ensure_ready(struct cine_app *app) {
    if (app->snd_ready > 0) return 1;
    if (app->snd_ready < 0) return 0;

    uintptr_t b_uipc = snd_find_so_base("libosal_uipc.so");
    uintptr_t b_obj  = snd_find_so_base("libObj.so");
    if (!b_uipc && !b_obj) {
        app->snd_ready = -1;
        return 0;
    }

    uintptr_t fn_get_inst = snd_resolve_any(b_uipc, b_obj, "_ZN3MWF5ObjIf11GetInstanceEPKciPPv");
    uintptr_t fn_issue    = snd_resolve_any(b_uipc, b_obj, "_ZN3MWF5ObjIf17IssueCommandAsyncEPvPNS_6ObjMsgE");
    uintptr_t fn_pu_ctor  = snd_resolve_any(b_uipc, b_obj, "_ZN3MWF17ParamStd_TemplateIjLNS_5Param4TypeE8EEC1Ej");
    uintptr_t fn_pu_dtor  = snd_resolve_any(b_uipc, b_obj, "_ZN3MWF17ParamStd_TemplateIjLNS_5Param4TypeE8EED1Ev");
    if (!fn_get_inst || !fn_issue || !fn_pu_ctor || !fn_pu_dtor) {
        app->snd_ready = -1;
        return 0;
    }

    typedef int (*get_inst_fn)(const char *, int, void **);
    void *obj = (void *)0;
    int rc = ((get_inst_fn)fn_get_inst)("ObjSystemSound", 0, &obj);
    if (rc != 0 || !obj) {
        /* ObjSystemSound may not be registered yet; retry later */
        return 0;
    }

    app->snd_obj        = obj;
    app->snd_fn_issue   = fn_issue;
    app->snd_fn_pu_ctor = fn_pu_ctor;
    app->snd_fn_pu_dtor = fn_pu_dtor;
    app->snd_ready      = 1;
    return 1;
}

void cine_snd_play_shutter(struct cine_app *app) {
    if (!snd_ensure_ready(app)) return;

    typedef void (*msg_ctor_fn)(void *, uint32_t, uint32_t);
    typedef void (*msg_dtor_fn)(void *);
    typedef void (*msg_add_fn)(void *, uint32_t, const void *);
    typedef void (*pu_ctor_fn)(void *, uint32_t);
    typedef void (*pu_dtor_fn)(void *);
    typedef int  (*issue_fn)(void *, void *);

    uint32_t msg[32];
    uint32_t p0[16];
    uint32_t p1[16];
    uint32_t p2[16];
    cine_memset(msg, 0, sizeof(msg));
    cine_memset(p0,  0, sizeof(p0));
    cine_memset(p1,  0, sizeof(p1));
    cine_memset(p2,  0, sizeof(p2));

    ((msg_ctor_fn)FN_OBJMSG_CTOR)(msg, 0x3410u, 0x1120u);
    ((pu_ctor_fn)app->snd_fn_pu_ctor)(p0, 2u);
    ((pu_ctor_fn)app->snd_fn_pu_ctor)(p1, 1u);
    ((pu_ctor_fn)app->snd_fn_pu_ctor)(p2, 0u);

    ((msg_add_fn)FN_OBJMSG_ADDPARAM)(msg, 0x1000u, p0);
    ((msg_add_fn)FN_OBJMSG_ADDPARAM)(msg, 0x1001u, p1);
    ((msg_add_fn)FN_OBJMSG_ADDPARAM)(msg, 0x1002u, p2);

    (void)((issue_fn)app->snd_fn_issue)(app->snd_obj, msg);

    ((pu_dtor_fn)app->snd_fn_pu_dtor)(p2);
    ((pu_dtor_fn)app->snd_fn_pu_dtor)(p1);
    ((pu_dtor_fn)app->snd_fn_pu_dtor)(p0);
    ((msg_dtor_fn)FN_OBJMSG_DTOR)(msg);
}
