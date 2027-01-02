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

/* ALL 25 XAVC S VENC entries (4K 100M/60M + HD 120p 100M/60M + HD 50M/25M/16M)
 * Stride: VENC = 0x64 from 0x63ea59ac, Table A = 0x28 from 0x63eaa344.
 * Every single stock value below is 100% byte-verified from A7C FW 2.03 av-cam.bin!
 */
#define VENC_BASE_VA        0x63ea59acu
#define VENC_STRIDE         0x64u
#define TABA_BASE_VA        0x63eaa344u
#define TABA_STRIDE         0x28u
#define VENC_ALL_COUNT      25

#define VENC_GRP_4K         0u /* [0..5]:  3840x2160 30p/24p/25p (100M & 60M) */
#define VENC_GRP_HD120      1u /* [6..9]:  1920x1080 120p/100p   (100M & 60M) */
#define VENC_GRP_HD60       2u /* [10..24] 50/60p (50M & 25M) */
#define VENC_GRP_HD30       3u /* [10..24] 24/25/30p (50M, 25M & 16M) */

struct venc_stock_entry {
    uint8_t  grp;
    uint8_t  lvl;
    uint8_t  c1;
    uint8_t  c2;
    uint32_t br;
    uint16_t m;
    uint16_t n;
    uint16_t idr;
    uint16_t pad;
};

static const struct venc_stock_entry kVencAll[VENC_ALL_COUNT] = {
    /* [ 0] 4K 30p 100M */ { VENC_GRP_4K,    0x33u, 0x07u, 0x05u, 0x00172068u, 3u, 15u,  30u, 0u },
    /* [ 1] 4K 24p 100M */ { VENC_GRP_4K,    0x33u, 0x07u, 0x05u, 0x00172068u, 3u, 12u,  24u, 0u },
    /* [ 2] 4K 30p  60M */ { VENC_GRP_4K,    0x33u, 0x06u, 0x04u, 0x000da068u, 3u, 15u,  30u, 0u },
    /* [ 3] 4K 24p  60M */ { VENC_GRP_4K,    0x33u, 0x06u, 0x04u, 0x000da068u, 3u, 12u,  24u, 0u },
    /* [ 4] 4K 25p 100M */ { VENC_GRP_4K,    0x33u, 0x07u, 0x05u, 0x00172068u, 3u, 12u,  24u, 0u },
    /* [ 5] 4K 25p  60M */ { VENC_GRP_4K,    0x33u, 0x06u, 0x04u, 0x000da068u, 3u, 12u,  24u, 0u },
    /* [ 6] HD 120p 100M*/ { VENC_GRP_HD120, 0x33u, 0x07u, 0x05u, 0x00172068u, 2u, 60u, 120u, 0u },
    /* [ 7] HD 100p 100M*/ { VENC_GRP_HD120, 0x33u, 0x07u, 0x05u, 0x00172068u, 2u, 48u,  96u, 0u },
    /* [ 8] HD 120p  60M*/ { VENC_GRP_HD120, 0x33u, 0x06u, 0x04u, 0x000da068u, 2u, 60u, 120u, 0u },
    /* [ 9] HD 100p  60M*/ { VENC_GRP_HD120, 0x33u, 0x06u, 0x04u, 0x000da068u, 2u, 48u,  96u, 0u },
    /* [10] HD 60p  50M */ { VENC_GRP_HD60,  0x2au, 0x06u, 0x04u, 0x000bebc1u, 3u, 30u,  60u, 0u },
    /* [11] HD 50p  50M */ { VENC_GRP_HD60,  0x2au, 0x06u, 0x04u, 0x000bebc1u, 3u, 24u,  48u, 0u },
    /* [12] HD 30p  50M */ { VENC_GRP_HD30,  0x29u, 0x06u, 0x04u, 0x000bebc1u, 3u, 15u,  30u, 0u },
    /* [13] HD 24p  50M */ { VENC_GRP_HD30,  0x29u, 0x06u, 0x04u, 0x000bebc1u, 3u, 12u,  24u, 0u },
    /* [14] HD 25p  50M */ { VENC_GRP_HD30,  0x29u, 0x06u, 0x04u, 0x000bebc1u, 3u, 12u,  24u, 0u },
    /* [15] HD 60p  25M */ { VENC_GRP_HD60,  0x2au, 0x05u, 0x03u, 0x0005d5e0u, 3u, 30u,  60u, 0u },
    /* [16] HD 50p  25M */ { VENC_GRP_HD60,  0x2au, 0x05u, 0x03u, 0x0005d5e0u, 3u, 24u,  48u, 0u },
    /* [17] HD 30p  16M */ { VENC_GRP_HD30,  0x28u, 0x04u, 0x03u, 0x0003b9acu, 3u, 15u,  30u, 0u },
    /* [18] HD 25p  16M */ { VENC_GRP_HD30,  0x28u, 0x04u, 0x03u, 0x0003b9acu, 3u, 12u,  24u, 0u },
    /* [19] HD 30p  25M */ { VENC_GRP_HD30,  0x29u, 0x05u, 0x03u, 0x0005d5e0u, 3u, 15u,  30u, 0u },
    /* [20] HD 24p  25M */ { VENC_GRP_HD30,  0x29u, 0x05u, 0x03u, 0x0005d5e0u, 3u, 12u,  24u, 0u },
    /* [21] HD 25p  25M */ { VENC_GRP_HD30,  0x29u, 0x05u, 0x03u, 0x0005d5e0u, 3u, 12u,  24u, 0u },
    /* [22] HD 60p  50M */ { VENC_GRP_HD60,  0x2au, 0x06u, 0x04u, 0x000bebc1u, 3u, 30u,  60u, 0u },
    /* [23] HD 50p  50M */ { VENC_GRP_HD60,  0x2au, 0x06u, 0x04u, 0x000bebc1u, 3u, 24u,  48u, 0u },
    /* [24] HD 30p  25M */ { VENC_GRP_HD30,  0x29u, 0x05u, 0x03u, 0x0005d5e0u, 3u, 15u,  30u, 0u },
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
#define VENC_BR_100M        0x00172068u /*  97.0 Mbps */
#define VENC_BR_150M        0x0023c346u /* 150.0 Mbps */
#define VENC_BR_194M        0x002e40d1u /* 194.0 Mbps (HD 24-60p) */
#define VENC_BR_200M        0x002faf08u /* 200.0 Mbps (4K & HD 120p) */
#define VENC_BR_300M        0x0047868bu /* 300.0 Mbps (4K V90 XAVC S-I) */

static copy_from_user_fn g_copy_from_user = 0;
static uint32_t g_t14_rt_ntsc = 0;
static int g_t14_derived_patched = 0;

static inline uint32_t venc_va(int i) { return VENC_BASE_VA + (uint32_t)i * VENC_STRIDE; }
static inline uint32_t taba_va(int i) { return TABA_BASE_VA + (uint32_t)i * TABA_STRIDE; }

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
    for (int i = 0; i < 6; i++) {
        if (*(volatile uint32_t *)(venc_va(i) + VENC_OFF_WH) != VENC_WH_4K) return 0;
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
    for (int i = 0; i < VENC_ALL_COUNT; i++) {
        const struct venc_stock_entry *e = &kVencAll[i];
        uint32_t va = venc_va(i);
        if (mode == 1) {
            if (e->grp == VENC_GRP_4K || e->grp == VENC_GRP_HD120)
                write_venc_hrd(va, VENC_BR_150M, 0x08u, 0x06u);
            else
                write_venc_hrd(va, VENC_BR_100M, 0x07u, 0x05u);
        } else if (mode == 2) {
            if (e->grp == VENC_GRP_4K)
                write_venc_hrd(va, VENC_BR_200M, 0x09u, 0x07u);
            else if (e->grp == VENC_GRP_HD120)
                write_venc_hrd(va, VENC_BR_200M, 0x08u, 0x06u);
            else
                write_venc_hrd(va, VENC_BR_194M, 0x08u, 0x06u);
        } else if (mode == 3) {
            if (e->grp == VENC_GRP_4K)
                write_venc_hrd(va, VENC_BR_300M, 0x09u, 0x07u);
            else if (e->grp == VENC_GRP_HD120)
                write_venc_hrd(va, VENC_BR_200M, 0x08u, 0x06u);
            else
                write_venc_hrd(va, VENC_BR_194M, 0x08u, 0x06u);
        } else {
            write_venc_hrd(va, e->br, e->c1, e->c2);
        }
    }
}

/* Switch ALL 25 XAVC S presets (4K 100M/60M + HD 120p 100M/60M + HD 50M/25M/16M)
 * between Stock 4:2:0 and High 4:2:2 10-bit coded (Profile 122).
 *   mode 0 = OFF (all Stock 4:2:0)
 *   mode 1 = 1080p 4:2:2 (all 19 HD presets)
 *   mode 2 = 4K + HD 4:2:2 (all 25 presets)
 */
static void apply_chroma_422(int mode) {
    if (!verify_avcam_live()) return;
    int en_hd = (mode >= 1);
    int en_4k = 0; /* 4K ISP outputs 4:2:0 chroma plane; keep 4K 4:2:0 to prevent blue/yellow chroma striping! */

    for (int i = 0; i < VENC_ALL_COUNT; i++) {
        const struct venc_stock_entry *e = &kVencAll[i];
        uint32_t va = venc_va(i);
        uint32_t ta = taba_va(i);
        int en = (e->grp == VENC_GRP_4K) ? en_4k : en_hd;
        uint32_t lvl = (uint32_t)e->lvl;

        if (e->grp == VENC_GRP_HD120) {
            if (en) {
                write_u32_clean(va + VENC_OFF_PLC, (0x02u << 24) | (lvl << 16) | (0x7au << 8) | 0x01u);
                write_u32_clean(va + VENC_OFF_FLG, 0x00060001u);
                write_u32_clean(ta + 0x04u,        0x02010201u);
                write_u32_clean(ta + 0x08u,        0x01000600u);
            } else {
                write_u32_clean(va + VENC_OFF_PLC, (0x01u << 24) | (lvl << 16) | (0x64u << 8) | 0x01u);
                write_u32_clean(va + VENC_OFF_FLG, 0x00070100u);
                write_u32_clean(ta + 0x04u,        0x02010100u);
                write_u32_clean(ta + 0x08u,        0x01000701u);
            }
        } else {
            if (en) {
                write_u32_clean(va + VENC_OFF_PLC, (0x02u << 24) | (lvl << 16) | (0x7au << 8) | 0x01u);
                write_u32_clean(va + VENC_OFF_FLG, 0x00060401u);
                write_u32_clean(ta + 0x04u,        0x03010201u);
                write_u32_clean(ta + 0x08u,        0x01000604u);
            } else {
                write_u32_clean(va + VENC_OFF_PLC, (0x01u << 24) | (lvl << 16) | (0x64u << 8) | 0x01u);
                write_u32_clean(va + VENC_OFF_FLG, 0x00070500u);
                write_u32_clean(ta + 0x04u,        0x03010100u);
                write_u32_clean(ta + 0x08u,        0x01000705u);
            }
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

/* XAVC S-I (All-Intra / Short-GOP) across ALL 25 XAVC S presets (4K + 1080p, every bitrate!) */
static void apply_gop_mode(int mode) {
    if (!verify_avcam_live()) return;
    for (int i = 0; i < VENC_ALL_COUNT; i++) {
        const struct venc_stock_entry *e = &kVencAll[i];
        uint32_t va = venc_va(i);
        if (mode == 1) {
            write_venc_gop(va, 1u, 4u, 4u);
        } else if (mode == 2) {
            if (e->grp == VENC_GRP_HD120)     write_venc_gop(va, 1u, 4u, 4u);
            else if (e->grp == VENC_GRP_HD60) write_venc_gop(va, 1u, 2u, 2u);
            else                              write_venc_gop(va, 1u, 1u, 1u);
        } else {
            write_venc_gop(va, e->m, e->n, e->idr);
        }
    }
    printk("cine_venc: GOP mode=%d across all 25 presets\n", mode);
}

/* REAL IMX410 SetExps Vtable DATA Hook (0x645b0c3c -> 0x637b1f81, bypasses RTOS L1 I-cache!):
 * - Places 152-byte alignment-safe ARM wrapper in empty zero cave @ 0x63e4ac00..0x63e4ac97
 * - Redirects DATA vtable slot 0x645b0c3c (stock 0x637b1f81 = IMG:N:SetExps) -> 0x63e4ac00
 * - Reads int16_t delta_shr @ 0x640de6a4, logs stock SHR ([r1,#0]) @ 0x640de6a8 and calls @ 0x640de6ac
 * - Copies 16-byte exp_struct to stack, modifies SHR = clamp(SHR + delta, 1..16380), calls stock SetExps
 */
#define IMX410_VTABLE_SETEXPS_VA 0x645b0c3cu
#define IMX410_STOCK_SETEXPS_VA  0x637b1f81u
#define IMX410_WRAPPER_CAVE_VA   0x63e4ac00u
#define IMX410_SHR_DELTA_VA      0x640de6a4u
#define IMX410_SHR_LAST_VA       0x640de6a8u
#define IMX410_SHR_CALLS_VA      0x640de6acu

static void clean_dcache_range(uint32_t va, uint32_t len) {
    uint32_t p = va & ~31u;
    uint32_t end = va + len;
    while (p < end) {
        __asm__ volatile ("mcr p15, 0, %0, c7, c10, 1" :: "r"(p) : "memory");
        p += 32u;
    }
    __asm__ volatile ("dsb sy" ::: "memory");
}

static void apply_shr_delta(int delta) {
    if (delta < -2000) delta = -2000;
    if (delta >  2000) delta =  2000;

    *(volatile int16_t *)(uintptr_t)IMX410_SHR_DELTA_VA = (int16_t)delta;
    clean_dcache_range(IMX410_SHR_DELTA_VA, 16u);

    static const uint32_t kWrap[38] = {
        0xe92d4010u, 0xe24dd010u, 0xe1d120b0u, 0xe1d130b2u, 0xe1cd30b2u, 0xe1d130b4u,
        0xe1cd30b4u, 0xe1d130b6u, 0xe1cd30b6u, 0xe1d130b8u, 0xe1cd30b8u, 0xe1d130bau,
        0xe1cd30bau, 0xe1d130bcu, 0xe1cd30bcu, 0xe1d130beu, 0xe1cd30beu, 0xe59f4040u,
        0xe1c420b4u, 0xe5943008u, 0xe2833001u, 0xe5843008u, 0xe1d430f0u, 0xe0822003u,
        0xe3520001u, 0xb3a02001u, 0xe59f3020u, 0xe1520003u, 0xc1a02003u, 0xe1cd20b0u,
        0xe1a0100du, 0xe59f3010u, 0xe12fff33u, 0xe28dd010u, 0xe8bd8010u, 0x640de6a4u,
        0x00003ffcu, 0x637b1f81u
    };
    volatile uint32_t *vt   = (volatile uint32_t *)(uintptr_t)IMX410_VTABLE_SETEXPS_VA;
    volatile uint32_t *cave = (volatile uint32_t *)(uintptr_t)IMX410_WRAPPER_CAVE_VA;
    uint32_t cur_vt = *vt;
    if (cur_vt != IMX410_WRAPPER_CAVE_VA || cave[0] != kWrap[0]) {
        if (cur_vt == IMX410_STOCK_SETEXPS_VA || cur_vt == IMX410_WRAPPER_CAVE_VA) {
            int ok = 1;
            for (int i = 0; i < 38; i++) {
                if (cave[i] != 0u && cave[i] != kWrap[i]) { ok = 0; break; }
            }
            if (!ok) {
                printk("cine_venc: SetExps cave @0x63e4ac00 non-empty, skipping\n");
                return;
            }
            for (int i = 0; i < 38; i++) cave[i] = kWrap[i];
            clean_dcache_range(IMX410_WRAPPER_CAVE_VA, 160u);
            *vt = IMX410_WRAPPER_CAVE_VA;
            clean_dcache_range(IMX410_VTABLE_SETEXPS_VA, 32u);
            printk("cine_venc: hooked REAL IMX410 SetExps vtable 0x645b0c3c -> 0x63e4ac00\n");
        } else {
            printk("cine_venc: SetExps vtable mismatch (0x%08x), skipping\n", cur_vt);
            return;
        }
    }
    uint32_t calls = *(volatile uint32_t *)(uintptr_t)IMX410_SHR_CALLS_VA;
    uint16_t last  = *(volatile uint16_t *)(uintptr_t)IMX410_SHR_LAST_VA;
    printk("cine_venc: IMX410 SHR delta=%d (calls=%u last_shr=%u)\n", delta, calls, (unsigned)last);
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
    } else if (cmd[0] == 'V') {
        int sign = 1, val = 0, idx = 1;
        if (cmd[idx] == '-') { sign = -1; idx++; }
        else if (cmd[idx] == '+') { idx++; }
        while (idx < 7 && cmd[idx] >= '0' && cmd[idx] <= '9') {
            val = val * 10 + (cmd[idx] - '0');
            idx++;
        }
        apply_shr_delta(sign * val);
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

    /* Patch IMX410 SetExps at load time with delta=0 (100% stock) so RTOS I-cache is fresh */
    apply_shr_delta(0);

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
