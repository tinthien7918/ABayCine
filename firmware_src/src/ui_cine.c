/*
 * CineA7C v3 — Shared Cine Rounded-Corner GPU UI Engine
 */
#include "ui_cine.h"

static void destroy_layer_if_present(void *sys, uint32_t id) {
    if (!sys || !id) return;
    if (((create_layer_fn)FN_WS_GET_LAYER)(sys, (const uint32_t *)&id)) {
        ((create_layer_fn)FN_WS_DESTROY_LAYER)(sys, (const uint32_t *)&id);
    }
}

static void init_one_panel(void *buf, uint32_t layer_id) {
    cine_memset(buf, 0, UI_PANEL_BYTES);
    ((ctor_fn)FN_PANEL_CTOR)(buf);
    ((layer_id_fn)FN_WIDGET_SET_LAYER)(buf, &layer_id);
    const float off[2] = { -1000.0f, -1000.0f };
    ((vec2_fn)FN_WIDGET_SET_POS)(buf, off);
    ((size_fn)FN_PANEL_SET_SIZE)(buf, 0.0f, 0.0f);
}

static int init_one_label(void *buf, uint32_t layer_id) {
    cine_memset(buf, 0, UI_LABEL_BYTES);
    ((ctor_fn)FN_LABEL_CTOR)(buf);
    uint32_t attrs[6] = {
        FONT_SONY_CJK, 0x0207a00fu, 0x0207a000u, HALIGN_LEFT, 0x02076002u, 0xffffffffu
    };
    cine_memcpy((uint8_t *)buf + 0x2b4u, attrs, sizeof(attrs));
    ((u32_fn)FN_LABEL_SET_FONT)(buf, FONT_SONY_CJK);
    if (!*(void *const *)((const uint8_t *)buf + 0x1f4u)) {
        attrs[0] = FONT_SONY_ENGLISH;
        cine_memcpy((uint8_t *)buf + 0x2b4u, attrs, sizeof(attrs));
        ((u32_fn)FN_LABEL_SET_FONT)(buf, FONT_SONY_ENGLISH);
    }
    ((u32_fn)FN_LABEL_SET_HALIGN)(buf, HALIGN_LEFT);
    ((u32_fn)FN_LABEL_SET_VALIGN)(buf, 1u /* middle */);
    if (!*(void *const *)((const uint8_t *)buf + 0x1f4u)) return -1;
    ((layer_id_fn)FN_WIDGET_SET_LAYER)(buf, &layer_id);
    const float off[2] = { -1000.0f, -1000.0f };
    ((vec2_fn)FN_WIDGET_SET_POS)(buf, off);
    ((text_fn)FN_LABEL_SET_TEXT)(buf, "");
    return 0;
}

int ui_init(struct ui_ctx *ui, void *ws_sys, const char *layer_name) {
    if (ui->attached) return 0;
    ui->system = ws_sys;
    ui->layer_id = ((id_fn)FN_ID_GEN)(layer_name);
    destroy_layer_if_present(ws_sys, ui->layer_id);
    ui->layer = ((create_layer_fn)FN_WS_CREATE_LAYER)(ws_sys, (const uint32_t *)&ui->layer_id);
    if (!ui->layer) return -3;
    ((bool_fn)FN_LAYER_SET_ACTIVE)(ui->layer, 0);
    ((bool_fn)FN_LAYER_SET_CLEAR)(ui->layer, 0); /* Transparent over Sony Live View HUD! */

    for (int i = 0; i < UI_MAX_PANELS; i++) {
        init_one_panel(ui->panels[i], ui->layer_id);
    }
    for (int i = 0; i < UI_MAX_LABELS; i++) {
        ui->label_cache[i][0] = '\0';
        if (init_one_label(ui->labels[i], ui->layer_id) != 0) return -4;
    }
    ui->attached = 1;
    ui->layer_visible = 0;
    ui->used_panels = 0;
    ui->used_labels = 0;
    ui->prev_used_panels = 0;
    ui->prev_used_labels = 0;
    cine_memset(ui->pcache, 0, sizeof(ui->pcache));
    cine_memset(ui->lcache, 0, sizeof(ui->lcache));
    return 0;
}

void ui_teardown(struct ui_ctx *ui) {
    if (!ui->attached) return;
    if (ui->layer) ((bool_fn)FN_LAYER_SET_ACTIVE)(ui->layer, 0);
    for (int i = UI_MAX_LABELS - 1; i >= 0; i--) {
        ((unary_fn)FN_LABEL_DTOR)(ui->labels[i]);
    }
    for (int i = UI_MAX_PANELS - 1; i >= 0; i--) {
        ((unary_fn)FN_PANEL_DTOR)(ui->panels[i]);
    }
    destroy_layer_if_present(ui->system, ui->layer_id);
    ui->attached = 0;
    ui->layer = 0;
    ui->layer_visible = 0;
}

void ui_set_visible(struct ui_ctx *ui, int visible) {
    if (!ui->attached || !ui->layer) return;
    int v = visible ? 1 : 0;
    if (ui->layer_visible == v) return; /* Zero WindowServer re-sort spam on steady frames! */
    if (!v) {
        cine_memset(ui->pcache, 0, sizeof(ui->pcache));
        cine_memset(ui->lcache, 0, sizeof(ui->lcache));
    }
    if (v) ((unary_fn)FN_LAYER_MOVE_LAST)(ui->layer);
    ((bool_fn)FN_LAYER_SET_ACTIVE)(ui->layer, v);
    ui->layer_visible = v;
}

void ui_raise_top(struct ui_ctx *ui) {
    if (!ui->attached || !ui->layer || !ui->layer_visible) return;
    ((unary_fn)FN_LAYER_MOVE_LAST)(ui->layer);
    ((bool_fn)FN_LAYER_SET_ACTIVE)(ui->layer, 1);
}

void ui_begin_frame(struct ui_ctx *ui) {
    ui->used_panels = 0;
    ui->used_labels = 0;
}

void ui_end_frame(struct ui_ctx *ui) {
    const float off[2] = { -1000.0f, -1000.0f };
    for (int i = ui->used_panels; i < ui->prev_used_panels; i++) {
        void *p = ui->panels[i];
        ((vec2_fn)FN_WIDGET_SET_POS)(p, off);
        ((size_fn)FN_PANEL_SET_SIZE)(p, 0.0f, 0.0f);
        ui->pcache[i].valid = 0u;
    }
    for (int i = ui->used_labels; i < ui->prev_used_labels; i++) {
        void *l = ui->labels[i];
        ((vec2_fn)FN_WIDGET_SET_POS)(l, off);
        if (ui->label_cache[i][0] != '\0') {
            ui->label_cache[i][0] = '\0';
            ((text_fn)FN_LABEL_SET_TEXT)(l, "");
        }
        ui->lcache[i].valid = 0u;
    }
    ui->prev_used_panels = ui->used_panels;
    ui->prev_used_labels = ui->used_labels;
}

static inline uint32_t ui_pack_rgba(const unsigned char c[4]) {
    return (uint32_t)c[0] | ((uint32_t)c[1] << 8) | ((uint32_t)c[2] << 16) | ((uint32_t)c[3] << 24);
}

void ui_rect(struct ui_ctx *ui, int x, int y, int w, int h,
             const unsigned char fill[4], const unsigned char border[4], int edge_px) {
    if (ui->used_panels >= UI_MAX_PANELS || w <= 0 || h <= 0) return;
    int idx = ui->used_panels++;
    void *p = ui->panels[idx];
    struct ui_panel_cache *c = &ui->pcache[idx];

    uint32_t fill_u = ui_pack_rgba(fill);
    uint8_t  epx    = (border && edge_px > 0) ? (uint8_t)edge_px : 0u;
    uint32_t brd_u  = epx ? ui_pack_rgba(border) : 0u;

    if (!c->valid || c->x != (int16_t)x || c->y != (int16_t)y) {
        const float pos[2] = { (float)x, (float)y };
        ((vec2_fn)FN_WIDGET_SET_POS)(p, pos);
        c->x = (int16_t)x;
        c->y = (int16_t)y;
    }
    if (!c->valid || c->w != (int16_t)w || c->h != (int16_t)h) {
        ((size_fn)FN_PANEL_SET_SIZE)(p, (float)w, (float)h);
        c->w = (int16_t)w;
        c->h = (int16_t)h;
    }
    if (!c->valid || c->fill != fill_u) {
        ((color_fn)FN_PANEL_SET_COLOR)(p, fill);
        c->fill = fill_u;
    }
    if (!c->valid || c->edge_px != epx) {
        ((size_fn)FN_PANEL_SET_ESIZE)(p, (float)epx, (float)epx);
        c->edge_px = epx;
    }
    if (!c->valid || c->border != brd_u) {
        ((color_fn)FN_PANEL_SET_ECOLOR)(p, epx ? border : CINE_COL_TRANSPARENT);
        c->border = brd_u;
    }
    c->valid = 1u;
}

/* Crisp 3px stepped rounded-corner dialog box with 1px outline (6 panels) */
void ui_rounded_box(struct ui_ctx *ui, int x, int y, int w, int h,
                    const unsigned char fill[4], const unsigned char border[4]) {
    if (w < 10 || h < 10) {
        ui_rect(ui, x, y, w, h, fill, border, border ? 1 : 0);
        return;
    }
    if (border) {
        ui_rect(ui, x + 3, y,     w - 6, h,     border, 0, 0);
        ui_rect(ui, x,     y + 3, w,     h - 6, border, 0, 0);
        ui_rect(ui, x + 1, y + 1, w - 2, h - 2, border, 0, 0);
    }
    ui_rect(ui, x + 3, y + 1, w - 6, h - 2, fill, 0, 0);
    ui_rect(ui, x + 1, y + 3, w - 2, h - 6, fill, 0, 0);
    ui_rect(ui, x + 2, y + 2, w - 4, h - 4, fill, 0, 0);
}

/* Smooth 2px rounded pill for tabs, rows, buttons, and badges (2 panels) */
void ui_rounded_pill(struct ui_ctx *ui, int x, int y, int w, int h,
                     const unsigned char fill[4]) {
    if (w < 6 || h < 6) {
        ui_rect(ui, x, y, w, h, fill, 0, 0);
        return;
    }
    ui_rect(ui, x + 2, y,     w - 4, h,     fill, 0, 0);
    ui_rect(ui, x,     y + 2, w,     h - 4, fill, 0, 0);
}

void ui_slider(struct ui_ctx *ui, int x, int y, int w, int h,
               int val, int min_v, int max_v, int bipolar, int active) {
    ui_rounded_pill(ui, x, y, w, h, CINE_COL_BG_DARK);
    if (max_v <= min_v) return;
    val = cine_clamp(val, min_v, max_v);
    const unsigned char *col = active ? CINE_COL_AMBER : CINE_COL_AMBER_DIM;

    if (bipolar) {
        int mid = x + w / 2;
        ui_rect(ui, mid, y - 2, 2, h + 4, CINE_COL_BORDER, 0, 0);
        int span = (max_v - min_v) / 2;
        if (span <= 0) span = 1;
        int px = (val * (w / 2)) / span;
        if (px > 0) {
            ui_rect(ui, mid, y + 1, px, h - 2, col, 0, 0);
        } else if (px < 0) {
            ui_rect(ui, mid + px, y + 1, -px, h - 2, col, 0, 0);
        }
    } else {
        int fw = ((val - min_v) * w) / (max_v - min_v);
        if (fw > 2) {
            ui_rounded_pill(ui, x, y, fw, h, col);
        }
    }
}

static int str_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

void ui_text(struct ui_ctx *ui, int x, int y, int w, int h,
             const char *txt, const unsigned char col[4],
             uint32_t halign, float scale) {
    if (ui->used_labels >= UI_MAX_LABELS) return;
    int idx = ui->used_labels++;
    void *l = ui->labels[idx];
    struct ui_label_cache *c = &ui->lcache[idx];

    uint32_t col_u = ui_pack_rgba(col);
    uint16_t sc_m  = (uint16_t)(scale * 1000.0f);
    int resized = (!c->valid || c->w != (int16_t)w || c->h != (int16_t)h);
    int rescaled = (!c->valid || c->scale_milli != sc_m);

    if (!c->valid || c->x != (int16_t)x || c->y != (int16_t)y) {
        const float pos[2] = { (float)x, (float)y };
        ((vec2_fn)FN_WIDGET_SET_POS)(l, pos);
        c->x = (int16_t)x;
        c->y = (int16_t)y;
    }
    if (resized || rescaled) {
        float inv = (scale > 0.1f) ? (1.0f / scale) : 1.0f;
        ((size_fn)FN_LABEL_SET_SIZE)(l, (float)w * inv, (float)h * inv);
        c->w = (int16_t)w;
        c->h = (int16_t)h;
    }
    if (!c->valid || c->halign != halign) {
        ((u32_fn)FN_LABEL_SET_HALIGN)(l, halign);
        c->halign = halign;
    }
    if (!c->valid || c->col != col_u) {
        ((color_fn)FN_WIDGET_SET_COLOR)(l, col);
        c->col = col_u;
    }
    if (rescaled) {
        const float sc[2] = { scale, scale };
        ((vec2_fn)FN_WIDGET_SET_SCALE)(l, sc);
        c->scale_milli = sc_m;
    }
    c->valid = 1u;

    if (!txt) txt = "";
    if (!str_eq(ui->label_cache[idx], txt)) {
        cine_utf8_copy(ui->label_cache[idx], 0, 56, txt, 55);
        ((text_fn)FN_LABEL_SET_TEXT)(l, ui->label_cache[idx]);
    }
}
