/*
 * cine_venc_fw203.ko — Clean Pure-RAM VENC Bitrate & Pro 4:2:2 (4K + HD) Control Module
 * Target: Sony ILCE-7C FW 2.03 (Linux 3.0.27_nl-rt106+ SMP preempt mod_unload ARMv7)
 *
 * Interface: /proc/cine_venc (write-only 2-char commands, 0666):
 *   "B0".."B2" = Bitrate (proper HRD c1/c2 exponent scaling, mantissas kept stock):
 *                B0 = Stock (4K 100M | HD 24-60p 50M  | HD 120p 100M)
 *                B1 = High  (4K 150M | HD 24-60p 100M | HD 120p 150M)
 *                B2 = Max   (4K 200M | HD 24-60p 194M | HD 120p 200M)
 *   "C0".."C2" = Chroma 4:2:2 (Profile 122 High 4:2:2, 10-bit coded yuv422p10le):
 *                C0 = Stock 8-bit 4:2:0 (Profile 100 High)
 *                C1 = 1080p 4:2:2 (HD 24/25/30/50/60p 50M + HD 100/120p 100M)
 *                C2 = 4K + HD 4:2:2 (4K 24/25/30p 100M + all HD 50M/100M)
 *
 * Credits: HRD c1/c2 scaling & 04/06 chroma descriptor verified from abetllacer/a7iii-mods-private
 *          (Pro 422 Advanced, GPL-3.0) and AlphaPrism-dev/prism-research (MIT).
 *
 * Safety:
 *   - 0 bytes written to Flash (pure RAM only; power cycle restores 100% stock)
 *   - Verifies av-cam.bin "ORIL" magic at 0x635c6004 and stock 3840x2160 signatures at load
 */
#include <stdint.h>
#include "og_a7c_r726.h"

typedef unsigned long (*kallsyms_fn)(const char *name);
typedef void *(*proc_create_data_fn)(const char *name, unsigned short mode,
                                     void *parent, const void *fops, void *data);
typedef unsigned long (*copy_from_user_fn)(void *to, const void *from, unsigned long n);
typedef int (*printk_fn)(const char *fmt, ...);

extern unsigned long kallsyms_lookup_name(const char *name);
extern int printk(const char *fmt, ...);

/* Verified Sony ILCE-7C FW 2.03 av-cam.bin RAM addresses (base 0x635c6000) */
#define AVCAM_MAGIC_ADDR    0x635c6004u
#define AVCAM_MAGIC_ORIL    0x4c49524fu  /* "ORIL" */

/* 3 XAVC S 4K 100M VENC entries (30p, 24p, 25p), stride 0x64 + matching Table A */
static const uint32_t kVenc4k100m[3] = {
    0x63ea59acu, /* VENC[0]: 4K 30p 100M */
    0x63ea5a10u, /* VENC[1]: 4K 24p 100M */
    0x63ea5b3cu  /* VENC[4]: 4K 25p 100M */
};
static const uint32_t kTableA4k100m[3] = {
    0x63eaa344u, /* TabA[0]: 4K 30p 100M */
    0x63eaa36cu, /* TabA[1]: 4K 24p 100M */
    0x63eaa3e4u  /* TabA[4]: 4K 25p 100M */
};

/* 5 XAVC S HD 50M VENC entries (60p/50p/30p/24p/25p) + matching Table A */
static const uint32_t kVencFhd50[5] = {
    0x63ea5d94u, /* VENC[10]: 1080p 60p 50M (L4.2) */
    0x63ea5df8u, /* VENC[11]: 1080p 50p 50M (L4.2) */
    0x63ea5e5cu, /* VENC[12]: 1080p 30p 50M (L4.1) */
    0x63ea5ec0u, /* VENC[13]: 1080p 24p 50M (L4.1) */
    0x63ea5f24u  /* VENC[14]: 1080p 25p 50M (L4.1) */
};
static const uint32_t kTableAFhd50[5] = {
    0x63eaa4d4u, /* TabA[10] */
    0x63eaa4fcu, /* TabA[11] */
    0x63eaa524u, /* TabA[12] */
    0x63eaa54cu, /* TabA[13] */
    0x63eaa574u  /* TabA[14] */
};

/* 2 XAVC S HD 120p/100p 100M VENC entries + matching Table A */
static const uint32_t kVencFhd120[2] = {
    0x63ea5c04u, /* VENC[6]: 1080p 119.88p 100M */
    0x63ea5c68u  /* VENC[7]: 1080p 100p    100M */
};
static const uint32_t kTableAFhd120[2] = {
    0x63eaa434u, /* TabA[6] */
    0x63eaa45cu  /* TabA[7] */
};

#define VENC_OFF_WH         0x00u /* (h << 16) | w */
#define VENC_OFF_M          0x18u /* uint16_t M (B-frame distance; 1 = no B-frames) */
#define VENC_OFF_N          0x1au /* uint16_t N (GOP length; 1 = All-Intra) */
#define VENC_OFF_IDR        0x1cu /* uint16_t IDR interval */
#define VENC_OFF_PLC        0x20u /* [0]=01, [1]=profile, [2]=level, [3]=chroma_idc */
#define VENC_OFF_FLG        0x24u /* [0]=bitdepth_flag, [1..2]=chroma_desc, [3]=00 */
#define VENC_OFF_BR         0x34u /* TarBitRate: bitrate / 64 */
#define VENC_OFF_C1         0x38u /* HRD BitRate shift: 06=50M, 07=100M, 08=200M, 09=400M */
#define VENC_OFF_C2         0x40u /* HRD CPB shift:     04=52M, 05=104M, 06=208M, 07=416M */

#define VENC_WH_4K          0x08700f00u /* 3840x2160 */

/* Camera-verified HRD rate tuples (br, c1, c2) */
#define VENC_BR_50M         0x000bebc1u /*  50.0 Mbps (Stock HD 50M) */
#define VENC_BR_100M        0x00172068u /*  97.0 Mbps (Stock 4K/120p 100M) */
#define VENC_BR_150M        0x0023c346u /* 150.0 Mbps */
#define VENC_BR_194M        0x002e40d1u /* 194.0 Mbps (HD 24-60p) */
#define VENC_BR_200M        0x002faf08u /* 200.0 Mbps (4K & HD 120p) */
#define VENC_BR_300M        0x0047868bu /* 300.0 Mbps (4K V90 XAVC S-I) */

static copy_from_user_fn g_copy_from_user = 0;
static uint32_t g_t14_rt_ntsc = 0;
static int g_t14_derived_patched = 0;

static inline void clean_dcache_addr(uint32_t addr) {
    uint32_t line = addr & ~31u;
    __asm__ volatile(
        "mcr p15, 0, %0, c7, c10, 1\n\t"
        "dsb\n\t"
        : : "r"(line) : "memory"
    );
}

static inline void write_u8_clean(uint32_t addr, uint8_t val) {
    *(volatile uint8_t *)addr = val;
    clean_dcache_addr(addr);
}

static inline void write_u16_clean(uint32_t addr, uint16_t val) {
    *(volatile uint16_t *)addr = val;
    clean_dcache_addr(addr);
}

static inline void write_u32_clean(uint32_t addr, uint32_t val) {
    *(volatile uint32_t *)addr = val;
    clean_dcache_addr(addr);
}

static int verify_avcam_boot(void) {
    if (*(volatile uint32_t *)AVCAM_MAGIC_ADDR != AVCAM_MAGIC_ORIL) return 0;
    for (int i = 0; i < 3; i++) {
        if (*(volatile uint32_t *)(kVenc4k100m[i] + VENC_OFF_WH) != VENC_WH_4K) return 0;
    }
    return 1;
}

static int verify_avcam_live(void) {
    return (*(volatile uint32_t *)AVCAM_MAGIC_ADDR == AVCAM_MAGIC_ORIL);
}

static void write_venc_hrd(uint32_t base, uint32_t raw_br, uint8_t c1, uint8_t c2) {
    write_u32_clean(base + VENC_OFF_BR, raw_br);
    write_u8_clean(base + VENC_OFF_C1, c1);
    write_u8_clean(base + VENC_OFF_C2, c2);
}

static void apply_bitrate(int mode) {
    if (!verify_avcam_live()) return;
    if (mode == 1) {
        /* High: 4K 150M | HD 24-60p 100M | HD 120p 150M */
        for (int i = 0; i < 3; i++) write_venc_hrd(kVenc4k100m[i], VENC_BR_150M, 0x08u, 0x06u);
        for (int i = 0; i < 5; i++) write_venc_hrd(kVencFhd50[i],  VENC_BR_100M, 0x07u, 0x05u);
        for (int i = 0; i < 2; i++) write_venc_hrd(kVencFhd120[i], VENC_BR_150M, 0x08u, 0x06u);
    } else if (mode == 2) {
        /* Max: 4K 200M (c1=09/c2=07 -> 400M HRD cap, 416 Mbit CPB headroom against high-detail spikes)
         *      HD 24-60p 194M | HD 120p 200M */
        for (int i = 0; i < 3; i++) write_venc_hrd(kVenc4k100m[i], VENC_BR_200M, 0x09u, 0x07u);
        for (int i = 0; i < 5; i++) write_venc_hrd(kVencFhd50[i],  VENC_BR_194M, 0x08u, 0x06u);
        for (int i = 0; i < 2; i++) write_venc_hrd(kVencFhd120[i], VENC_BR_200M, 0x08u, 0x06u);
    } else if (mode == 3) {
        /* V90 Ultra: 4K 300M (XAVC S-I V90) | HD 24-60p 194M | HD 120p 200M */
        for (int i = 0; i < 3; i++) write_venc_hrd(kVenc4k100m[i], VENC_BR_300M, 0x09u, 0x07u);
        for (int i = 0; i < 5; i++) write_venc_hrd(kVencFhd50[i],  VENC_BR_194M, 0x08u, 0x06u);
        for (int i = 0; i < 2; i++) write_venc_hrd(kVencFhd120[i], VENC_BR_200M, 0x08u, 0x06u);
    } else {
        /* Stock: 4K 100M | HD 24-60p 50M | HD 120p 100M */
        for (int i = 0; i < 3; i++) write_venc_hrd(kVenc4k100m[i], VENC_BR_100M, 0x07u, 0x05u);
        for (int i = 0; i < 5; i++) write_venc_hrd(kVencFhd50[i],  VENC_BR_50M,  0x06u, 0x04u);
        for (int i = 0; i < 2; i++) write_venc_hrd(kVencFhd120[i], VENC_BR_100M, 0x07u, 0x05u);
    }
}

/* Switch XAVC S presets between Stock 4:2:0 and High 4:2:2 10-bit coded (Profile 122).
 * mode 0 = OFF (all Stock 4:2:0)
 * mode 1 = 1080p 4:2:2 (HD 24/25/30/50/60p 50M + HD 100/120p 100M)
 * mode 2 = 4K + HD 4:2:2 (4K 24/25/30p 100M + all HD 50M/100M)
 */
static void apply_chroma_422(int mode) {
    if (!verify_avcam_live()) return;
    int en_hd = (mode >= 1);
    int en_4k = (mode >= 2);

    /* 4K 30p/24p/25p 100M (L5.1 = 0x33) */
    for (int i = 0; i < 3; i++) {
        if (en_4k) {
            write_u32_clean(kVenc4k100m[i] + VENC_OFF_PLC, 0x02337a01u); /* 01 7a 33 02 */
            write_u32_clean(kVenc4k100m[i] + VENC_OFF_FLG, 0x00060401u); /* 01 04 06 00 */
            write_u32_clean(kTableA4k100m[i] + 0x04u,      0x03010201u); /* 01 02 01 03 */
            write_u32_clean(kTableA4k100m[i] + 0x08u,      0x01000604u); /* 04 06 00 01 */
        } else {
            write_u32_clean(kVenc4k100m[i] + VENC_OFF_PLC, 0x01336401u); /* 01 64 33 01 */
            write_u32_clean(kVenc4k100m[i] + VENC_OFF_FLG, 0x00070500u); /* 00 05 07 00 */
            write_u32_clean(kTableA4k100m[i] + 0x04u,      0x03010100u); /* 00 01 01 03 */
            write_u32_clean(kTableA4k100m[i] + 0x08u,      0x01000705u); /* 05 07 00 01 */
        }
    }

    /* HD 60p/50p/30p/24p/25p 50M */
    for (int i = 0; i < 5; i++) {
        uint32_t lvl = (i < 2) ? 0x2au : 0x29u; /* L4.2 for 60p/50p, L4.1 for 30p/24p/25p */
        if (en_hd) {
            write_u32_clean(kVencFhd50[i] + VENC_OFF_PLC, (0x02u << 24) | (lvl << 16) | (0x7au << 8) | 0x01u);
            write_u32_clean(kVencFhd50[i] + VENC_OFF_FLG, 0x00060401u); /* 01 04 06 00 */
            write_u32_clean(kTableAFhd50[i] + 0x04u,      0x03010201u); /* 01 02 01 03 */
            write_u32_clean(kTableAFhd50[i] + 0x08u,      0x01000604u); /* 04 06 00 01 */
        } else {
            write_u32_clean(kVencFhd50[i] + VENC_OFF_PLC, (0x01u << 24) | (lvl << 16) | (0x64u << 8) | 0x01u);
            write_u32_clean(kVencFhd50[i] + VENC_OFF_FLG, 0x00070500u); /* 00 05 07 00 */
            write_u32_clean(kTableAFhd50[i] + 0x04u,      0x03010100u); /* 00 01 01 03 */
            write_u32_clean(kTableAFhd50[i] + 0x08u,      0x01000705u); /* 05 07 00 01 */
        }
    }

    /* HD 120p/100p 100M (L5.1 = 0x33) */
    for (int i = 0; i < 2; i++) {
        if (en_hd) {
            write_u32_clean(kVencFhd120[i] + VENC_OFF_PLC, 0x02337a01u); /* 01 7a 33 02 */
            write_u32_clean(kVencFhd120[i] + VENC_OFF_FLG, 0x00060001u); /* 01 00 06 00 */
            write_u32_clean(kTableAFhd120[i] + 0x04u,      0x02010201u); /* 01 02 01 02 */
            write_u32_clean(kTableAFhd120[i] + 0x08u,      0x01000600u); /* 00 06 00 01 */
        } else {
            write_u32_clean(kVencFhd120[i] + VENC_OFF_PLC, 0x01336401u); /* 01 64 33 01 */
            write_u32_clean(kVencFhd120[i] + VENC_OFF_FLG, 0x00070100u); /* 00 01 07 00 */
            write_u32_clean(kTableAFhd120[i] + 0x04u,      0x02010100u); /* 00 01 01 02 */
            write_u32_clean(kTableAFhd120[i] + 0x08u,      0x01000701u); /* 01 07 00 01 */
        }
    }
}

static uint32_t find_t14_rt_ntsc(void) {
    if (g_t14_rt_ntsc) return g_t14_rt_ntsc;
    for (uint32_t a = 0x64180080u; a < 0x642e0000u; a += 4u) {
        if (*(volatile uint32_t *)a == 0x00000344u &&
            *(volatile uint32_t *)(a + 4u) == 0x000006b6u &&
            *(volatile uint32_t *)(a + 8u) == 0x00000000u &&
            *(volatile uint32_t *)(a + 12u) == 0x00000514u &&
            *(volatile uint32_t *)(a - 0x78u) == 0x000001c7u) {
            g_t14_rt_ntsc = a;
            return a;
        }
    }
    return 0;
}

static uint32_t read_og_unit(const og_unit_t *u) {
    if (u->width == 1u) return (uint32_t)(*(volatile uint8_t *)u->va);
    if (u->width == 2u) return (uint32_t)(*(volatile uint16_t *)u->va);
    return *(volatile uint32_t *)u->va;
}

static void write_og_unit(const og_unit_t *u, uint32_t val) {
    if (u->width == 1u) write_u8_clean(u->va, (uint8_t)val);
    else if (u->width == 2u) write_u16_clean(u->va, (uint16_t)val);
    else write_u32_clean(u->va, val);
}

/* Open Gate 3:2 (R726, 4K 24p NTSC): 100% fail-closed byte-verified apply/restore */
static void apply_opengate_r726(int enable) {
    if (!verify_avcam_live()) return;
    /* 1. Verify EVERY unit holds either stock or target before writing anything */
    for (uint32_t i = 0; i < OG_R726_N_UNITS; i++) {
        uint32_t cur = read_og_unit(&kOgR726Units[i]);
        if (cur != kOgR726Units[i].stock && cur != kOgR726Units[i].target) {
            printk("cine_venc: OG verify mismatch @ %x (got %x)\n", kOgR726Units[i].va, cur);
            return;
        }
    }

    if (enable) {
        uint32_t t14 = find_t14_rt_ntsc();
        for (uint32_t i = 0; i < OG_R726_N_UNITS; i++) {
            write_og_unit(&kOgR726Units[i], kOgR726Units[i].target);
        }
        if (t14) {
            write_u32_clean(t14,      0x000002d6u);
            write_u32_clean(t14 + 4u, 0x000007eeu);
            if (*(volatile uint8_t *)(t14 + 0xde4u) == 0x26u) {
                write_u8_clean(t14 + 0xde4u, 0x21u);
                g_t14_derived_patched = 1;
            }
        }
        printk("cine_venc: OpenGate R726 ON (218u, t14=%x, der=%d)\n", t14, g_t14_derived_patched);
    } else {
        if (g_t14_rt_ntsc) {
            if (g_t14_derived_patched && *(volatile uint8_t *)(g_t14_rt_ntsc + 0xde4u) == 0x21u) {
                write_u8_clean(g_t14_rt_ntsc + 0xde4u, 0x26u);
            }
            g_t14_derived_patched = 0;
            write_u32_clean(g_t14_rt_ntsc,      0x00000344u);
            write_u32_clean(g_t14_rt_ntsc + 4u, 0x000006b6u);
        }
        for (int i = (int)OG_R726_N_UNITS - 1; i >= 0; i--) {
            write_og_unit(&kOgR726Units[i], kOgR726Units[i].stock);
        }
        printk("cine_venc: OpenGate R726 OFF\n");
    }
}

/* Live Data-RAM verified on Sony ILCE-7C FW 2.03:
 *   0x643ec99c (5 B): CAMNRMOV OnOff[0..4] (01 01 01 01 01 -> 00 00 00 00 00)
 *   0x643ec9b8 (8 B): Movie NR ISO knot table #1 (768, 1536, 2048, 2560 = 0x06000300, 0x0a000800)
 *   0x643ec9c8 (8 B): Movie NR ISO knot table #2 (768, 1536, 2048, 2560 = 0x06000300, 0x0a000800)
 */
#define NR_CAMNRMOV_ONOFF   0x643ec99cu
#define NR_KNOT1_VA         0x643ec9b8u
#define NR_KNOT2_VA         0x643ec9c8u

static void apply_movie_nr_off(int disable) {
    if (!verify_avcam_live()) return;
    /* Fail-closed signature verify on both Movie NR ISO knot tables */
    if (*(volatile uint32_t *)(NR_KNOT1_VA + 0u) != 0x06000300u ||
        *(volatile uint32_t *)(NR_KNOT1_VA + 4u) != 0x0a000800u ||
        *(volatile uint32_t *)(NR_KNOT2_VA + 0u) != 0x06000300u ||
        *(volatile uint32_t *)(NR_KNOT2_VA + 4u) != 0x0a000800u) {
        printk("cine_venc: Movie NR knot signature mismatch, abort\n");
        return;
    }
    uint8_t val = disable ? 0x00u : 0x01u;
    for (uint32_t i = 0; i < 5u; i++) {
        write_u8_clean(NR_CAMNRMOV_ONOFF + i, val);
    }
    printk("cine_venc: Movie NR %s\n", disable ? "OFF (CAMNRMOV bypassed)" : "STOCK");
}

/* Hardware Rear LCD Anamorphic Desqueeze (1.33x / 1.5x / 1.6x) via VPH bar choosers
 * Verified A7C FW 2.03 av-cam.bin (Rear LCD 640x480 ONLY; 0% EVF/HDMI/MP4 impact):
 *   1) 16:9 chooser @ 0x63a8fd84:
 *      0x63a8fd92..95 (Centered):    stock 8a43 08db (480>>3 = 60/60 -> 360px) -> movs r3, #bar; nop
 *      0x63a8fd9a..9d (Top-aligned): stock 8a43 089b (480>>2 =  0/120 -> 360px) -> movs r3, #2*bar; nop
 *   2) 3:2 chooser @ 0x63a8fdb8 (used when Open Gate 3:2 is ON!):
 *      0x63a8fdcc..d2 (Centered):    stock 8a40 2112 f74e f7ea (480/18 = 26/26 -> 428px) -> movs r0, #bar; nop*3
 *      0x63a8fdf2..f8 (Top-aligned): stock 8a40 2112 f74e f7d7 (480/18 = 26, then lsls r0,#1 -> 0/52) -> movs r0, #bar; nop*3
 */
#define VPH_LCD169_CHK0  0x63a8fd90u /* 0xd10e: bne 0x63a8fdb0 */
#define VPH_LCD169_CEN0  0x63a8fd92u /* stock 0x8a43 */
#define VPH_LCD169_CEN1  0x63a8fd94u /* stock 0x08db */
#define VPH_LCD169_CHK1  0x63a8fd96u /* 0x810b: strh r3, [r1, #8] */
#define VPH_LCD169_TOP0  0x63a8fd9au /* stock 0x8a43 */
#define VPH_LCD169_TOP1  0x63a8fd9cu /* stock 0x089b */
#define VPH_LCD169_CHK2  0x63a8fd9eu /* 0x814b: strh r3, [r1, #10] */

#define VPH_LCD32_CHK0   0x63a8fdc8u /* 0x2b01: cmp r3, #1 */
#define VPH_LCD32_CEN0   0x63a8fdccu /* stock 0x8a40 0x2112 0xf74e 0xf7ea */
#define VPH_LCD32_CHK1   0x63a8fdd8u /* 0x8120: strh r0, [r4, #8] */
#define VPH_LCD32_TOP0   0x63a8fdf2u /* stock 0x8a40 0x2112 0xf74e 0xf7d7 */
#define VPH_LCD32_CHK2   0x63a8fdfcu /* 0x0040: lsls r0, r0, #1 */
#define VPH_LCD32_CHK3   0x63a8fdfeu /* 0x8160: strh r0, [r4, #10] */

static void apply_anamorphic_desq(int mode) {
    if (!verify_avcam_live()) return;
    if (*(volatile uint16_t *)VPH_LCD169_CHK0 != 0xd10eu ||
        *(volatile uint16_t *)VPH_LCD169_CHK1 != 0x810bu ||
        *(volatile uint16_t *)VPH_LCD169_CHK2 != 0x814bu) {
        printk("cine_venc: VPH LCD 16:9 signature mismatch, abort\n");
        return;
    }
    uint16_t c0 = 0x8a43u, c1 = 0x08dbu;
    uint16_t t0 = 0x8a43u, t1 = 0x089bu;
    uint16_t og_bar = 0u;
    if (mode == 1) {        /* 1.33x: 16:9 -> 105/105 (270px); 3:2 -> 79/79 (322px, 1.99:1) */
        c0 = 0x2369u; c1 = 0xbf00u;
        t0 = 0x23d2u; t1 = 0xbf00u;
        og_bar = 79u;
    } else if (mode == 2) { /* 1.50x: 16:9 -> 120/120 (240px); 3:2 -> 97/97 (286px, 2.24:1) */
        c0 = 0x2378u; c1 = 0xbf00u;
        t0 = 0x23f0u; t1 = 0xbf00u;
        og_bar = 97u;
    } else if (mode == 3) { /* 1.60x: 16:9 -> 128/128 (224px); 3:2 -> 106/106 (268px, 2.39:1) */
        c0 = 0x2380u; c1 = 0xbf00u;
        t0 = 0x23ffu; t1 = 0xbf00u;
        og_bar = 106u;
    }
    write_u16_clean(VPH_LCD169_CEN0, c0);
    write_u16_clean(VPH_LCD169_CEN1, c1);
    write_u16_clean(VPH_LCD169_TOP0, t0);
    write_u16_clean(VPH_LCD169_TOP1, t1);

    /* Also patch 3:2 rear-LCD bar chooser so Desqueeze works seamlessly with Open Gate 3:2! */
    if (*(volatile uint16_t *)VPH_LCD32_CHK0 == 0x2b01u &&
        *(volatile uint16_t *)VPH_LCD32_CHK1 == 0x8120u &&
        *(volatile uint16_t *)VPH_LCD32_CHK2 == 0x0040u &&
        *(volatile uint16_t *)VPH_LCD32_CHK3 == 0x8160u) {
        if (og_bar > 0u) {
            uint16_t mov_r0 = (uint16_t)(0x2000u | (og_bar & 0xffu));
            write_u16_clean(VPH_LCD32_CEN0 + 0u, mov_r0);
            write_u16_clean(VPH_LCD32_CEN0 + 2u, 0xbf00u);
            write_u16_clean(VPH_LCD32_CEN0 + 4u, 0xbf00u);
            write_u16_clean(VPH_LCD32_CEN0 + 6u, 0xbf00u);
            write_u16_clean(VPH_LCD32_TOP0 + 0u, mov_r0);
            write_u16_clean(VPH_LCD32_TOP0 + 2u, 0xbf00u);
            write_u16_clean(VPH_LCD32_TOP0 + 4u, 0xbf00u);
            write_u16_clean(VPH_LCD32_TOP0 + 6u, 0xbf00u);
        } else {
            write_u16_clean(VPH_LCD32_CEN0 + 0u, 0x8a40u);
            write_u16_clean(VPH_LCD32_CEN0 + 2u, 0x2112u);
            write_u16_clean(VPH_LCD32_CEN0 + 4u, 0xf74eu);
            write_u16_clean(VPH_LCD32_CEN0 + 6u, 0xf7eau);
            write_u16_clean(VPH_LCD32_TOP0 + 0u, 0x8a40u);
            write_u16_clean(VPH_LCD32_TOP0 + 2u, 0x2112u);
            write_u16_clean(VPH_LCD32_TOP0 + 4u, 0xf74eu);
            write_u16_clean(VPH_LCD32_TOP0 + 6u, 0xf7d7u);
        }
    }
    printk("cine_venc: Anamorphic LCD Desqueeze mode=%d (16:9 + 3:2)\n", mode);
}

static void write_venc_gop(uint32_t base, uint16_t m, uint16_t n, uint16_t idr) {
    write_u16_clean(base + VENC_OFF_M,   m);
    write_u16_clean(base + VENC_OFF_N,   n);
    write_u16_clean(base + VENC_OFF_IDR, idr);
}

/* XAVC S-I (All-Intra / Short-GOP) via verified FW 2.03 VENC +0x18..+0x1D (M, N, IDR):
 *   mode 0 = Stock Long-GOP (exact av-cam.bin FW 2.03 defaults)
 *   mode 1 = Short-GOP (M=1, N=4, IDR=4 on all presets)
 *   mode 2 = All-Intra (4K & HD 24/25/30p -> M=1/N=1/IDR=1; HD 50/60p -> 1/2/2; HD 100/120p -> 1/4/4)
 * Credit: abetllacer/a7iii-mods-private (src/xavc_si, GPL-3.0).
 */
static void apply_gop_mode(int mode) {
    if (!verify_avcam_live()) return;
    if (mode == 1) {
        for (int i = 0; i < 3; i++) write_venc_gop(kVenc4k100m[i], 1u, 4u, 4u);
        for (int i = 0; i < 5; i++) write_venc_gop(kVencFhd50[i],  1u, 4u, 4u);
        for (int i = 0; i < 2; i++) write_venc_gop(kVencFhd120[i], 1u, 4u, 4u);
    } else if (mode == 2) {
        for (int i = 0; i < 3; i++) write_venc_gop(kVenc4k100m[i], 1u, 1u, 1u);
        write_venc_gop(kVencFhd50[0], 1u, 2u, 2u); /* 60p */
        write_venc_gop(kVencFhd50[1], 1u, 2u, 2u); /* 50p */
        write_venc_gop(kVencFhd50[2], 1u, 1u, 1u); /* 30p */
        write_venc_gop(kVencFhd50[3], 1u, 1u, 1u); /* 24p */
        write_venc_gop(kVencFhd50[4], 1u, 1u, 1u); /* 25p */
        for (int i = 0; i < 2; i++) write_venc_gop(kVencFhd120[i], 1u, 4u, 4u);
    } else {
        /* Exact FW 2.03 av-cam.bin stock GOP tuples */
        write_venc_gop(kVenc4k100m[0], 3u, 15u,  30u); /* 4K 30p */
        write_venc_gop(kVenc4k100m[1], 3u, 12u,  24u); /* 4K 24p */
        write_venc_gop(kVenc4k100m[2], 3u, 12u,  24u); /* 4K 25p */
        write_venc_gop(kVencFhd50[0],  3u, 30u,  60u); /* HD 60p */
        write_venc_gop(kVencFhd50[1],  3u, 24u,  48u); /* HD 50p */
        write_venc_gop(kVencFhd50[2],  3u, 15u,  30u); /* HD 30p */
        write_venc_gop(kVencFhd50[3],  3u, 12u,  24u); /* HD 24p */
        write_venc_gop(kVencFhd50[4],  3u, 12u,  24u); /* HD 25p */
        write_venc_gop(kVencFhd120[0], 2u, 60u, 120u); /* HD 120p */
        write_venc_gop(kVencFhd120[1], 2u, 48u,  96u); /* HD 100p */
    }
    printk("cine_venc: GOP mode=%d (0=Long, 1=Short, 2=All-I)\n", mode);
}

static long cine_venc_write(void *file, const char *ubuf, unsigned long count, long long *ppos) {
    char cmd[8];
    unsigned long n = (count < 7u) ? count : 7u;
    if (n < 2u || !g_copy_from_user) return (long)count;
    for (unsigned long i = 0; i < 8u; i++) cmd[i] = 0;
    if (g_copy_from_user(cmd, ubuf, n) != 0) return -14 /* -EFAULT */;

    if (cmd[0] == 'B') {
        if (cmd[1] >= '0' && cmd[1] <= '3') apply_bitrate(cmd[1] - '0');
    } else if (cmd[0] == 'C') {
        if (cmd[1] >= '0' && cmd[1] <= '2') apply_chroma_422(cmd[1] - '0');
    } else if (cmd[0] == 'I') {
        if (cmd[1] >= '0' && cmd[1] <= '2') apply_gop_mode(cmd[1] - '0');
    } else if (cmd[0] == 'G') {
        if (cmd[1] == '0' || cmd[1] == '1') apply_opengate_r726(cmd[1] - '0');
    } else if (cmd[0] == 'N') {
        if (cmd[1] == '0' || cmd[1] == '1') apply_movie_nr_off(cmd[1] - '0');
    } else if (cmd[0] == 'A') {
        if (cmd[1] >= '0' && cmd[1] <= '3') apply_anamorphic_desq(cmd[1] - '0');
    }
    return (long)count;
}

/* Minimal Linux 3.0.27 ARM struct file_operations (write is at index 3 = offset 12) */
struct min_fops {
    void *owner;
    void *llseek;
    void *read;
    long (*write)(void *, const char *, unsigned long, long long *);
    void *pad[24];
};

/*
 * /proc/cine_lut — In-place Slot-1 live 3D LUT updater for zvc_fl4_fw203.ko
 * Sony's kernel has CONFIG_KALLSYMS_ALL=n, so only TEXT symbols (like zvc_write_hook)
 * appear in kallsyms. We resolve zvc_write_hook (.text + 0x80c) and read the exact
 * kernel-relocated pointers to catalog[0] (.text + 0x5f8) and grid_ready[0] (.text + 0x614).
 */
#define ZVC_TEXT_OFF_WRITE_HOOK  0x0000080cu
#define ZVC_TEXT_OFF_LIT_CATALOG 0x000005f8u
#define ZVC_TEXT_OFF_LIT_GRDY    0x00000614u
#define ZVC_PKT_BYTES            2048u

static uintptr_t g_zvc_catalog = 0u;
static uintptr_t g_zvc_grdy    = 0u;
static uint8_t   g_lut_stage[ZVC_PKT_BYTES];

static int find_zvc_ptrs(void) {
    if (g_zvc_catalog && g_zvc_grdy) return 1;
    uintptr_t wh = kallsyms_lookup_name("zvc_write_hook");
    if (!wh || wh <= ZVC_TEXT_OFF_WRITE_HOOK) return 0;
    uintptr_t text_base = wh - ZVC_TEXT_OFF_WRITE_HOOK;
    uintptr_t cat  = *(const volatile uint32_t *)(text_base + ZVC_TEXT_OFF_LIT_CATALOG);
    uintptr_t grdy = *(const volatile uint32_t *)(text_base + ZVC_TEXT_OFF_LIT_GRDY);
    if (cat < 0x50000000u || grdy < 0x50000000u) return 0;
    g_zvc_catalog = cat;
    g_zvc_grdy    = grdy;
    printk("cine_venc: linked zvc_fl4 cat=%x grdy=%x\n", (unsigned)cat, (unsigned)grdy);
    return 1;
}

static long cine_lut_write(void *file, const char *ubuf, unsigned long count, long long *ppos) {
    (void)file;
    (void)ppos;
    if (!g_copy_from_user || count != ZVC_PKT_BYTES) return -22; /* -EINVAL */
    if (!find_zvc_ptrs()) return -19; /* -ENODEV */
    if (g_copy_from_user(g_lut_stage, ubuf, ZVC_PKT_BYTES) != 0u) return -14; /* -EFAULT */

    uint8_t *dst_cat0 = (uint8_t *)g_zvc_catalog;
    uint8_t *dst_cat1 = (uint8_t *)(g_zvc_catalog + ZVC_PKT_BYTES);
    uint8_t *dst_grdy = (uint8_t *)g_zvc_grdy;
    for (unsigned int i = 0u; i < ZVC_PKT_BYTES; i++) {
        dst_cat0[i] = g_lut_stage[i];
        dst_cat1[i] = g_lut_stage[i];
    }
    /* Keep slot_idx header consistent: slot 0 for cat[0], slot 1 for cat[1] */
    dst_cat0[0] = 0u; dst_cat0[1] = 0u; dst_cat0[2] = 0u; dst_cat0[3] = 0u;
    dst_cat1[0] = 1u; dst_cat1[1] = 0u; dst_cat1[2] = 0u; dst_cat1[3] = 0u;
    for (unsigned int i = 0u; i < 36u; i++) dst_grdy[i] = 0u;
    __asm__ volatile ("dsb sy" ::: "memory");
    return (long)ZVC_PKT_BYTES;
}

static struct min_fops g_fops = {
    .owner  = 0,
    .llseek = 0,
    .read   = 0,
    .write  = cine_venc_write,
};

static struct min_fops g_lut_fops = {
    .owner  = 0,
    .llseek = 0,
    .read   = 0,
    .write  = cine_lut_write,
};

int init_module(void) {
    if (!verify_avcam_boot()) {
        printk("cine_venc: av-cam.bin FW 2.03 signature mismatch, refusing to load\n");
        return -19; /* -ENODEV */
    }

    g_copy_from_user = (copy_from_user_fn)kallsyms_lookup_name("__copy_from_user");
    proc_create_data_fn pcd = (proc_create_data_fn)kallsyms_lookup_name("proc_create_data");
    if (!g_copy_from_user || !pcd) {
        printk("cine_venc: missing kernel symbols\n");
        return -2; /* -ENOENT */
    }

    if (!pcd("cine_venc", 0666, 0, &g_fops, 0)) {
        printk("cine_venc: proc_create_data failed\n");
        return -12; /* -ENOMEM */
    }
    if (!pcd("cine_lut", 0666, 0, &g_lut_fops, 0)) {
        printk("cine_venc: /proc/cine_lut create failed\n");
    }

    printk("cine_venc: ready (/proc/cine_venc + /proc/cine_lut) for A7C FW 2.03\n");
    return 0;
}

/* Exact Linux 3.0.27_nl-rt106+ struct module (316 bytes, name @ 0x0c, init @ 0xbc) */
struct __attribute__((aligned(4))) sony_module {
    uint8_t pad0[0x0c];
    char    name[56];
    uint8_t pad1[0xbc - 0x0c - 56];
    int   (*init)(void);
    uint8_t pad2[0x13c - 0xbc - 4];
};

__attribute__((section(".gnu.linkonce.this_module"), used))
struct sony_module __this_module = {
    .name = "cine_venc",
    .init = init_module,
};

__attribute__((section(".modinfo"), used))
static const char modinfo_license[]  = "license=GPL";
__attribute__((section(".modinfo"), used))
static const char modinfo_depends[]  = "depends=";
__attribute__((section(".modinfo"), used))
static const char modinfo_vermagic[] = "vermagic=3.0.27_nl-rt106+ SMP preempt mod_unload ARMv7";
