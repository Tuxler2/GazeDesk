/*
 * GlimDesk Native 3-Mode Character Forge (Pure C11)
 *   Mode 0: Build      — 15 presets (Creatures, Mecha & Cosmic), 12 head silhouettes, 12 headgear, 10 accessories,
 *                        8 markings, 8 expressions, proportions & 3 color rails
 *   Mode 1: From Image — Non-cat-assuming Living Image Engine: 4 extraction modes, 4 ASCII styles, zoom/pan, Flip H
 *   Mode 2: Paint      — Pro Artist Drawing Studio: 8 tools (Brush, Eraser, Fill, Picker, Line, Oval, Box, Shade),
 *                        smooth interpolated strokes, opacity/hardness, Alpha Lock, Off/H/V/4-Way symmetry,
 *                        4x zoom/pan, pixel grid, 24-step Undo/Redo, HSV + 5-step Auto Shade Ramp,
 *                        and direct painting over any of the 45 built-in companions!
 */

#ifndef GLIMDESK_FORGE_H
#define GLIMDESK_FORGE_H

#include "glimdesk_ui.h"
#include "glimdesk_platform.h"

#define FORGE_W 128
#define FORGE_H 88
#define FORGE_CELLS (FORGE_W * FORGE_H)
#define FORGE_UNDO_MAX 24
#define FORGE_STAGE_MAX_W 640
#define FORGE_STAGE_MAX_H 450

enum {
    FTOOL_BRUSH  = 0,
    FTOOL_ERASER = 1,
    FTOOL_FILL   = 2,
    FTOOL_PICKER = 3,
    FTOOL_LINE   = 4,
    FTOOL_OVAL   = 5,
    FTOOL_BOX    = 6,
    FTOOL_SHADE  = 7
};

typedef struct {
    bool open;
    int mode;        /* 0=Build, 1=From Image, 2=Paint */
    int build_tab;   /* 0=Shape, 1=Head, 2=Face, 3=Colors */
    int cur_preset;
    bool show_guide; /* Build/Image: false=Live ASCII, true=Guide; Paint: false=Paint Canvas, true=Live ASCII */
    char edit_id[64];
    bool want_pick_image;

    /* Left & right panel scroll */
    float left_scroll;
    float left_scroll_max;
    float right_scroll;
    float right_scroll_max;

    /* Build mode parameters (Creatures, Mecha & Cosmic modular parts) */
    int head_shape;
    int ears_type;
    int pattern;
    int mouth;
    int accessory;
    float prop_w;   /* 0.72..1.28 */
    float prop_h;   /* 0.72..1.28 */
    uint32_t col_body;
    uint32_t col_mark;
    uint32_t col_glow;

    /* Living Image mode parameters */
    uint8_t *img_rgba;
    int img_w, img_h;
    int img_extract;     /* 0=Auto Cutout, 1=Ink Sketch, 2=Luma Pop, 3=Soft Frame */
    int img_style;       /* 0=Full Color, 1=Theme Tint, 2=Neon Edges, 3=Duotone */
    float cutout_thresh; /* 0..0.70 */
    float img_contrast;  /* 0.6..2.2 */
    float img_zoom;      /* 0.6..1.8 */
    float img_pan_x;     /* -0.4..0.4 */
    float img_pan_y;     /* -0.4..0.4 */
    bool img_flip_x;
    bool img_panning;
    int pan_start_mx, pan_start_my;
    float pan_orig_x, pan_orig_y;
    char img_status[128];

    /* Pro Artist Paint Studio */
    uint8_t paint_cells[FORGE_CELLS * 6];
    uint8_t *undo_stack; /* FORGE_UNDO_MAX * FORGE_CELLS * 6 */
    uint8_t *redo_stack; /* FORGE_UNDO_MAX * FORGE_CELLS * 6 */
    int undo_count;
    int redo_count;
    int brush_tool;      /* FTOOL_BRUSH .. FTOOL_SHADE */
    float brush_rad;     /* 1.0 .. 14.0 cells */
    float brush_opacity; /* 0.15 .. 1.0 */
    float brush_hardness;/* 0.0 .. 1.0 (Soft Airbrush <-> Hard Ink) */
    bool alpha_lock;     /* Paint strictly inside existing painted silhouette */
    bool shape_filled;   /* Filled vs Outline for Oval/Box */
    int shade_mode;      /* 0=Lighten, 1=Darken, 2=Soften */
    int sym_mode;        /* 0=Off, 1=H, 2=V, 3=4-Way */
    float paint_h, paint_s, paint_v;
    uint32_t paint_color;
    uint32_t paint_color_alt;
    float paint_zoom;    /* 1.0 .. 4.0 */
    float paint_pan_x;   /* 0.0 .. 1.0 (normalized viewport center) */
    float paint_pan_y;
    bool paint_grid;
    bool paint_panning;
    int ppan_sx, ppan_sy;
    float ppan_ox, ppan_oy;
    bool paint_move_eyes;/* Lock eye handles while drawing unless toggled ON */
    bool painting_stroke;
    float last_px, last_py;
    bool shape_dragging;
    int shape_x0, shape_y0, shape_x1, shape_y1;
    int trace_style;         /* 0..44 built-in companion selector in Paint */
    int opened_builtin_style;/* >=0 if opened via Edit Selected on a built-in */

    /* Living Rig & Motion FX */
    int color_mode;    /* 0=Theme Colors, 1=Original RGB */
    int eye_count;     /* 0=None, 1=1 Eye, 2=2 Eyes */
    int eye_shape;     /* 0=Round, 1=Slit, 2=Fierce, 3=Cyber, 4=Starry */
    float eye_x[2], eye_y[2]; /* UV 0..1 */
    float eye_w, eye_h, eye_tilt;
    bool whiskers;       /* flag bit 0 */
    bool beat_rim;       /* flag bit 1 */
    bool live_parallax;  /* flag bit 2 */
    bool live_wave;      /* flag bit 3 */
    bool live_sparks;    /* flag bit 4 */
    int drag_eye;        /* -1=none, 0=left, 1=right */

    /* Output VGCH cells + guide buffer + crisp high-res center ASCII stage + mini Paint preview */
    uint8_t cells[FORGE_CELLS * 6];
    uint32_t sculpt_fb[FORGE_W * FORGE_H];
    uint32_t stage_fb[FORGE_STAGE_MAX_W * FORGE_STAGE_MAX_H];
    int stage_xmap[FORGE_STAGE_MAX_W];
    uint32_t preview_fb[290 * 176];
    int preview_xmap[290];
    bool dirty;
    uint32_t rng;
} ForgeState;

static inline float forge_sd_tri(float px, float py, float ax, float ay, float bx, float by, float cx, float cy) {
    float e0x = bx - ax, e0y = by - ay, v0x = px - ax, v0y = py - ay;
    float e1x = cx - bx, e1y = cy - by, v1x = px - bx, v1y = py - by;
    float e2x = ax - cx, e2y = ay - cy, v2x = px - cx, v2y = py - cy;
    float t0 = clamp01((v0x * e0x + v0y * e0y) / (e0x * e0x + e0y * e0y + 1e-6f));
    float t1 = clamp01((v1x * e1x + v1y * e1y) / (e1x * e1x + e1y * e1y + 1e-6f));
    float t2 = clamp01((v2x * e2x + v2y * e2y) / (e2x * e2x + e2y * e2y + 1e-6f));
    float p0x = v0x - e0x * t0, p0y = v0y - e0y * t0;
    float p1x = v1x - e1x * t1, p1y = v1y - e1y * t1;
    float p2x = v2x - e2x * t2, p2y = v2y - e2y * t2;
    float d0 = p0x * p0x + p0y * p0y;
    float d1 = p1x * p1x + p1y * p1y;
    float d2 = p2x * p2x + p2y * p2y;
    float s = (e0x * e2y - e0y * e2x) < 0.0f ? -1.0f : 1.0f;
    float s0 = s * (v0x * e0y - v0y * e0x);
    float s1 = s * (v1x * e1y - v1y * e1x);
    float s2 = s * (v2x * e2y - v2y * e2x);
    float md = d0 < d1 ? d0 : d1; if (d2 < md) md = d2;
    float ms = s0 < s1 ? s0 : s1; if (s2 < ms) ms = s2;
    return -sqrtf(md) * (ms >= 0.0f ? 1.0f : -1.0f);
}

static inline float forge_sd_box(float px, float py, float bx, float by, float r) {
    float qx = fabsf(px) - bx + r;
    float qy = fabsf(py) - by + r;
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float in = qx > qy ? qx : qy;
    if (in > 0.0f) in = 0.0f;
    return sqrtf(ox * ox + oy * oy) + in - r;
}

static inline float forge_sd_cap(float px, float py, float ax, float ay, float bx, float by, float r) {
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float h = clamp01((pax * bax + pay * bay) / (bax * bax + bay * bay + 1e-6f));
    return hypotf(pax - bax * h, pay - bay * h) - r;
}

/* 15 Curated Starter Templates across Creatures, Mecha & Cosmic */
static void forge_apply_preset(ForgeState *f, int idx) {
    if (idx < 0) idx = 14;
    if (idx > 14) idx = 0;
    f->cur_preset = idx;
    f->mode = 0;
    f->show_guide = false;
    f->eye_count = 2;
    f->eye_x[0] = 0.36f; f->eye_y[0] = 0.52f;
    f->eye_x[1] = 0.64f; f->eye_y[1] = 0.52f;
    f->eye_w = 0.115f; f->eye_h = 0.085f;
    f->prop_w = 1.0f; f->prop_h = 1.0f;
    f->beat_rim = true;
    f->live_parallax = true;
    f->live_wave = false;
    f->live_sparks = false;
    f->accessory = 0;
    switch (idx) {
        case 0: /* Cozy Cat */
            f->head_shape = 0; f->ears_type = 0; f->pattern = 2; f->mouth = 0; f->accessory = 0;
            f->col_body = 0xE2AA6Cu; f->col_mark = 0xFCE8D0u; f->col_glow = 0x8FE64Cu;
            f->eye_shape = 1; f->eye_tilt = 0.10f; f->whiskers = true; f->color_mode = 1;
            break;
        case 1: /* Coral Axolotl */
            f->head_shape = 0; f->ears_type = 7; f->pattern = 6; f->mouth = 0; f->accessory = 0;
            f->col_body = 0xF472B6u; f->col_mark = 0xFCE7F3u; f->col_glow = 0xFB7185u;
            f->eye_shape = 4; f->eye_tilt = 0.0f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 2: /* Night Owl */
            f->head_shape = 5; f->ears_type = 1; f->pattern = 3; f->mouth = 3; f->accessory = 4;
            f->col_body = 0x7A84A4u; f->col_mark = 0xE2E8F0u; f->col_glow = 0xFACC15u;
            f->eye_shape = 0; f->eye_tilt = 0.0f; f->eye_w = 0.138f; f->eye_h = 0.118f;
            f->whiskers = false; f->color_mode = 1;
            break;
        case 3: /* Ember Dragon */
            f->head_shape = 6; f->ears_type = 3; f->pattern = 7; f->mouth = 6; f->accessory = 5;
            f->col_body = 0xC82828u; f->col_mark = 0xFDE68Au; f->col_glow = 0xFB923Cu;
            f->eye_shape = 2; f->eye_tilt = 0.24f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 4: /* Spirit Kitsune */
            f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 0; f->accessory = 5;
            f->col_body = 0xF58634u; f->col_mark = 0xFCE8D5u; f->col_glow = 0x38BDF8u;
            f->eye_shape = 1; f->eye_tilt = 0.18f; f->whiskers = true; f->color_mode = 1; f->live_sparks = true;
            break;
        case 5: /* Retro CRT Bot */
            f->head_shape = 3; f->ears_type = 4; f->pattern = 4; f->mouth = 5; f->accessory = 0;
            f->col_body = 0x94A3B8u; f->col_mark = 0x334155u; f->col_glow = 0x8FE64Cu;
            f->eye_shape = 0; f->eye_tilt = 0.0f; f->eye_y[0] = f->eye_y[1] = 0.46f;
            f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 6: /* Pulse DJ Bot */
            f->head_shape = 2; f->ears_type = 4; f->pattern = 4; f->mouth = 5; f->accessory = 1;
            f->col_body = 0x64748Bu; f->col_mark = 0xC084FCu; f->col_glow = 0x38BDF8u;
            f->eye_shape = 3; f->eye_tilt = 0.04f; f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 7: /* Nova AI Orb */
            f->head_shape = 4; f->ears_type = 9; f->pattern = 4; f->mouth = 7; f->accessory = 3;
            f->col_body = 0xCBD5E1u; f->col_mark = 0x38BDF8u; f->col_glow = 0x38BDF8u;
            f->eye_count = 1; f->eye_x[0] = 0.50f; f->eye_y[0] = 0.52f;
            f->eye_w = 0.175f; f->eye_h = 0.155f; f->eye_shape = 3; f->eye_tilt = 0.0f;
            f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 8: /* Aegis Gundam */
            f->head_shape = 2; f->ears_type = 5; f->pattern = 4; f->mouth = 4; f->accessory = 8;
            f->col_body = 0xE2E8F0u; f->col_mark = 0x3B82F6u; f->col_glow = 0xFACC15u;
            f->eye_shape = 2; f->eye_tilt = 0.22f; f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 9: /* Boombox Synth */
            f->head_shape = 3; f->ears_type = 5; f->pattern = 4; f->mouth = 5; f->accessory = 9;
            f->col_body = 0x475569u; f->col_mark = 0x38BDF8u; f->col_glow = 0xF472B6u;
            f->eye_shape = 0; f->eye_tilt = 0.0f; f->eye_w = 0.145f; f->eye_h = 0.130f;
            f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 10: /* Ringed Saturn */
            f->head_shape = 4; f->ears_type = 9; f->pattern = 5; f->mouth = 7; f->accessory = 7;
            f->col_body = 0xA855F7u; f->col_mark = 0xE9D5FFu; f->col_glow = 0xFACC15u;
            f->eye_shape = 4; f->eye_tilt = 0.0f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 11: /* Solar Eclipse */
            f->head_shape = 4; f->ears_type = 10; f->pattern = 0; f->mouth = 7; f->accessory = 5;
            f->col_body = 0x2A1B3Du; f->col_mark = 0xF59E0Bu; f->col_glow = 0xFACC15u;
            f->eye_shape = 2; f->eye_tilt = 0.12f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 12: /* Ember Flame */
            f->head_shape = 8; f->ears_type = 10; f->pattern = 5; f->mouth = 7; f->accessory = 5;
            f->col_body = 0xF58634u; f->col_mark = 0xFDE68Au; f->col_glow = 0xFACC15u;
            f->eye_shape = 4; f->eye_tilt = 0.0f; f->eye_y[0] = f->eye_y[1] = 0.58f;
            f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 13: /* Arcane Wizard */
            f->head_shape = 7; f->ears_type = 8; f->pattern = 0; f->mouth = 7; f->accessory = 7;
            f->col_body = 0x3B2D5Cu; f->col_mark = 0x6D52A8u; f->col_glow = 0x38BDF8u;
            f->eye_shape = 4; f->eye_tilt = 0.04f; f->eye_y[0] = f->eye_y[1] = 0.62f;
            f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        default: /* Spectral Skull */
            f->head_shape = 11; f->ears_type = 11; f->pattern = 7; f->mouth = 6; f->accessory = 5;
            f->col_body = 0xCBD5E1u; f->col_mark = 0x64748Bu; f->col_glow = 0x8FE64Cu;
            f->eye_shape = 2; f->eye_tilt = 0.14f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
    }
    f->dirty = true;
}

static inline void forge_set_paint_rgb(ForgeState *f, uint32_t rgb) {
    f->paint_color = rgb & 0xFFFFFFu;
    ui_rgb_to_hsv(f->paint_color, &f->paint_h, &f->paint_s, &f->paint_v);
}

static inline void forge_sync_hsv_to_rgb(ForgeState *f) {
    f->paint_color = ui_hsv_to_rgb(f->paint_h, f->paint_s, f->paint_v);
}

static void forge_init(ForgeState *f) {
    memset(f, 0, sizeof(*f));
    f->rng = 0x9E3779B9u;
    f->cutout_thresh = 0.26f;
    f->img_contrast = 1.20f;
    f->img_zoom = 1.0f;
    f->prop_w = 1.0f;
    f->prop_h = 1.0f;
    f->drag_eye = -1;
    f->opened_builtin_style = -1;

    /* Pro Artist Paint Studio defaults */
    f->undo_stack = (uint8_t *)malloc((size_t)FORGE_UNDO_MAX * FORGE_CELLS * 6u);
    f->redo_stack = (uint8_t *)malloc((size_t)FORGE_UNDO_MAX * FORGE_CELLS * 6u);
    f->brush_tool = FTOOL_BRUSH;
    f->brush_rad = 3.2f;
    f->brush_opacity = 1.0f;
    f->brush_hardness = 0.78f;
    f->shape_filled = true;
    f->sym_mode = 1; /* Horizontal mirror symmetry by default */
    f->paint_zoom = 1.0f;
    f->paint_pan_x = 0.5f;
    f->paint_pan_y = 0.5f;
    forge_set_paint_rgb(f, 0xF59E42u);
    f->paint_color_alt = 0xE2E8F0u;

    forge_apply_preset(f, 0);
}

static void forge_free(ForgeState *f) {
    free(f->img_rgba);   f->img_rgba = NULL;
    free(f->undo_stack); f->undo_stack = NULL;
    free(f->redo_stack); f->redo_stack = NULL;
}

static void forge_push_undo(ForgeState *f) {
    if (!f->undo_stack) return;
    size_t stride = (size_t)FORGE_CELLS * 6u;
    if (f->undo_count >= FORGE_UNDO_MAX) {
        memmove(f->undo_stack, f->undo_stack + stride, (size_t)(FORGE_UNDO_MAX - 1) * stride);
        f->undo_count = FORGE_UNDO_MAX - 1;
    }
    memcpy(f->undo_stack + (size_t)f->undo_count * stride, f->paint_cells, stride);
    f->undo_count++;
    f->redo_count = 0;
}

static bool forge_do_undo(ForgeState *f) {
    if (!f->undo_stack || !f->redo_stack || f->undo_count <= 0) return false;
    size_t stride = (size_t)FORGE_CELLS * 6u;
    if (f->redo_count >= FORGE_UNDO_MAX) {
        memmove(f->redo_stack, f->redo_stack + stride, (size_t)(FORGE_UNDO_MAX - 1) * stride);
        f->redo_count = FORGE_UNDO_MAX - 1;
    }
    memcpy(f->redo_stack + (size_t)f->redo_count * stride, f->paint_cells, stride);
    f->redo_count++;
    f->undo_count--;
    memcpy(f->paint_cells, f->undo_stack + (size_t)f->undo_count * stride, stride);
    f->dirty = true;
    return true;
}

static bool forge_do_redo(ForgeState *f) {
    if (!f->undo_stack || !f->redo_stack || f->redo_count <= 0) return false;
    size_t stride = (size_t)FORGE_CELLS * 6u;
    if (f->undo_count >= FORGE_UNDO_MAX) {
        memmove(f->undo_stack, f->undo_stack + stride, (size_t)(FORGE_UNDO_MAX - 1) * stride);
        f->undo_count = FORGE_UNDO_MAX - 1;
    }
    memcpy(f->undo_stack + (size_t)f->undo_count * stride, f->paint_cells, stride);
    f->undo_count++;
    f->redo_count--;
    memcpy(f->paint_cells, f->redo_stack + (size_t)f->redo_count * stride, stride);
    f->dirty = true;
    return true;
}

static bool forge_open_existing_vgch(ForgeState *f, const char *char_id) {
    if (!char_id || !char_id[0] || !engine_safe_char_id(char_id)) return false;
    char dp[1150];
    studio_get_char_data_path(char_id, dp, sizeof(dp));
    FILE *fp = ve_fopen(dp, "rb");
    if (!fp) return false;
    uint8_t hdr[64];
    if (fread(hdr, 1, 64, fp) != 64 || memcmp(hdr, "VGCH", 4) != 0) { fclose(fp); return false; }
    int w = (int)((uint16_t)hdr[4] | ((uint16_t)hdr[5] << 8));
    int h = (int)((uint16_t)hdr[6] | ((uint16_t)hdr[7] << 8));
    if (w < 16 || w > 256 || h < 16 || h > 256) { fclose(fp); return false; }
    size_t need = (size_t)w * (size_t)h * 6u;
    uint8_t *raw = (uint8_t *)malloc(need);
    if (!raw || fread(raw, 1, need, fp) != need) { free(raw); fclose(fp); return false; }
    fclose(fp);

    for (int y = 0; y < FORGE_H; y++) {
        int sy = (y * h) / FORGE_H;
        for (int x = 0; x < FORGE_W; x++) {
            int sx = (x * w) / FORGE_W;
            const uint8_t *sp = raw + ((size_t)sy * (size_t)w + (size_t)sx) * 6u;
            uint8_t *dp_c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            memcpy(dp_c, sp, 6);
        }
    }
    free(raw);

    f->color_mode = hdr[8] ? 1 : 0;
    f->eye_count  = hdr[9] > 2 ? 2 : hdr[9];
    f->eye_shape  = hdr[10] > 4 ? 0 : hdr[10];
    uint8_t fl = hdr[11];
    f->whiskers      = (fl & 1) != 0;
    f->beat_rim      = (fl & 2) != 0;
    f->live_parallax = (fl & 4) != 0;
    f->live_wave     = (fl & 8) != 0;
    f->live_sparks   = (fl & 16) != 0;

    float ex0 = 0, ey0 = 0, ex1 = 0, ey1 = 0, ew = 0.115f, eh = 0.085f, et = 0.10f;
    memcpy(&ex0, hdr + 12, 4); memcpy(&ey0, hdr + 16, 4);
    memcpy(&ex1, hdr + 20, 4); memcpy(&ey1, hdr + 24, 4);
    memcpy(&ew,  hdr + 28, 4); memcpy(&eh,  hdr + 32, 4);
    memcpy(&et,  hdr + 36, 4);
    f->eye_x[0] = clampf(ex0 / 1.646f + 0.50f, 0.12f, 0.88f);
    f->eye_y[0] = clampf(ey0 + 0.50f, 0.12f, 0.88f);
    f->eye_x[1] = clampf(ex1 / 1.646f + 0.50f, 0.12f, 0.88f);
    f->eye_y[1] = clampf(ey1 + 0.50f, 0.12f, 0.88f);
    f->eye_w    = clampf(ew, 0.055f, 0.22f);
    f->eye_h    = clampf(eh, 0.040f, 0.18f);
    f->eye_tilt = clampf(et, -0.35f, 0.35f);

    snprintf(f->edit_id, sizeof(f->edit_id), "%s", char_id);
    f->opened_builtin_style = -1;
    f->mode = 2;
    f->show_guide = false;
    f->undo_count = 0;
    f->redo_count = 0;
    f->paint_zoom = 1.0f;
    f->paint_pan_x = 0.5f;
    f->paint_pan_y = 0.5f;
    f->left_scroll = 0.0f;
    f->right_scroll = 0.0f;
    f->open = true;
    f->dirty = true;
    return true;
}

/* Open ANY of the 45 built-in companions (Creatures 0..14, Mecha 15..29, Cosmic 30..44) for Build or Paint! */
static void forge_open_builtin_style(ForgeState *f, int cat_style, int variant) {
    int st = (cat_style >= 0 && cat_style < NUM_CAT_STYLES) ? cat_style : 0;
    int vi = (variant >= 0 && variant < NUM_EYES) ? variant : 10;

    f->edit_id[0] = '\0';
    f->opened_builtin_style = st;
    f->trace_style = st;
    memset(f->paint_cells, 0, sizeof(f->paint_cells));
    f->undo_count = 0;
    f->redo_count = 0;
    f->paint_zoom = 1.0f;
    f->paint_pan_x = 0.5f;
    f->paint_pan_y = 0.5f;
    f->mode = 0;
    f->build_tab = 0;
    f->show_guide = false;
    f->left_scroll = 0.0f;
    f->right_scroll = 0.0f;
    f->prop_w = 1.0f;
    f->prop_h = 1.0f;
    f->accessory = 0;
    f->eye_count = 2;
    f->eye_x[0] = 0.35f; f->eye_y[0] = 0.51f;
    f->eye_x[1] = 0.65f; f->eye_y[1] = 0.51f;
    f->eye_w = 0.118f; f->eye_h = 0.088f;
    f->eye_tilt = 0.10f;
    f->whiskers = false;
    f->beat_rim = true;
    f->live_parallax = true;
    f->live_wave = false;
    f->live_sparks = false;
    f->color_mode = 0; /* respects user's live Color Theme immediately */

    if (vi == 0) {
        f->col_body = 0xE07078u; f->col_mark = 0xF8D4D8u; f->col_glow = 0xF87171u;
    } else {
        f->col_body = ((uint32_t)INKS[vi][0][0][0] << 16) | ((uint32_t)INKS[vi][0][0][1] << 8) | (uint32_t)INKS[vi][0][0][2];
        f->col_mark = ((uint32_t)INKS[vi][2][0][0] << 16) | ((uint32_t)INKS[vi][2][0][1] << 8) | (uint32_t)INKS[vi][2][0][2];
        f->col_glow = ((uint32_t)INKS[vi][1][0][0] << 16) | ((uint32_t)INKS[vi][1][0][1] << 8) | (uint32_t)INKS[vi][1][0][2];
    }

    if (st < 15) {
        /* CREATURES (0..14) */
        if (st < 5) {
            f->whiskers = true;
            if (st == 0) { f->head_shape = 0; f->ears_type = 0; f->pattern = 2; f->mouth = 0; f->eye_shape = 0; }
            else if (st == 1) { f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 0; f->eye_shape = 1; }
            else if (st == 2) { f->head_shape = 1; f->ears_type = 1; f->pattern = 3; f->mouth = 0; f->eye_shape = 1; }
            else if (st == 3) { f->head_shape = 0; f->ears_type = 0; f->pattern = 6; f->mouth = 0; f->eye_shape = 4; f->eye_w = 0.136f; f->eye_h = 0.106f; }
            else { f->head_shape = 0; f->ears_type = 0; f->pattern = 0; f->mouth = 1; f->eye_shape = 2; f->eye_tilt = 0.18f; }
        } else {
            int c = st - 5;
            switch (c) {
                case 0: f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 0; f->accessory = 5; f->eye_shape = 1; f->eye_tilt = 0.20f; f->live_sparks = true; break;
                case 1: f->head_shape = 5; f->ears_type = 1; f->pattern = 3; f->mouth = 3; f->accessory = 4; f->eye_shape = 0; f->eye_w = 0.138f; f->eye_h = 0.118f; break;
                case 2: f->head_shape = 6; f->ears_type = 3; f->pattern = 7; f->mouth = 6; f->accessory = 5; f->eye_shape = 2; f->eye_tilt = 0.24f; f->live_sparks = true; break;
                case 3: f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 2; f->accessory = 8; f->eye_shape = 1; f->eye_tilt = 0.16f; break;
                case 4: f->head_shape = 0; f->ears_type = 2; f->pattern = 6; f->mouth = 0; f->accessory = 0; f->eye_shape = 0; break;
                case 5: f->head_shape = 1; f->ears_type = 1; f->pattern = 0; f->mouth = 1; f->accessory = 4; f->eye_shape = 1; f->eye_tilt = 0.16f; break;
                case 6: f->head_shape = 0; f->ears_type = 0; f->pattern = 3; f->mouth = 2; f->accessory = 0; f->eye_shape = 0; break;
                case 7: f->head_shape = 0; f->ears_type = 6; f->pattern = 5; f->mouth = 7; f->accessory = 4; f->eye_shape = 4; f->live_sparks = true; break;
                case 8: f->head_shape = 0; f->ears_type = 0; f->pattern = 6; f->mouth = 0; f->eye_shape = 0; f->eye_y[0] = f->eye_y[1] = 0.36f; break;
                default: f->head_shape = 0; f->ears_type = 7; f->pattern = 6; f->mouth = 0; f->eye_shape = 4; f->live_sparks = true; break;
            }
        }
    } else if (st < 30) {
        /* MECHA (15..29) */
        int m = st - 15;
        f->live_wave = true;
        f->eye_shape = 3;
        switch (m) {
            case 0: f->head_shape = 3; f->ears_type = 4; f->pattern = 4; f->mouth = 5; f->eye_shape = 0; f->eye_y[0] = f->eye_y[1] = 0.46f; break;
            case 1: f->head_shape = 2; f->ears_type = 4; f->pattern = 4; f->mouth = 5; f->accessory = 1; break;
            case 2: f->head_shape = 4; f->ears_type = 9; f->pattern = 4; f->mouth = 7; f->accessory = 3;
                    f->eye_count = 1; f->eye_x[0] = 0.50f; f->eye_y[0] = 0.52f; f->eye_w = 0.175f; f->eye_h = 0.155f; break;
            case 3: f->head_shape = 2; f->ears_type = 5; f->pattern = 4; f->mouth = 4; f->accessory = 8; f->eye_shape = 2; f->eye_tilt = 0.22f; break;
            case 4: f->head_shape = 1; f->ears_type = 1; f->pattern = 4; f->mouth = 4; f->accessory = 9; f->eye_tilt = 0.18f; break;
            case 5: f->head_shape = 10; f->ears_type = 4; f->pattern = 4; f->mouth = 4; f->accessory = 4; f->eye_tilt = 0.20f; break;
            case 6: f->head_shape = 3; f->ears_type = 4; f->pattern = 6; f->mouth = 5; f->eye_shape = 0; break;
            case 7: f->head_shape = 2; f->ears_type = 11; f->pattern = 5; f->mouth = 4; f->accessory = 4; break;
            case 8: f->head_shape = 2; f->ears_type = 4; f->pattern = 4; f->mouth = 4; f->accessory = 2; break;
            case 9: f->head_shape = 3; f->ears_type = 4; f->pattern = 4; f->mouth = 5; f->accessory = 9; break;
            case 10: f->head_shape = 2; f->ears_type = 4; f->pattern = 4; f->mouth = 4; f->accessory = 2; break;
            case 11: f->head_shape = 3; f->ears_type = 5; f->pattern = 4; f->mouth = 5; f->accessory = 9; f->eye_shape = 0; break;
            case 12: f->head_shape = 4; f->ears_type = 4; f->pattern = 4; f->mouth = 7; f->accessory = 3; f->eye_count = 1; f->eye_x[0] = 0.50f; f->eye_y[0] = 0.52f; break;
            case 13: f->head_shape = 4; f->ears_type = 11; f->pattern = 4; f->mouth = 4; f->accessory = 8; break;
            default: f->head_shape = 10; f->ears_type = 9; f->pattern = 5; f->mouth = 7; f->accessory = 3; f->eye_count = 1; f->eye_x[0] = 0.50f; f->eye_y[0] = 0.52f; break;
        }
    } else {
        /* COSMIC (30..44) */
        int k = st - 30;
        f->live_sparks = true;
        switch (k) {
            case 0: f->head_shape = 7; f->ears_type = 9; f->pattern = 5; f->mouth = 7; f->accessory = 7; f->eye_shape = 4; break;
            case 1: f->head_shape = 6; f->ears_type = 3; f->pattern = 5; f->mouth = 6; f->accessory = 5; f->eye_shape = 2; f->eye_tilt = 0.22f; break;
            case 2: f->head_shape = 4; f->ears_type = 9; f->pattern = 5; f->mouth = 7; f->accessory = 3; f->eye_shape = 4; break;
            case 3: f->head_shape = 4; f->ears_type = 9; f->pattern = 5; f->mouth = 7; f->accessory = 7; f->eye_shape = 4; break;
            case 4: f->head_shape = 4; f->ears_type = 10; f->pattern = 0; f->mouth = 7; f->accessory = 5; f->eye_shape = 2; break;
            case 5: f->head_shape = 4; f->ears_type = 10; f->pattern = 5; f->mouth = 7; f->accessory = 4; f->eye_count = 1; f->eye_x[0] = 0.50f; f->eye_y[0] = 0.52f; f->eye_w = 0.175f; f->eye_h = 0.155f; break;
            case 6: f->head_shape = 8; f->ears_type = 10; f->pattern = 5; f->mouth = 7; f->accessory = 5; f->eye_shape = 4; break;
            case 7: f->head_shape = 9; f->ears_type = 9; f->pattern = 0; f->mouth = 7; f->accessory = 6; f->eye_shape = 4; break;
            case 8: f->head_shape = 10; f->ears_type = 11; f->pattern = 5; f->mouth = 7; f->accessory = 7; f->eye_shape = 4; break;
            case 9: f->head_shape = 4; f->ears_type = 9; f->pattern = 0; f->mouth = 7; f->accessory = 3; f->eye_shape = 2; break;
            case 10: f->head_shape = 6; f->ears_type = 11; f->pattern = 5; f->mouth = 7; f->accessory = 4; f->eye_shape = 2; f->eye_tilt = 0.20f; break;
            case 11: f->head_shape = 0; f->ears_type = 11; f->pattern = 2; f->mouth = 6; f->accessory = 5; f->eye_shape = 2; break;
            case 12: f->head_shape = 7; f->ears_type = 8; f->pattern = 0; f->mouth = 7; f->accessory = 7; f->eye_shape = 4; f->eye_y[0] = f->eye_y[1] = 0.62f; break;
            case 13: f->head_shape = 0; f->ears_type = 11; f->pattern = 6; f->mouth = 0; f->accessory = 7; f->eye_shape = 4; break;
            default: f->head_shape = 11; f->ears_type = 11; f->pattern = 7; f->mouth = 6; f->accessory = 5; f->eye_shape = 2; break;
        }
    }
    f->open = true;
    f->dirty = true;
}

/* ==================== PROCEDURAL MODULAR BUILDER (CATS + MECHA + MYTHIC) ==================== */

static void forge_bake_build(ForgeState *f) {
    float br = (float)((f->col_body >> 16) & 255), bg = (float)((f->col_body >> 8) & 255), bb = (float)(f->col_body & 255);
    float mr = (float)((f->col_mark >> 16) & 255), mg = (float)((f->col_mark >> 8) & 255), mb = (float)(f->col_mark & 255);
    float gr = (float)((f->col_glow >> 16) & 255), gg = (float)((f->col_glow >> 8) & 255), gb = (float)(f->col_glow & 255);
    float inv_pw = 1.0f / clampf(f->prop_w, 0.72f, 1.28f);
    float inv_ph = 1.0f / clampf(f->prop_h, 0.72f, 1.28f);

    for (int y = 0; y < FORGE_H; y++) {
        float v = ((float)y + 0.5f) / (float)FORGE_H;
        float py = (v - 0.54f) * 2.0f * inv_ph;
        for (int x = 0; x < FORGE_W; x++) {
            float u = ((float)x + 0.5f) / (float)FORGE_W;
            float px = (u - 0.50f) * 2.0f * inv_pw;
            float ax = fabsf(px);

            /* 1. Head Silhouette (12 styles spanning Creatures, Mecha & Cosmic) */
            float d_head = 1.0f;
            if (f->head_shape == 0) { /* Plush Cat */
                float d1 = hypotf(px / 0.62f, (py - 0.04f) / 0.56f) - 1.0f;
                float d2 = hypotf((ax - 0.34f) / 0.30f, (py - 0.22f) / 0.26f) - 1.0f;
                d_head = (d1 < d2 ? d1 : d2) * 0.45f;
            } else if (f->head_shape == 1) { /* Fox / Wolf */
                float w = 0.62f + 0.14f * expf(-powf((py - 0.14f) / 0.26f, 2.0f)) - 0.28f * clamp01((py - 0.22f) / 0.55f);
                float base = (hypotf(px / fmaxf(0.18f, w), (py - 0.05f) / 0.56f) - 1.0f) * 0.42f;
                float tuft = forge_sd_tri(ax, py, 0.44f, 0.06f, 0.84f, 0.14f, 0.46f, 0.34f) - 0.02f;
                d_head = fminf(base, tuft);
            } else if (f->head_shape == 2) { /* Mecha Helm */
                float top = forge_sd_box(px, py + 0.02f, 0.58f - 0.12f * clamp01((py - 0.06f) / 0.55f), 0.50f, 0.14f);
                float chin = forge_sd_box(px, py - 0.34f, 0.34f, 0.22f, 0.08f);
                d_head = fminf(top, chin);
            } else if (f->head_shape == 3) { /* CRT Screen */
                d_head = forge_sd_box(px, py - 0.02f, 0.70f, 0.52f, 0.15f);
            } else if (f->head_shape == 4) { /* Cosmic / AI Orb */
                d_head = hypotf(px, py - 0.02f) - 0.54f;
            } else if (f->head_shape == 5) { /* Night Owl */
                d_head = (hypotf(px / 0.68f, (py - 0.02f) / 0.58f) - 1.0f) * 0.45f;
            } else if (f->head_shape == 6) { /* Dragon Crest */
                float cr = (hypotf(px / 0.58f, (py + 0.06f) / 0.48f) - 1.0f) * 0.42f;
                float jaw = forge_sd_box(px, py - 0.34f, 0.34f, 0.24f, 0.09f);
                float sp = forge_sd_tri(ax, py, 0.44f, 0.06f, 0.80f, 0.22f, 0.44f, 0.38f) - 0.02f;
                d_head = fminf(fminf(cr, jaw), sp);
            } else if (f->head_shape == 7) { /* Astral Ghost */
                float wave = 0.08f * sinf(px * 13.0f);
                float d_top = hypotf(px / 0.56f, (py + 0.04f) / 0.56f) - 1.0f;
                float d_bot = forge_sd_box(px, py - 0.24f, 0.56f, 0.44f + wave, 0.08f);
                d_head = (py < 0.0f ? d_top * 0.45f : fminf(d_top * 0.45f, d_bot));
            } else if (f->head_shape == 8) { /* Ember Flame */
                float flk = 0.06f * sinf(py * 8.0f);
                float base = (hypotf((px - flk) / 0.58f, (py - 0.16f) / 0.52f) - 1.0f) * 0.44f;
                float tip = forge_sd_tri(px - flk, py, -0.44f, 0.06f, 0.44f, 0.06f, 0.0f, -0.84f) - 0.04f;
                d_head = fminf(base, tip);
            } else if (f->head_shape == 9) { /* Storm Cloud */
                float p0 = (hypotf(px / 0.68f, (py - 0.06f) / 0.36f) - 1.0f) * 0.32f;
                float p1 = hypotf(ax - 0.44f, py - 0.08f) - 0.30f;
                float p2 = hypotf(ax - 0.26f, py + 0.24f) - 0.28f;
                float p3 = hypotf(px, py + 0.34f) - 0.28f;
                d_head = fminf(fminf(p0, p1), fminf(p2, p3));
            } else if (f->head_shape == 10) { /* Crystal Spire */
                float mid = forge_sd_tri(px, py, -0.42f, -0.40f, 0.42f, -0.40f, 0.0f, -0.88f);
                float body = forge_sd_box(px, py - 0.02f, 0.42f, 0.44f, 0.04f);
                float side = forge_sd_tri(ax, py, 0.28f, 0.44f, 0.74f, 0.24f, 0.76f, -0.58f) - 0.03f;
                d_head = fminf(fminf(mid, body), side);
            } else { /* Spectral Skull */
                float cr = (hypotf(px / 0.64f, (py + 0.08f) / 0.52f) - 1.0f) * 0.44f;
                float jaw = forge_sd_box(px, py - 0.36f, 0.38f, 0.26f, 0.09f);
                d_head = fminf(cr, jaw);
            }

            /* 2. Ears & Headgear (12 styles spanning Creatures, Mecha & Cosmic) */
            float d_ear = 1.0f, d_in_ear = 1.0f;
            bool ear_is_glow = false;
            if (f->ears_type == 0) { /* Cat Ears */
                d_ear    = forge_sd_tri(ax, py, 0.16f, -0.32f, 0.54f, -0.82f, 0.58f, -0.14f);
                d_in_ear = forge_sd_tri(ax, py, 0.25f, -0.36f, 0.49f, -0.69f, 0.51f, -0.22f);
            } else if (f->ears_type == 1) { /* Tall Fox */
                d_ear    = forge_sd_tri(ax, py, 0.14f, -0.32f, 0.54f, -0.98f, 0.62f, -0.10f);
                d_in_ear = forge_sd_tri(ax, py, 0.24f, -0.36f, 0.48f, -0.82f, 0.53f, -0.18f);
            } else if (f->ears_type == 2) { /* Bunny Ears */
                float bx = (ax - 0.30f) * 0.94f - (py + 0.64f) * 0.18f;
                float by = (ax - 0.30f) * 0.18f + (py + 0.64f) * 0.94f;
                d_ear    = (hypotf(bx / 0.17f, by / 0.42f) - 1.0f) * 0.20f;
                d_in_ear = (hypotf(bx / 0.09f, by / 0.30f) - 1.0f) * 0.14f;
            } else if (f->ears_type == 3) { /* Dragon Horns */
                float h1 = forge_sd_cap(ax, py, 0.22f, -0.36f, 0.58f, -0.68f, 0.085f);
                float h2 = forge_sd_cap(ax, py, 0.58f, -0.68f, 0.86f, -0.86f, 0.048f);
                d_ear = fminf(h1, h2);
                if (py < -0.68f) ear_is_glow = true;
            } else if (f->ears_type == 4) { /* Twin Antennas */
                float stem = forge_sd_cap(ax, py, 0.22f, -0.46f, 0.42f, -0.84f, 0.032f);
                float orb  = hypotf(ax - 0.42f, py + 0.86f) - 0.085f;
                d_ear = fminf(stem, orb);
                if (orb < 0.02f) ear_is_glow = true;
            } else if (f->ears_type == 5) { /* Gundam V-Fin Crest */
                float v1 = forge_sd_cap(ax, py, 0.03f, -0.32f, 0.78f, -0.74f, 0.045f);
                float v2 = forge_sd_cap(ax, py, 0.05f, -0.36f, 0.48f, -0.80f, 0.030f);
                d_ear = fminf(v1, v2);
                ear_is_glow = true;
            } else if (f->ears_type == 6) { /* Moth Plumes */
                float a1 = forge_sd_cap(ax, py, 0.16f, -0.38f, 0.44f, -0.72f, 0.036f);
                float a2 = forge_sd_cap(ax, py, 0.44f, -0.72f, 0.82f, -0.64f, 0.032f);
                float pl = (hypotf((ax - 0.58f) / 0.30f, (py + 0.68f) / 0.16f) - 1.0f) * 0.14f;
                d_ear = fminf(fminf(a1, a2), pl + (sinf(ax * 30.0f + py * 20.0f) < 0.0f ? 0.03f : 0.0f));
                ear_is_glow = (pl < 0.0f);
            } else if (f->ears_type == 7) { /* Axolotl Gills */
                float g1 = forge_sd_cap(ax, py, 0.48f, -0.18f, 0.96f, -0.46f, 0.075f);
                float g2 = forge_sd_cap(ax, py, 0.52f,  0.00f, 1.02f,  0.00f, 0.075f);
                float g3 = forge_sd_cap(ax, py, 0.48f,  0.18f, 0.94f,  0.42f, 0.070f);
                d_ear = fminf(fminf(g1, g2), g3);
                ear_is_glow = true;
            } else if (f->ears_type == 8) { /* Arcane Wizard Hat */
                float brim = (hypotf(px / 0.94f, (py + 0.14f) / 0.20f) - 1.0f) * 0.18f;
                float cone = forge_sd_tri(px, py, -0.50f, -0.14f, 0.50f, -0.14f, 0.16f, -0.96f) - 0.03f;
                d_ear = fminf(brim, cone);
                if (fabsf(py + 0.22f) < 0.055f && ax < 0.46f) ear_is_glow = true;
            } else if (f->ears_type == 9) { /* Saturn Ring / Halo */
                float rx = px * 0.96f + py * 0.28f, ry = -px * 0.28f + py * 0.96f;
                float ring = fabsf(hypotf(rx / 0.96f, ry / 0.24f) - 1.0f) * 0.24f - 0.038f;
                if (ry < 0.0f && d_head < 0.02f) ring = 1.0f;
                d_ear = ring;
                ear_is_glow = true;
            } else if (f->ears_type == 10) { /* Solar Corona Rays */
                float rad = hypotf(px, py), ang = atan2f(py, px);
                float r_out = 0.72f + 0.14f * (0.5f + 0.5f * sinf(ang * 12.0f));
                d_ear = fmaxf(rad - r_out, -(rad - 0.52f));
                ear_is_glow = true;
            } else { /* Royal Crown */
                float base = forge_sd_box(px, py + 0.56f, 0.38f, 0.10f, 0.02f);
                float p1 = forge_sd_tri(px, py, -0.36f, -0.54f, -0.30f, -0.88f, -0.10f, -0.54f);
                float p2 = forge_sd_tri(px, py, -0.14f, -0.54f,  0.00f, -0.95f,  0.14f, -0.54f);
                float p3 = forge_sd_tri(px, py,  0.10f, -0.54f,  0.30f, -0.88f,  0.36f, -0.54f);
                d_ear = fminf(fminf(base, p1), fminf(p2, p3));
                ear_is_glow = true;
            }

            /* 3. Accessories (10 styles) */
            float d_acc = 1.0f;
            bool acc_glow = false, acc_mark = false;
            if (f->accessory == 1) { /* DJ Headset */
                float band = fabsf(hypotf(px / 0.70f, (py + 0.02f) / 0.66f) - 1.0f) * 0.45f - 0.042f;
                if (py > 0.04f) band = 1.0f;
                float cup = forge_sd_box(ax - 0.68f, py - 0.02f, 0.12f, 0.26f, 0.06f);
                d_acc = fminf(band, cup);
                acc_glow = (ax > 0.72f); acc_mark = !acc_glow;
            } else if (f->accessory == 3) { /* Orbital Gyro Rings (Mecha / Cosmic) */
                float rx1 = px * 0.92f + py * 0.38f, ry1 = -px * 0.38f + py * 0.92f;
                float r1 = fabsf(hypotf(rx1 / 0.88f, ry1 / 0.30f) - 1.0f) * 0.28f - 0.028f;
                float rx2 = px * 0.92f - py * 0.38f, ry2 = px * 0.38f + py * 0.92f;
                float r2 = fabsf(hypotf(rx2 / 0.86f, ry2 / 0.28f) - 1.0f) * 0.26f - 0.024f;
                d_acc = fminf(r1, r2);
                acc_glow = true;
            } else if (f->accessory == 4) { /* Mini Wings */
                float w1 = forge_sd_tri(ax, py, 0.52f, 0.12f, 1.02f, -0.32f, 0.88f, 0.32f);
                float w2 = forge_sd_tri(ax, py, 0.54f, 0.24f, 0.96f, 0.16f, 0.76f, 0.50f);
                d_acc = fminf(w1, w2);
                acc_mark = true;
            } else if (f->accessory == 5) { /* Flame Aura Wisps */
                float fl = forge_sd_tri(ax, py, 0.48f, 0.24f, 0.92f, -0.44f + 0.08f * sinf(px * 12.0f), 0.74f, 0.46f);
                d_acc = fl;
                acc_glow = true;
            } else if (f->accessory == 6) { /* Bowtie */
                float t1 = forge_sd_tri(ax, py, 0.0f, 0.62f, 0.30f, 0.48f, 0.30f, 0.76f);
                float kn = hypotf(px, py - 0.62f) - 0.08f;
                d_acc = fminf(t1, kn);
                acc_glow = true;
            } else if (f->accessory == 8) { /* Armor Collar */
                float col_b = forge_sd_box(px, py - 0.62f, 0.46f, 0.09f, 0.04f);
                float core  = hypotf(px, py - 0.64f) - 0.09f;
                d_acc = fminf(col_b, core);
                acc_glow = (core < 0.01f); acc_mark = !acc_glow;
            } else if (f->accessory == 9) { /* Cyber Cheek Pods / Vents */
                float pod = forge_sd_box(ax - 0.62f, py - 0.02f, 0.09f, 0.22f, 0.04f);
                d_acc = pod;
                acc_mark = true;
            }

            float d_sil = fminf(fminf(d_head, d_ear), d_acc);
            float alpha = smoothf((0.025f - d_sil) / 0.055f);

            uint8_t *cell = f->cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            if (alpha < 0.02f) {
                cell[0]=cell[1]=cell[2]=cell[3]=cell[4]=cell[5]=0;
                continue;
            }

            float r2 = clamp01((px * px + (py - 0.05f) * (py - 0.05f)) / 0.58f);
            float nz = sqrtf(1.0f - r2 * 0.70f);
            float light = clamp01(0.34f + 0.56f * nz + 0.16f * (-py + 0.2f));
            float rim = smoothf(clamp01((-d_sil) / 0.08f));
            float lum = clamp01(light * (0.46f + 0.54f * rim));

            float cr = br, cg = bg, cb = bb;
            int reg = 0;

            if (d_acc < d_head && d_acc < d_ear) {
                if (acc_glow) { cr = gr; cg = gg; cb = gb; reg = 1; lum = clamp01(lum + 0.26f); }
                else if (acc_mark) { cr = mr; cg = mg; cb = mb; reg = 2; }
            } else if (d_ear < d_head && ear_is_glow) {
                cr = gr; cg = gg; cb = gb; reg = 1; lum = clamp01(lum + 0.26f);
            } else if (d_in_ear < 0.0f && d_head > -0.02f) {
                cr = mr; cg = mg; cb = mb; reg = 2; lum = clamp01(lum * 0.92f + 0.12f);
            }

            /* CRT / Mecha recessed screen bezel shading */
            if (f->head_shape == 3) {
                float d_scr = forge_sd_box(px, py - 0.02f, 0.56f, 0.39f, 0.10f);
                if (d_scr < 0.0f) {
                    cr = cr * 0.26f; cg = cg * 0.28f; cb = cb * 0.34f;
                    lum = 0.24f;
                } else if (d_scr < 0.045f) {
                    cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.88f;
                }
            }

            /* 4. Face Markings (8 styles) */
            if (d_head < 0.0f) {
                if (f->pattern == 1) { /* Soft Cheeks */
                    float ch = smoothf(1.0f - hypotf((ax - 0.34f) / 0.24f, (py - 0.28f) / 0.20f));
                    float mz = smoothf(1.0f - hypotf(px / 0.32f, (py - 0.34f) / 0.22f));
                    float k = fmaxf(ch, mz);
                    if (k > 0.2f) { cr = mixf(cr, mr, k * 0.85f); cg = mixf(cg, mg, k * 0.85f); cb = mixf(cb, mb, k * 0.85f); if (k > 0.55f) reg = 2; }
                } else if (f->pattern == 2) { /* Tabby Stripes */
                    float st = expf(-powf((ax - 0.06f) / 0.05f, 2.0f)) * smoothf((-0.18f - py) / 0.20f);
                    float st2 = expf(-powf((ax - 0.20f) / 0.045f, 2.0f)) * smoothf((-0.14f - py) / 0.22f);
                    float side = smoothf((ax - 0.34f) / 0.18f) * (0.5f + 0.5f * sinf(py * 24.0f));
                    float k = clamp01(st + st2 + side * 0.55f);
                    if (k > 0.25f) { lum *= (1.0f - 0.38f * k); cr = mixf(cr, mr, k * 0.45f); cg = mixf(cg, mg, k * 0.45f); cb = mixf(cb, mb, k * 0.45f); }
                } else if (f->pattern == 3) { /* Owl Discs / Panda Patches */
                    float disc = smoothf(1.0f - hypotf((ax - 0.26f) / 0.26f, (py + 0.02f) / 0.24f));
                    if (disc > 0.25f) {
                        if (f->head_shape == 8) { lum *= 0.52f; }
                        else { cr = mixf(cr, mr, disc * 0.82f); cg = mixf(cg, mg, disc * 0.82f); cb = mixf(cb, mb, disc * 0.82f); if (disc > 0.5f) reg = 2; }
                    }
                } else if (f->pattern == 4) { /* Cyber Circuit */
                    bool l1 = fabsf(ax - 0.42f) < 0.026f && py > -0.26f && py < 0.28f;
                    bool l2 = fabsf(py + 0.28f) < 0.026f && ax < 0.30f;
                    if (l1 || l2) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.94f; }
                } else if (f->pattern == 5) { /* Forehead Gem / Crescent */
                    if (fabsf(px) * 1.4f + fabsf(py + 0.26f) * 1.1f < 0.13f) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.96f; }
                } else if (f->pattern == 6) { /* Rosy Blush */
                    float bl = smoothf(1.0f - hypotf((ax - 0.34f) / 0.16f, (py - 0.18f) / 0.09f));
                    if (bl > 0.1f) { cr = mixf(cr, 255.0f, bl * 0.65f); cg = mixf(cg, 125.0f, bl * 0.55f); cb = mixf(cb, 155.0f, bl * 0.55f); }
                } else if (f->pattern == 7) { /* Battle Scars */
                    float s1 = fabsf((px - 0.24f) * 0.85f + (py + 0.04f) * 0.52f);
                    if (s1 < 0.022f && py > -0.30f && py < 0.24f) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.90f; }
                }
            }

            /* Overlay Accessories on Face */
            if (f->accessory == 2) { /* Cyber Shades */
                float lens = forge_sd_box(ax - 0.26f, py + 0.02f, 0.20f, 0.12f, 0.04f);
                float bridge = forge_sd_box(px, py + 0.02f, 0.46f, 0.03f, 0.01f);
                if (lens < 0.0f || bridge < 0.0f) {
                    cr = mixf(18.0f, gr, 0.35f); cg = mixf(22.0f, gg, 0.35f); cb = mixf(32.0f, gb, 0.35f);
                    lum = (lens > -0.028f) ? 0.92f : 0.42f;
                    if (lens > -0.028f) { cr = gr; cg = gg; cb = gb; reg = 1; }
                }
            } else if (f->accessory == 7 && d_head < -0.04f) { /* Starry Glow */
                uint32_t hsh = (uint32_t)(x * 73856093u ^ y * 19349663u);
                if ((hsh & 127u) == 0u) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.98f; }
            }

            /* 5. Expression / Mouth (8 styles) */
            if (d_head < 0.0f && f->mouth != 7) {
                float ny = py - 0.24f;
                if (f->mouth == 0 || f->mouth == 1) {
                    if (forge_sd_tri(px, ny, -0.075f, -0.04f, 0.075f, -0.04f, 0.0f, 0.05f) < 0.0f) {
                        cr = mr * 0.45f; cg = mg * 0.32f; cb = mb * 0.32f; lum = 0.42f;
                    }
                    if (ny > 0.05f && fabsf(hypotf(ax - 0.08f, ny - 0.06f) - 0.085f) < 0.018f && ax < 0.18f) lum = 0.25f;
                    if (f->mouth == 1 && forge_sd_tri(ax, ny, 0.07f, 0.09f, 0.13f, 0.09f, 0.10f, 0.21f) < 0.0f) {
                        cr = 250; cg = 250; cb = 255; lum = 0.96f; reg = 2;
                    }
                } else if (f->mouth == 2) { /* Wolf / Bear Snout */
                    if (hypotf(px / 0.26f, (ny - 0.06f) / 0.18f) < 1.0f) { cr = mr; cg = mg; cb = mb; reg = 2; lum = clamp01(lum + 0.14f); }
                    if (hypotf(px / 0.10f, (ny + 0.01f) / 0.065f) < 1.0f) { cr = 44; cg = 34; cb = 32; lum = 0.32f; }
                } else if (f->mouth == 3) { /* Owl Beak */
                    if (forge_sd_tri(px, ny, -0.14f, -0.04f, 0.14f, -0.04f, 0.0f, 0.19f) < 0.0f) {
                        cr = 246; cg = 185; cb = 64; reg = 1; lum = 0.88f;
                    }
                } else if (f->mouth == 4) { /* LED Visor Band */
                    if (fabsf(py - 0.02f) < 0.15f && ax < 0.48f) {
                        cr = mixf(cr, gr, 0.45f); cg = mixf(cg, gg, 0.45f); cb = mixf(cb, gb, 0.45f);
                        lum = clamp01(lum * 0.65f + 0.18f); reg = 2;
                    }
                } else if (f->mouth == 5) { /* CRT Equalizer Bars */
                    if (fabsf(ny - 0.02f) < 0.085f && ax < 0.28f) {
                        int b = (int)((px + 0.28f) / 0.56f * 7.0f);
                        float bf = fmodf((px + 0.28f) / 0.56f * 7.0f, 1.0f);
                        float bh = 0.032f + 0.048f * (float)((b % 3 == 1) ? 1.0f : 0.55f);
                        if (bf > 0.22f && bf < 0.78f && fabsf(ny - 0.02f) < bh) {
                            cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.96f;
                        }
                    }
                } else if (f->mouth == 6) { /* Dragon / Oni Grin */
                    float arc = fabsf(hypotf(px / 0.28f, (ny - 0.02f) / 0.14f) - 1.0f);
                    if (ny > 0.04f && arc < 0.22f && ax < 0.28f) { cr = 248; cg = 248; cb = 255; lum = 0.95f; reg = 2; }
                }
            }

            cell[0] = (uint8_t)clampf(cr, 0, 255);
            cell[1] = (uint8_t)clampf(cg, 0, 255);
            cell[2] = (uint8_t)clampf(cb, 0, 255);
            cell[3] = (uint8_t)clampf(alpha * 255.0f, 0, 255);
            cell[4] = (uint8_t)reg;
            cell[5] = (uint8_t)clampf(lum * 255.0f, 0, 255);
        }
    }
}

/* ==================== LIVING IMAGE FORGE (ZERO CAT ASSUMPTIONS!) ==================== */

static void forge_bake_image(ForgeState *f) {
    if (!f->img_rgba || f->img_w < 8 || f->img_h < 8) {
        memset(f->cells, 0, sizeof(f->cells));
        return;
    }

    uint8_t rgba[FORGE_CELLS * 4];
    float base_sc = fminf((float)(FORGE_W - 6) / (float)f->img_w, (float)(FORGE_H - 4) / (float)f->img_h) * clampf(f->img_zoom, 0.6f, 1.8f);
    float cx_dst = (float)FORGE_W * (0.5f + f->img_pan_x);
    float cy_dst = (float)FORGE_H * (0.5f + f->img_pan_y);
    memset(rgba, 0, sizeof(rgba));

    bool has_real_alpha = false;
    int bx0 = FORGE_W, by0 = FORGE_H, bx1 = -1, by1 = -1;
    for (int y = 0; y < FORGE_H; y++) {
        float sy_f = ((float)y - cy_dst) / base_sc + (float)f->img_h * 0.5f;
        int sy = (int)floorf(sy_f);
        if (sy < 0 || sy >= f->img_h) continue;
        for (int x = 0; x < FORGE_W; x++) {
            float sx_f = ((float)x - cx_dst) / base_sc + (float)f->img_w * 0.5f;
            int sx = (int)floorf(sx_f);
            if (sx < 0 || sx >= f->img_w) continue;
            if (f->img_flip_x) sx = f->img_w - 1 - sx;
            const uint8_t *sp = f->img_rgba + ((size_t)sy * (size_t)f->img_w + (size_t)sx) * 4u;
            uint8_t *dp = rgba + ((size_t)y * FORGE_W + (size_t)x) * 4u;
            dp[0] = sp[0]; dp[1] = sp[1]; dp[2] = sp[2]; dp[3] = sp[3];
            if (sp[3] < 235) has_real_alpha = true;
            if (x < bx0) bx0 = x;
            if (x > bx1) bx1 = x;
            if (y < by0) by0 = y;
            if (y > by1) by1 = y;
        }
    }
    if (bx1 < bx0 || by1 < by0) { memset(f->cells, 0, sizeof(f->cells)); return; }

    float lum_map[FORGE_CELLS];
    float edge_map[FORGE_CELLS];
    for (int i = 0; i < FORGE_CELLS; i++) {
        const uint8_t *p = rgba + i * 4;
        lum_map[i] = p[3] ? (0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2]) / 255.0f : 0.0f;
    }
    memset(edge_map, 0, sizeof(edge_map));
    for (int y = 1; y < FORGE_H - 1; y++) {
        for (int x = 1; x < FORGE_W - 1; x++) {
            int i = y * FORGE_W + x;
            float gx = -lum_map[i - FORGE_W - 1] + lum_map[i - FORGE_W + 1]
                     - 2.0f * lum_map[i - 1] + 2.0f * lum_map[i + 1]
                     - lum_map[i + FORGE_W - 1] + lum_map[i + FORGE_W + 1];
            float gy = -lum_map[i - FORGE_W - 1] - 2.0f * lum_map[i - FORGE_W] - lum_map[i - FORGE_W + 1]
                     + lum_map[i + FORGE_W - 1] + 2.0f * lum_map[i + FORGE_W] + lum_map[i + FORGE_W + 1];
            edge_map[i] = clamp01(hypotf(gx, gy) * 1.65f);
        }
    }

    uint8_t bg_mask[FORGE_CELLS];
    memset(bg_mask, 0, sizeof(bg_mask));
    if (f->img_extract == 0 && !has_real_alpha && f->cutout_thresh > 0.02f) {
        float sr = 0, sg = 0, sb = 0; int sc = 0;
        for (int x = bx0; x <= bx1; x++) {
            int i1 = by0 * FORGE_W + x, i2 = by1 * FORGE_W + x;
            sr += rgba[i1*4] + rgba[i2*4]; sg += rgba[i1*4+1] + rgba[i2*4+1]; sb += rgba[i1*4+2] + rgba[i2*4+2]; sc += 2;
        }
        for (int y = by0; y <= by1; y++) {
            int i1 = y * FORGE_W + bx0, i2 = y * FORGE_W + bx1;
            sr += rgba[i1*4] + rgba[i2*4]; sg += rgba[i1*4+1] + rgba[i2*4+1]; sb += rgba[i1*4+2] + rgba[i2*4+2]; sc += 2;
        }
        float bgr = sr / (float)(sc > 0 ? sc : 1);
        float bgg = sg / (float)(sc > 0 ? sc : 1);
        float bgb = sb / (float)(sc > 0 ? sc : 1);
        float thr = f->cutout_thresh * 442.0f;

        int queue[FORGE_CELLS];
        int qh = 0, qt = 0;
        for (int y = by0; y <= by1; y++) {
            for (int x = bx0; x <= bx1; x++) {
                if (x != bx0 && x != bx1 && y != by0 && y != by1) continue;
                int idx = y * FORGE_W + x;
                const uint8_t *p = rgba + idx * 4;
                float dr = (float)p[0] - bgr, dg = (float)p[1] - bgg, db = (float)p[2] - bgb;
                if (sqrtf(dr*dr + dg*dg + db*db) <= thr * 1.15f) {
                    bg_mask[idx] = 1; queue[qt++] = idx;
                }
            }
        }
        while (qh < qt) {
            int idx = queue[qh++];
            int cx = idx % FORGE_W, cy = idx / FORGE_W;
            const int dx[4] = {-1, 1, 0, 0}, dy[4] = {0, 0, -1, 1};
            for (int d = 0; d < 4; d++) {
                int nx = cx + dx[d], ny = cy + dy[d];
                if (nx < bx0 || nx > bx1 || ny < by0 || ny > by1) continue;
                int ni = ny * FORGE_W + nx;
                if (bg_mask[ni]) continue;
                const uint8_t *p = rgba + ni * 4;
                float dr = (float)p[0] - bgr, dg = (float)p[1] - bgg, db = (float)p[2] - bgb;
                if (sqrtf(dr*dr + dg*dg + db*db) <= thr && edge_map[ni] < 0.42f) {
                    bg_mask[ni] = 1; queue[qt++] = ni;
                }
            }
        }
    }

    float bw_f = (float)(bx1 - bx0 + 1) * 0.5f;
    float bh_f = (float)(by1 - by0 + 1) * 0.5f;
    float bcx = (float)(bx0 + bx1) * 0.5f;
    float bcy = (float)(by0 + by1) * 0.5f;
    float gr_c = (float)((f->col_glow >> 16) & 255), gg_c = (float)((f->col_glow >> 8) & 255), gb_c = (float)(f->col_glow & 255);
    float br_c = (float)((f->col_body >> 16) & 255), bg_c = (float)((f->col_body >> 8) & 255), bb_c = (float)(f->col_body & 255);

    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W; x++) {
            int idx = y * FORGE_W + x;
            const uint8_t *p = rgba + idx * 4;
            uint8_t *c = f->cells + idx * 6;
            if (p[3] < 20) { c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0; continue; }

            float rr = (float)p[0], gg = (float)p[1], bb = (float)p[2];
            float raw_l = lum_map[idx];
            float edge = edge_map[idx];
            float lum = clamp01((raw_l - 0.5f) * f->img_contrast + 0.5f);
            float a = (float)p[3] / 255.0f;

            if (f->img_extract == 0) {
                if (bg_mask[idx]) a = 0.0f;
            } else if (f->img_extract == 1) {
                float ink = clamp01((edge - f->cutout_thresh * 0.65f) * 2.4f);
                a *= ink;
                lum = clamp01(0.30f + 0.70f * ink);
            } else if (f->img_extract == 2) {
                float cut = f->cutout_thresh * 0.85f;
                a *= smoothf((raw_l - cut) / 0.16f);
                lum = clamp01(lum * 1.15f);
            } else {
                float dx = ((float)x - bcx) / (bw_f > 1.0f ? bw_f : 1.0f);
                float dy = ((float)y - bcy) / (bh_f > 1.0f ? bh_f : 1.0f);
                float edge_d = fmaxf(fabsf(dx), fabsf(dy));
                a *= (1.0f - smoothf((edge_d - (1.0f - f->cutout_thresh * 0.6f)) / 0.25f));
            }

            if (a < 0.04f) { c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0; continue; }

            int reg = 0;
            if (f->img_style == 2) {
                float ek = clamp01(edge * 1.45f);
                rr = mixf(rr * 0.35f, gr_c, ek);
                gg = mixf(gg * 0.35f, gg_c, ek);
                bb = mixf(bb * 0.35f, gb_c, ek);
                lum = clamp01(0.28f + 0.72f * fmaxf(ek, lum * 0.55f));
                if (ek > 0.38f) reg = 1;
            } else if (f->img_style == 3) {
                rr = mixf(br_c, gr_c, lum);
                gg = mixf(bg_c, gg_c, lum);
                bb = mixf(bb_c, gb_c, lum);
                reg = lum > 0.62f ? 1 : 0;
            } else {
                if (lum > 0.70f || edge > 0.55f) reg = 1;
                else if (lum > 0.42f) reg = 2;
            }

            c[0] = (uint8_t)clampf(rr, 0, 255);
            c[1] = (uint8_t)clampf(gg, 0, 255);
            c[2] = (uint8_t)clampf(bb, 0, 255);
            c[3] = (uint8_t)clampf(a * 255.0f, 0, 255);
            c[4] = (uint8_t)reg;
            c[5] = (uint8_t)clampf((0.18f + 0.82f * lum) * 255.0f, 0, 255);
        }
    }
}

/* ==================== PRO ARTIST PAINT STUDIO ENGINE ==================== */

static inline uint8_t forge_calc_cell_lum(uint8_t r, uint8_t g, uint8_t b) {
    float l = 0.299f * (float)r + 0.587f * (float)g + 0.114f * (float)b;
    /* Keep ASCII glyph density vibrant (112..255) so painted RGB colors stay rich & faithful in Live ASCII */
    return (uint8_t)clampf(112.0f + l * 0.56f, 112.0f, 255.0f);
}

static inline uint8_t forge_auto_region(uint8_t r, uint8_t g, uint8_t b) {
    float rf = (float)r / 255.0f, gf = (float)g / 255.0f, bf = (float)b / 255.0f;
    float mx = fmaxf(rf, fmaxf(gf, bf));
    float mn = fminf(rf, fminf(gf, bf));
    float sat = (mx > 0.01f) ? ((mx - mn) / mx) : 0.0f;
    if (mx > 0.72f && sat > 0.55f) return 1; /* vivid neon/glow accent */
    if (mx > 0.76f && sat <= 0.35f) return 2; /* crisp light highlight/mark */
    return 0; /* body */
}

static int forge_sym_coords_f(int sym_mode, float gx, float gy, float out_x[4], float out_y[4]) {
    float mx = (float)(FORGE_W - 1) - gx;
    float my = (float)(FORGE_H - 1) - gy;
    out_x[0] = gx; out_y[0] = gy;
    if (sym_mode == 1) { out_x[1] = mx; out_y[1] = gy; return 2; }
    if (sym_mode == 2) { out_x[1] = gx; out_y[1] = my; return 2; }
    if (sym_mode == 3) {
        out_x[1] = mx; out_y[1] = gy;
        out_x[2] = gx; out_y[2] = my;
        out_x[3] = mx; out_y[3] = my;
        return 4;
    }
    return 1;
}

static inline void forge_blend_cell_rgb(uint8_t *c, float sr, float sg, float sb, float st, bool alpha_lock) {
    if (st <= 0.002f) return;
    if (alpha_lock && c[3] < 4) return;
    if (alpha_lock) {
        float nr = mixf((float)c[0], sr, st);
        float ng = mixf((float)c[1], sg, st);
        float nb = mixf((float)c[2], sb, st);
        c[0] = (uint8_t)clampf(nr, 0.0f, 255.0f);
        c[1] = (uint8_t)clampf(ng, 0.0f, 255.0f);
        c[2] = (uint8_t)clampf(nb, 0.0f, 255.0f);
        c[4] = forge_auto_region(c[0], c[1], c[2]);
        c[5] = forge_calc_cell_lum(c[0], c[1], c[2]);
        return;
    }
    float da = (float)c[3] / 255.0f;
    float oa = st + da * (1.0f - st);
    if (oa < 0.004f) return;
    float inv_oa = 1.0f / oa;
    float nr = (sr * st + (float)c[0] * da * (1.0f - st)) * inv_oa;
    float ng = (sg * st + (float)c[1] * da * (1.0f - st)) * inv_oa;
    float nb = (sb * st + (float)c[2] * da * (1.0f - st)) * inv_oa;
    c[0] = (uint8_t)clampf(nr, 0.0f, 255.0f);
    c[1] = (uint8_t)clampf(ng, 0.0f, 255.0f);
    c[2] = (uint8_t)clampf(nb, 0.0f, 255.0f);
    c[3] = (uint8_t)clampf(oa * 255.0f, 0.0f, 255.0f);
    c[4] = forge_auto_region(c[0], c[1], c[2]);
    c[5] = forge_calc_cell_lum(c[0], c[1], c[2]);
}

static void forge_paint_dab_f(ForgeState *f, float gx, float gy, int tool) {
    float rad = clampf(f->brush_rad, 0.8f, 14.0f);
    float op = clampf(f->brush_opacity, 0.08f, 1.0f);
    float hard = clampf(f->brush_hardness, 0.0f, 1.0f);
    float sr = (float)((f->paint_color >> 16) & 255u);
    float sg = (float)((f->paint_color >> 8) & 255u);
    float sb = (float)(f->paint_color & 255u);

    float px[4], py[4];
    int passes = forge_sym_coords_f(f->sym_mode, gx, gy, px, py);

    /* For Soften brush, read neighbors from a small local snapshot so smudge is smooth & directional-free */
    uint8_t *soft_snap = NULL;
    if (tool == FTOOL_SHADE && f->shade_mode == 2) {
        soft_snap = (uint8_t *)malloc(FORGE_CELLS * 6u);
        if (soft_snap) memcpy(soft_snap, f->paint_cells, FORGE_CELLS * 6u);
    }

    int irad = (int)ceilf(rad);
    for (int p = 0; p < passes; p++) {
        int x0 = (int)floorf(px[p]) - irad; if (x0 < 0) x0 = 0;
        int x1 = (int)ceilf(px[p])  + irad; if (x1 >= FORGE_W) x1 = FORGE_W - 1;
        int y0 = (int)floorf(py[p]) - irad; if (y0 < 0) y0 = 0;
        int y1 = (int)ceilf(py[p])  + irad; if (y1 >= FORGE_H) y1 = FORGE_H - 1;

        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                float d = hypotf((float)x - px[p], (float)y - py[p]) / rad;
                if (rad <= 1.15f) {
                    if (fabsf((float)x - px[p]) > 0.6f || fabsf((float)y - py[p]) > 0.6f) continue;
                    d = 0.0f;
                } else if (d > 1.0f) continue;

                float fall = 1.0f;
                if (hard < 0.96f) {
                    float edge = hard * 0.88f;
                    fall = (d <= edge) ? 1.0f : (1.0f - smoothf((d - edge) / fmaxf(1.0f - edge, 0.06f)));
                }
                float st = fall * op;
                uint8_t *c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;

                if (tool == FTOOL_ERASER) {
                    if (c[3] == 0) continue;
                    float na = (float)c[3] * (1.0f - st);
                    if (na < 5.0f) { c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0; }
                    else c[3] = (uint8_t)na;
                } else if (tool == FTOOL_SHADE) {
                    if (c[3] < 8) continue; /* never spill outside painted art */
                    if (f->shade_mode == 0) { /* Lighten / Dodge */
                        float k = st * 0.22f;
                        c[0] = (uint8_t)clampf((float)c[0] + (255.0f - (float)c[0]) * k + 10.0f * k, 0.0f, 255.0f);
                        c[1] = (uint8_t)clampf((float)c[1] + (255.0f - (float)c[1]) * k + 8.0f * k,  0.0f, 255.0f);
                        c[2] = (uint8_t)clampf((float)c[2] + (255.0f - (float)c[2]) * k + 6.0f * k,  0.0f, 255.0f);
                        c[5] = forge_calc_cell_lum(c[0], c[1], c[2]);
                    } else if (f->shade_mode == 1) { /* Darken / Burn */
                        float k = 1.0f - st * 0.18f;
                        c[0] = (uint8_t)clampf((float)c[0] * k, 12.0f, 255.0f);
                        c[1] = (uint8_t)clampf((float)c[1] * k, 12.0f, 255.0f);
                        c[2] = (uint8_t)clampf((float)c[2] * k, 14.0f, 255.0f);
                        c[5] = forge_calc_cell_lum(c[0], c[1], c[2]);
                    } else if (soft_snap) { /* Soften / Blend */
                        float ar = 0, ag = 0, ab = 0, aw = 0;
                        for (int oy = -1; oy <= 1; oy++) {
                            int ny = y + oy; if (ny < 0 || ny >= FORGE_H) continue;
                            for (int ox = -1; ox <= 1; ox++) {
                                int nx = x + ox; if (nx < 0 || nx >= FORGE_W) continue;
                                const uint8_t *nc = soft_snap + ((size_t)ny * FORGE_W + (size_t)nx) * 6u;
                                if (nc[3] < 8) continue;
                                float w = (ox == 0 && oy == 0) ? 2.0f : 1.0f;
                                ar += (float)nc[0] * w; ag += (float)nc[1] * w; ab += (float)nc[2] * w; aw += w;
                            }
                        }
                        if (aw > 0.0f) {
                            float k = st * 0.42f;
                            c[0] = (uint8_t)clampf(mixf((float)c[0], ar / aw, k), 0.0f, 255.0f);
                            c[1] = (uint8_t)clampf(mixf((float)c[1], ag / aw, k), 0.0f, 255.0f);
                            c[2] = (uint8_t)clampf(mixf((float)c[2], ab / aw, k), 0.0f, 255.0f);
                            c[5] = forge_calc_cell_lum(c[0], c[1], c[2]);
                        }
                    }
                } else { /* Brush */
                    forge_blend_cell_rgb(c, sr, sg, sb, st, f->alpha_lock);
                }
            }
        }
    }
    free(soft_snap);
    f->dirty = true;
}

static void forge_stroke_segment(ForgeState *f, float x0, float y0, float x1, float y1, int tool) {
    float dist = hypotf(x1 - x0, y1 - y0);
    float step = fmaxf(0.45f, f->brush_rad * 0.28f);
    int n = (int)ceilf(dist / step);
    if (n < 1) n = 1;
    if (n > 256) n = 256;
    for (int s = 1; s <= n; s++) {
        float k = (float)s / (float)n;
        forge_paint_dab_f(f, x0 + (x1 - x0) * k, y0 + (y1 - y0) * k, tool);
    }
}

static void forge_flood_fill_single(ForgeState *f, int sx, int sy) {
    if (sx < 0 || sx >= FORGE_W || sy < 0 || sy >= FORGE_H) return;
    const uint8_t *seed = f->paint_cells + ((size_t)sy * FORGE_W + (size_t)sx) * 6u;
    uint8_t tr = seed[0], tg = seed[1], tb = seed[2], ta = seed[3];
    if (f->alpha_lock && ta < 16) return;

    float sr = (float)((f->paint_color >> 16) & 255u);
    float sg = (float)((f->paint_color >> 8) & 255u);
    float sb = (float)(f->paint_color & 255u);
    float op = clampf(f->brush_opacity, 0.15f, 1.0f);

    if (ta >= 245 && op >= 0.99f &&
        abs((int)tr - (int)sr) <= 3 && abs((int)tg - (int)sg) <= 3 && abs((int)tb - (int)sb) <= 3) {
        return;
    }

    int *queue = (int *)malloc((size_t)FORGE_CELLS * sizeof(int));
    uint8_t *vis = (uint8_t *)calloc((size_t)FORGE_CELLS, 1u);
    if (!queue || !vis) { free(queue); free(vis); return; }

    bool fill_empty = (ta < 24);
    int qh = 0, qt = 0;
    int start_idx = sy * FORGE_W + sx;
    vis[start_idx] = 1;
    queue[qt++] = start_idx;

    while (qh < qt) {
        int idx = queue[qh++];
        uint8_t *c = f->paint_cells + (size_t)idx * 6u;
        forge_blend_cell_rgb(c, sr, sg, sb, op, f->alpha_lock);

        int cx = idx % FORGE_W, cy = idx / FORGE_W;
        const int dx[4] = {-1, 1, 0, 0}, dy[4] = {0, 0, -1, 1};
        for (int d = 0; d < 4; d++) {
            int nx = cx + dx[d], ny = cy + dy[d];
            if (nx < 0 || nx >= FORGE_W || ny < 0 || ny >= FORGE_H) continue;
            int ni = ny * FORGE_W + nx;
            if (vis[ni]) continue;
            const uint8_t *nc = f->paint_cells + (size_t)ni * 6u;
            bool match = false;
            if (fill_empty) {
                match = (nc[3] < 24);
            } else if (nc[3] >= 16) {
                int diff = abs((int)nc[0] - (int)tr) + abs((int)nc[1] - (int)tg) + abs((int)nc[2] - (int)tb);
                match = (diff <= 88);
            }
            if (match) { vis[ni] = 1; queue[qt++] = ni; }
        }
    }
    free(queue);
    free(vis);
    f->dirty = true;
}

static void forge_flood_fill(ForgeState *f, int gx, int gy) {
    float px[4], py[4];
    int passes = forge_sym_coords_f(f->sym_mode, (float)gx, (float)gy, px, py);
    for (int p = 0; p < passes; p++) {
        forge_flood_fill_single(f, (int)lrintf(px[p]), (int)lrintf(py[p]));
    }
}

static void forge_constrain_shape(int tool, int x0, int y0, int *x1, int *y1, bool shift) {
    if (!shift) return;
    int dx = *x1 - x0, dy = *y1 - y0;
    if (tool == FTOOL_LINE) {
        float ang = atan2f((float)dy, (float)dx);
        float snap = floorf((ang + (float)M_PI / 8.0f) / ((float)M_PI / 4.0f)) * ((float)M_PI / 4.0f);
        float len = hypotf((float)dx, (float)dy);
        *x1 = x0 + (int)lrintf(cosf(snap) * len);
        *y1 = y0 + (int)lrintf(sinf(snap) * len);
    } else {
        int m = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
        *x1 = x0 + (dx >= 0 ? m : -m);
        *y1 = y0 + (dy >= 0 ? m : -m);
    }
}

static void forge_commit_shape(ForgeState *f, int x0, int y0, int x1, int y1, int tool, bool shift) {
    forge_constrain_shape(tool, x0, y0, &x1, &y1, shift);
    float sr = (float)((f->paint_color >> 16) & 255u);
    float sg = (float)((f->paint_color >> 8) & 255u);
    float sb = (float)(f->paint_color & 255u);
    float op = clampf(f->brush_opacity, 0.10f, 1.0f);

    if (tool == FTOOL_LINE) {
        forge_paint_dab_f(f, (float)x0, (float)y0, FTOOL_BRUSH);
        forge_stroke_segment(f, (float)x0, (float)y0, (float)x1, (float)y1, FTOOL_BRUSH);
        return;
    }

    int minx = x0 < x1 ? x0 : x1, maxx = x0 > x1 ? x0 : x1;
    int miny = y0 < y1 ? y0 : y1, maxy = y0 > y1 ? y0 : y1;

    if (tool == FTOOL_BOX) {
        if (f->shape_filled) {
            for (int y = miny; y <= maxy; y++) {
                for (int x = minx; x <= maxx; x++) {
                    float px[4], py[4];
                    int passes = forge_sym_coords_f(f->sym_mode, (float)x, (float)y, px, py);
                    for (int p = 0; p < passes; p++) {
                        int tx = (int)lrintf(px[p]), ty = (int)lrintf(py[p]);
                        if (tx >= 0 && tx < FORGE_W && ty >= 0 && ty < FORGE_H) {
                            forge_blend_cell_rgb(f->paint_cells + ((size_t)ty * FORGE_W + (size_t)tx) * 6u,
                                                 sr, sg, sb, op, f->alpha_lock);
                        }
                    }
                }
            }
            f->dirty = true;
        } else {
            forge_stroke_segment(f, (float)minx, (float)miny, (float)maxx, (float)miny, FTOOL_BRUSH);
            forge_stroke_segment(f, (float)maxx, (float)miny, (float)maxx, (float)maxy, FTOOL_BRUSH);
            forge_stroke_segment(f, (float)maxx, (float)maxy, (float)minx, (float)maxy, FTOOL_BRUSH);
            forge_stroke_segment(f, (float)minx, (float)maxy, (float)minx, (float)miny, FTOOL_BRUSH);
        }
        return;
    }

    if (tool == FTOOL_OVAL) {
        float cx = (float)(minx + maxx) * 0.5f;
        float cy = (float)(miny + maxy) * 0.5f;
        float rx = fmaxf((float)(maxx - minx) * 0.5f, 0.6f);
        float ry = fmaxf((float)(maxy - miny) * 0.5f, 0.6f);
        if (f->shape_filled) {
            int bx0 = minx - 1; if (bx0 < 0) bx0 = 0;
            int bx1 = maxx + 1; if (bx1 >= FORGE_W) bx1 = FORGE_W - 1;
            int by0 = miny - 1; if (by0 < 0) by0 = 0;
            int by1 = maxy + 1; if (by1 >= FORGE_H) by1 = FORGE_H - 1;
            for (int y = by0; y <= by1; y++) {
                float ny = ((float)y - cy) / ry;
                for (int x = bx0; x <= bx1; x++) {
                    float nx = ((float)x - cx) / rx;
                    float r2 = nx * nx + ny * ny;
                    if (r2 > 1.06f) continue;
                    float edge = (r2 <= 0.90f) ? 1.0f : (1.0f - smoothf((r2 - 0.90f) / 0.16f));
                    float px[4], py[4];
                    int passes = forge_sym_coords_f(f->sym_mode, (float)x, (float)y, px, py);
                    for (int p = 0; p < passes; p++) {
                        int tx = (int)lrintf(px[p]), ty = (int)lrintf(py[p]);
                        if (tx >= 0 && tx < FORGE_W && ty >= 0 && ty < FORGE_H) {
                            forge_blend_cell_rgb(f->paint_cells + ((size_t)ty * FORGE_W + (size_t)tx) * 6u,
                                                 sr, sg, sb, op * edge, f->alpha_lock);
                        }
                    }
                }
            }
            f->dirty = true;
        } else {
            int segs = 72;
            float ox = cx + rx, oy = cy;
            for (int s = 1; s <= segs; s++) {
                float a = (float)s * (2.0f * (float)M_PI / (float)segs);
                float nx = cx + cosf(a) * rx, ny = cy + sinf(a) * ry;
                forge_stroke_segment(f, ox, oy, nx, ny, FTOOL_BRUSH);
                ox = nx; oy = ny;
            }
        }
    }
}

static void forge_pick_color_at(ForgeState *f, int gx, int gy) {
    if (gx < 0 || gx >= FORGE_W || gy < 0 || gy >= FORGE_H) return;
    const uint8_t *c = f->paint_cells + ((size_t)gy * FORGE_W + (size_t)gx) * 6u;
    if (c[3] < 8) return;
    uint32_t rgb = ((uint32_t)c[0] << 16) | ((uint32_t)c[1] << 8) | (uint32_t)c[2];
    forge_set_paint_rgb(f, rgb);
}

/* Render ANY of the 45 built-in companions straight onto the editable Paint canvas at crisp full color! */
static void forge_load_builtin_to_paint(ForgeState *f, Engine *prev_eng, int style_idx, int variant) {
    int st = (style_idx >= 0 && style_idx < NUM_CAT_STYLES) ? style_idx : 0;
    Config saved_cfg = prev_eng->cfg;
    bool saved_valid = prev_eng->cchar.valid;

    Config tc;
    set_default_config(&tc);
    tc.cat_mode = true;
    tc.cat_style = st;
    tc.variant = (variant >= 0 && variant < NUM_EYES) ? variant : 10;
    tc.custom_char_id[0] = '\0';

    prev_eng->blink_start = -5000.0;
    prev_eng->next_blink = 999999.0;
    prev_eng->lid = 0.0f;
    prev_eng->yaw = 0.0f;
    prev_eng->pitch = 0.0f;
    prev_eng->target_x = 0.0f;
    prev_eng->target_y = 0.0f;
    prev_eng->bob_y = 0.0f;
    prev_eng->vibe_lvl = prev_eng->vibe_bass = prev_eng->vibe_beat = 0.0f;
    prev_eng->last_t = 4184.0;
    apply_config_to_engine(prev_eng, &tc, 4200.0);
    render_eye_frame(prev_eng, 4200.0);

    forge_push_undo(f);
    memset(f->paint_cells, 0, sizeof(f->paint_cells));

    /* Sample eye_buf + cell_alpha into 128x88 cells using peak-boosted sampling so ASCII gaps never dim the art! */
    for (int y = 0; y < FORGE_H; y++) {
        float v = ((float)y + 0.5f) / (float)FORGE_H;
        int cy_a = (int)(v * (float)ROWS);
        if (cy_a < 0) cy_a = 0; else if (cy_a >= ROWS) cy_a = ROWS - 1;
        int ey0 = (int)((float)y * (float)EYE_H / (float)FORGE_H);
        int ey1 = (int)((float)(y + 1) * (float)EYE_H / (float)FORGE_H);
        if (ey1 <= ey0) ey1 = ey0 + 1;
        if (ey1 > EYE_H) ey1 = EYE_H;

        for (int x = 0; x < FORGE_W; x++) {
            float u = ((float)x + 0.5f) / (float)FORGE_W;
            int cx_a = (int)(u * (float)COLS);
            if (cx_a < 0) cx_a = 0; else if (cx_a >= COLS) cx_a = COLS - 1;
            uint8_t ca = prev_eng->cell_alpha[cy_a * COLS + cx_a];
            if (ca < 18) continue;

            int ex0 = (int)((float)x * (float)EYE_W / (float)FORGE_W);
            int ex1 = (int)((float)(x + 1) * (float)EYE_W / (float)FORGE_W);
            if (ex1 <= ex0) ex1 = ex0 + 1;
            if (ex1 > EYE_W) ex1 = EYE_W;

            uint32_t mr = 0, mg = 0, mb = 0;
            for (int sy = ey0; sy < ey1; sy++) {
                const uint32_t *row = prev_eng->eye_buf + (size_t)sy * EYE_W;
                for (int sx = ex0; sx < ex1; sx++) {
                    uint32_t p = row[sx];
                    uint32_t r = (p >> 16) & 255u, g = (p >> 8) & 255u, b = p & 255u;
                    if (r > mr) mr = r;
                    if (g > mg) mg = g;
                    if (b > mb) mb = b;
                }
            }
            /* Use crisp peak-ink color per cell so loaded companions stay bright & vibrant in Paint AND Live ASCII */
            uint8_t rr = (uint8_t)clampf((float)mr * 1.15f, 0.0f, 255.0f);
            uint8_t gg = (uint8_t)clampf((float)mg * 1.15f, 0.0f, 255.0f);
            uint8_t bb = (uint8_t)clampf((float)mb * 1.15f, 0.0f, 255.0f);
            uint8_t *c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            c[0] = rr; c[1] = gg; c[2] = bb;
            c[3] = ca;
            c[4] = forge_auto_region(rr, gg, bb);
            c[5] = forge_calc_cell_lum(rr, gg, bb);
        }
    }

    prev_eng->cchar.valid = saved_valid;
    saved_cfg.cat_style = -1;
    saved_cfg.custom_char_id[0] = '\0';
    apply_config_to_engine(prev_eng, &saved_cfg, 4200.0);

    f->color_mode = 1; /* Full RGB so the painted artwork preserves every color */
    f->eye_count = 0;  /* Companion already has its own drawn eyes; user can add Living Eyes anytime */
    f->trace_style = st;
    f->dirty = true;
}

static void forge_canvas_auto_outline(ForgeState *f) {
    uint8_t *copy = (uint8_t *)malloc(FORGE_CELLS * 6u);
    if (!copy) return;
    forge_push_undo(f);
    memcpy(copy, f->paint_cells, FORGE_CELLS * 6u);
    uint8_t or_c = (uint8_t)((f->paint_color_alt >> 16) & 255u);
    uint8_t og_c = (uint8_t)((f->paint_color_alt >> 8) & 255u);
    uint8_t ob_c = (uint8_t)(f->paint_color_alt & 255u);
    uint8_t oreg = forge_auto_region(or_c, og_c, ob_c);
    uint8_t olum = forge_calc_cell_lum(or_c, og_c, ob_c);
    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W; x++) {
            uint8_t *c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            if (c[3] >= 40) continue;
            bool touch = false;
            for (int dy = -1; dy <= 1 && !touch; dy++) {
                int ny = y + dy; if (ny < 0 || ny >= FORGE_H) continue;
                for (int dx = -1; dx <= 1 && !touch; dx++) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = x + dx; if (nx < 0 || nx >= FORGE_W) continue;
                    if (copy[((size_t)ny * FORGE_W + (size_t)nx) * 6u + 3u] >= 90) touch = true;
                }
            }
            if (touch) {
                c[0] = or_c; c[1] = og_c; c[2] = ob_c; c[3] = 235; c[4] = oreg; c[5] = olum;
            }
        }
    }
    free(copy);
    f->dirty = true;
}

static void forge_canvas_flip_h(ForgeState *f) {
    forge_push_undo(f);
    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W / 2; x++) {
            uint8_t *a = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            uint8_t *b = f->paint_cells + ((size_t)y * FORGE_W + (size_t)(FORGE_W - 1 - x)) * 6u;
            uint8_t tmp[6];
            memcpy(tmp, a, 6); memcpy(a, b, 6); memcpy(b, tmp, 6);
        }
    }
    f->dirty = true;
}

static void forge_canvas_center(ForgeState *f) {
    int minx = FORGE_W, maxx = -1, miny = FORGE_H, maxy = -1;
    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W; x++) {
            if (f->paint_cells[((size_t)y * FORGE_W + (size_t)x) * 6u + 3u] >= 16) {
                if (x < minx) minx = x;
                if (x > maxx) maxx = x;
                if (y < miny) miny = y;
                if (y > maxy) maxy = y;
            }
        }
    }
    if (maxx < minx || maxy < miny) return;
    int dx = (FORGE_W / 2) - ((minx + maxx) / 2);
    int dy = (FORGE_H / 2) - ((miny + maxy) / 2);
    if (dx == 0 && dy == 0) return;
    uint8_t *copy = (uint8_t *)calloc(FORGE_CELLS, 6u);
    if (!copy) return;
    forge_push_undo(f);
    for (int y = 0; y < FORGE_H; y++) {
        int ny = y + dy; if (ny < 0 || ny >= FORGE_H) continue;
        for (int x = 0; x < FORGE_W; x++) {
            int nx = x + dx; if (nx < 0 || nx >= FORGE_W) continue;
            memcpy(copy + ((size_t)ny * FORGE_W + (size_t)nx) * 6u,
                   f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u, 6u);
        }
    }
    memcpy(f->paint_cells, copy, FORGE_CELLS * 6u);
    free(copy);
    f->dirty = true;
}

static bool forge_load_image_path(ForgeState *f, const char *path) {
    size_t flen = 0;
    char *fbuf = ve_read_file_alloc(path, &flen);
    if (!fbuf || flen < 16) { free(fbuf); snprintf(f->img_status, sizeof(f->img_status), "Could not read file"); return false; }
    int w = 0, h = 0, comp = 0;
    unsigned char *rgba = stbi_load_from_memory((const stbi_uc *)fbuf, (int)flen, &w, &h, &comp, 4);
    free(fbuf);
    if (!rgba || w < 8 || h < 8) {
        stbi_image_free(rgba);
        snprintf(f->img_status, sizeof(f->img_status), "Unsupported image format");
        return false;
    }
    free(f->img_rgba);
    f->img_rgba = (uint8_t *)malloc((size_t)w * (size_t)h * 4u);
    if (f->img_rgba) memcpy(f->img_rgba, rgba, (size_t)w * (size_t)h * 4u);
    stbi_image_free(rgba);
    f->img_w = w; f->img_h = h;
    f->mode = 1;
    f->show_guide = false;
    f->img_zoom = 1.0f;
    f->img_pan_x = 0.0f;
    f->img_pan_y = 0.0f;
    f->eye_count = 0;
    f->whiskers = false;
    f->beat_rim = true;
    f->live_parallax = true;
    f->live_wave = true;
    f->live_sparks = true;
    f->color_mode = (f->img_style == 1) ? 0 : 1;

    const char *base = strrchr(path, '/');
    const char *b2 = strrchr(path, '\\');
    if (b2 && (!base || b2 > base)) base = b2;
    snprintf(f->img_status, sizeof(f->img_status), "%s (%dx%d)", base ? base + 1 : path, w, h);
    f->dirty = true;
    return true;
}

static uint8_t forge_pack_flags(const ForgeState *f) {
    return (uint8_t)((f->whiskers ? 1 : 0) |
                     (f->beat_rim ? 2 : 0) |
                     (f->live_parallax ? 4 : 0) |
                     (f->live_wave ? 8 : 0) |
                     (f->live_sparks ? 16 : 0));
}

static void forge_sync_preview(ForgeState *f, Engine *prev_eng) {
    if (!f->dirty) return;
    f->dirty = false;
    if (f->mode == 0) forge_bake_build(f);
    else if (f->mode == 1) forge_bake_image(f);
    else memcpy(f->cells, f->paint_cells, sizeof(f->cells));

    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W; x++) {
            const uint8_t *c = f->cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            uint32_t bg = (((x >> 2) + (y >> 2)) & 1) ? 0x0E121Bu : 0x090C13u;
            if (c[3] == 0) {
                f->sculpt_fb[(size_t)y * FORGE_W + (size_t)x] = ui_px_opaque(bg);
            } else if (f->mode == 2) {
                /* True 1:1 RGB fidelity on the Paint canvas so colors match swatches & eyedropper exactly */
                uint32_t col = ((uint32_t)c[0] << 16) | ((uint32_t)c[1] << 8) | (uint32_t)c[2];
                f->sculpt_fb[(size_t)y * FORGE_W + (size_t)x] = ui_blend_rgb(ui_px_opaque(bg), col, c[3]);
            } else {
                float lum = 0.45f + 0.55f * ((float)c[5] / 255.0f);
                uint32_t rr = (uint32_t)clampf((float)c[0] * lum, 0, 255);
                uint32_t gg = (uint32_t)clampf((float)c[1] * lum, 0, 255);
                uint32_t bb = (uint32_t)clampf((float)c[2] * lum, 0, 255);
                f->sculpt_fb[(size_t)y * FORGE_W + (size_t)x] = ui_blend_rgb(ui_px_opaque(bg), (rr << 16) | (gg << 8) | bb, c[3]);
            }
        }
    }

    if (!prev_eng->cchar.cells || prev_eng->cchar.w != FORGE_W || prev_eng->cchar.h != FORGE_H) {
        free(prev_eng->cchar.cells);
        prev_eng->cchar.cells = (uint8_t *)malloc(FORGE_CELLS * 6u);
        prev_eng->cchar.w = FORGE_W;
        prev_eng->cchar.h = FORGE_H;
    }
    if (prev_eng->cchar.cells) {
        memcpy(prev_eng->cchar.cells, f->cells, FORGE_CELLS * 6u);
        prev_eng->cchar.color_mode = (uint8_t)f->color_mode;
        prev_eng->cchar.eye_count  = (uint8_t)f->eye_count;
        prev_eng->cchar.eye_shape  = (uint8_t)f->eye_shape;
        prev_eng->cchar.flags      = forge_pack_flags(f);
        prev_eng->cchar.eye_x[0]   = (f->eye_x[0] - 0.50f) * 1.646f;
        prev_eng->cchar.eye_y[0]   = (f->eye_y[0] - 0.50f);
        prev_eng->cchar.eye_x[1]   = (f->eye_x[1] - 0.50f) * 1.646f;
        prev_eng->cchar.eye_y[1]   = (f->eye_y[1] - 0.50f);
        prev_eng->cchar.eye_w      = f->eye_w;
        prev_eng->cchar.eye_h      = f->eye_h;
        prev_eng->cchar.eye_tilt   = f->eye_tilt;
        prev_eng->cchar.valid      = true;
        prev_eng->cfg.cat_style    = -1;
        prev_eng->cfg.custom_char_id[0] = '\0';
    }
}

static bool forge_save_vgch(ForgeState *f, bool force_new_copy, char *out_id, size_t id_cap) {
    char cid[64];
    if (!force_new_copy && f->edit_id[0]) {
        snprintf(cid, sizeof(cid), "%s", f->edit_id);
    } else {
        snprintf(cid, sizeof(cid), "c_%lu", (unsigned long)time(NULL) ^ (unsigned long)(now_ms()));
    }
    size_t total = 64u + (size_t)FORGE_CELLS * 6u;
    uint8_t *buf = (uint8_t *)calloc(1, total);
    if (!buf) return false;
    buf[0]='V'; buf[1]='G'; buf[2]='C'; buf[3]='H';
    buf[4]=(uint8_t)(FORGE_W & 255); buf[5]=(uint8_t)((FORGE_W >> 8) & 255);
    buf[6]=(uint8_t)(FORGE_H & 255); buf[7]=(uint8_t)((FORGE_H >> 8) & 255);
    buf[8]=(uint8_t)f->color_mode;
    buf[9]=(uint8_t)f->eye_count;
    buf[10]=(uint8_t)f->eye_shape;
    buf[11]=forge_pack_flags(f);
    float ex0 = (f->eye_x[0] - 0.50f) * 1.646f, ey0 = (f->eye_y[0] - 0.50f);
    float ex1 = (f->eye_x[1] - 0.50f) * 1.646f, ey1 = (f->eye_y[1] - 0.50f);
    memcpy(buf + 12, &ex0, 4); memcpy(buf + 16, &ey0, 4);
    memcpy(buf + 20, &ex1, 4); memcpy(buf + 24, &ey1, 4);
    memcpy(buf + 28, &f->eye_w, 4);
    memcpy(buf + 32, &f->eye_h, 4);
    memcpy(buf + 36, &f->eye_tilt, 4);
    memcpy(buf + 64, f->cells, (size_t)FORGE_CELLS * 6u);

    char dp[1150];
    studio_get_char_data_path(cid, dp, sizeof(dp));
    bool ok = ve_write_file_atomic(dp, buf, total);
    free(buf);
    if (ok) {
        studio_upsert_char_index(cid, cid, (uint8_t)f->color_mode, (uint8_t)f->eye_count, (uint8_t)f->eye_shape);
        snprintf(out_id, id_cap, "%s", cid);
    }
    return ok;
}

/* Full-window responsive Character Forge (returns true when user saves) */
static bool forge_draw_modal(UiCtx *u, ForgeState *f, Engine *prev_eng, int variant,
                             double t, char *out_saved_id, size_t out_cap) {
    if (!f->open) return false;
    bool saved = false;

    if (prev_eng->cfg.variant != variant) {
        Config c = prev_eng->cfg;
        c.variant = variant;
        c.cat_style = -1;
        c.custom_char_id[0] = '\0';
        apply_config_to_engine(prev_eng, &c, t);
    }
    forge_sync_preview(f, prev_eng);

    ui_fill_rect(u, 0, 0, u->w, u->h, UCOL_BG_WELL, 255);

    int mw = u->w - 28; if (mw > 1280) mw = 1280;
    int mh = u->h - 28; if (mh > 780) mh = 780;
    int mx = (u->w - mw) / 2;
    int my = (u->h - mh) / 2;

    ui_round_rect(u, mx, my, mw, mh, 14.0f, UCOL_BG_PANEL, 255, UCOL_LINE_STRONG, 255);

    /* Header Bar (62px — bigger, more accessible controls!) */
    int hh = 62;
    ui_fill_rect(u, mx + 1, my + hh, mw - 2, 1, ui_col_line(u), 255);
    ui_text(u, UI_FONT_MD, mx + 20, my + 20, f->edit_id[0] ? "Customize Character" : "Character Forge", UCOL_TEXT, 255);

    const char *modes[3] = { "Build", "From Image", "Paint" };
    int seg_w = 340;
    if (ui_segmented(u, 8000, mx + (mw - seg_w) / 2, my + 12, seg_w, 38, modes, 3, &f->mode)) {
        f->left_scroll = 0.0f;
        f->right_scroll = 0.0f;
        f->show_guide = false;
        f->shape_dragging = false;
        if (f->mode == 2) {
            bool empty = true;
            for (int i = 0; i < FORGE_CELLS; i++) if (f->paint_cells[i * 6 + 3] > 0) { empty = false; break; }
            if (empty) {
                if (f->opened_builtin_style >= 0) {
                    forge_load_builtin_to_paint(f, prev_eng, f->opened_builtin_style, variant);
                } else {
                    memcpy(f->paint_cells, f->cells, sizeof(f->cells));
                    f->color_mode = 1;
                }
            }
        }
        f->dirty = true;
    }

    /* Artist keyboard shortcuts active inside Paint mode */
    if (f->mode == 2) {
        if (u->key_undo) forge_do_undo(f);
        if (u->key_redo) forge_do_redo(f);
        switch (u->key_char) {
            case 'B': f->brush_tool = FTOOL_BRUSH;  break;
            case 'E': f->brush_tool = FTOOL_ERASER; break;
            case 'G': f->brush_tool = FTOOL_FILL;   break;
            case 'I': f->brush_tool = FTOOL_PICKER; break;
            case 'L': f->brush_tool = FTOOL_LINE;   break;
            case 'O': f->brush_tool = FTOOL_OVAL;   break;
            case 'R': f->brush_tool = FTOOL_BOX;    break;
            case 'S': f->brush_tool = FTOOL_SHADE;  break;
            case '[': f->brush_rad = clampf(f->brush_rad - 1.0f, 1.0f, 14.0f); break;
            case ']': f->brush_rad = clampf(f->brush_rad + 1.0f, 1.0f, 14.0f); break;
            case 'X': {
                uint32_t tmp = f->paint_color;
                forge_set_paint_rgb(f, f->paint_color_alt);
                f->paint_color_alt = tmp;
                break;
            }
            case 'M': f->sym_mode = (f->sym_mode + 1) & 3; break;
            case '0': f->paint_zoom = 1.0f; f->paint_pan_x = 0.5f; f->paint_pan_y = 0.5f; break;
            default: break;
        }
    }

    int right_btn_x = mx + mw - 18;
    const char *save_lbl = f->edit_id[0] ? "Save Changes" : "Save & Use";
    int save_w = f->edit_id[0] ? 128 : 116;
    if (ui_btn(u, 8011, right_btn_x - save_w, my + 12, save_w, 38, save_lbl, UI_BTN_PRIMARY, false)) {
        forge_sync_preview(f, prev_eng);
        if (forge_save_vgch(f, false, out_saved_id, out_cap)) { f->open = false; saved = true; }
    }
    right_btn_x -= (save_w + 10);

    if (f->edit_id[0]) {
        if (ui_btn(u, 8012, right_btn_x - 98, my + 12, 98, 38, "Save Copy", UI_BTN_SECONDARY, false)) {
            forge_sync_preview(f, prev_eng);
            if (forge_save_vgch(f, true, out_saved_id, out_cap)) { f->open = false; saved = true; }
        }
        right_btn_x -= 108;
    }
    if (ui_btn(u, 8010, right_btn_x - 84, my + 12, 84, 38, "Cancel", UI_BTN_SECONDARY, false)) {
        f->open = false;
    }

    int body_y = my + hh + 1;
    int body_h = mh - hh - 1;
    int left_w = (u->ui_size == 2) ? 384 : 356;
    int right_w = (u->ui_size == 2) ? 344 : 324;
    if (mw < 1120) { left_w = 304; right_w = 290; }
    int mid_x = mx + left_w;
    int mid_w = mw - left_w - right_w;
    int right_x = mx + mw - right_w;
    int pbtn_h = (u->ui_size == 2) ? 44 : 40;
    int pbtn_step = pbtn_h + 8;

    ui_fill_rect(u, mid_x, body_y, 1, body_h, ui_col_line(u), 255);
    ui_fill_rect(u, right_x, body_y, 1, body_h, ui_col_line(u), 255);

    /* ==================== LEFT SCROLLABLE PANEL ==================== */
    if (ui_in_rect(u, mx, body_y, left_w, body_h) && u->wheel != 0) f->left_scroll -= (float)u->wheel * 42.0f;
    if (f->left_scroll < 0.0f) f->left_scroll = 0.0f;
    if (f->left_scroll > f->left_scroll_max) f->left_scroll = f->left_scroll_max;

    ui_clip_push(u, mx + 1, body_y, left_w - 2, body_h - 1);
    int lx = mx + 16, lw = left_w - 34;
    int start_ly = body_y + 16 - (int)lrintf(f->left_scroll);
    int ly = start_ly;

    static const uint32_t PAL_SW[12] = {
        0xF58634u, 0xD9C29Au, 0xE8EEF8u, 0x67728Au, 0x9B6CE8u, 0xE0485Au,
        0x38BDF8u, 0x8FE64Cu, 0xFACC15u, 0xF472B6u, 0x34D399u, 0x475569u
    };

    if (f->mode == 0) { /* BIG, ACCESSIBLE MODULAR BUILD MODE — CREATURES, MECHA & COSMIC */
        const char *pre[15] = {
            "Cozy Cat", "Coral Axolotl", "Night Owl", "Ember Dragon", "Spirit Kitsune",
            "Retro CRT Bot", "Pulse DJ Bot", "Nova AI Orb", "Aegis Gundam", "Boombox Synth",
            "Ringed Saturn", "Solar Eclipse", "Ember Flame", "Arcane Wizard", "Spectral Skull"
        };

        ui_text(u, UI_FONT_SB, lx, ly, "STARTER TEMPLATE", UCOL_TEXT_SUB, 255);
        ly += 22;
        int cyc_w = lw - 96;
        ui_round_rect(u, lx, ly, cyc_w, 40, 10.0f, UCOL_BG_SURF, 255, ui_col_line_strong(u), 255);
        if (ui_btn(u, 8018, lx + 4, ly + 4, 32, 32, "<", UI_BTN_GHOST, false)) {
            forge_apply_preset(f, f->cur_preset - 1);
        }
        ui_text_center(u, UI_FONT_SB, lx + 38, ly, cyc_w - 76, 40, pre[f->cur_preset % 15], UCOL_TEXT, 255);
        if (ui_btn(u, 8019, lx + cyc_w - 36, ly + 4, 32, 32, ">", UI_BTN_GHOST, false)) {
            forge_apply_preset(f, f->cur_preset + 1);
        }
        if (ui_btn(u, 8020, lx + cyc_w + 8, ly, 88, 40, "Random", UI_BTN_SECONDARY, false)) {
            f->rng = f->rng * 1664525u + 1013904223u;
            f->head_shape = (int)((f->rng >> 4) % 12);
            f->ears_type  = (int)((f->rng >> 9) % 12);
            f->pattern    = (int)((f->rng >> 14) % 8);
            f->mouth      = (int)((f->rng >> 18) % 8);
            f->accessory  = (int)((f->rng >> 22) % 10);
            f->eye_shape  = (int)((f->rng >> 26) % 5);
            f->col_body   = PAL_SW[(f->rng >> 3) % 12];
            f->col_mark   = PAL_SW[(f->rng >> 5) % 12];
            f->col_glow   = PAL_SW[(f->rng >> 7) % 12];
            f->color_mode = 1;
            f->dirty = true;
        }
        ly += 52;

        const char *btabs[4] = { "Shape", "Head", "Face", "Colors" };
        if (ui_segmented(u, 8025, lx, ly, lw, 40, btabs, 4, &f->build_tab)) {
            f->left_scroll = 0.0f;
        }
        ly += 54;

        int bw2 = (lw - 10) / 2;
        if (f->build_tab == 0) { /* SHAPE & PROPORTIONS */
            const char *heads[12] = {
                "Plush Cat", "Fox / Wolf", "Mecha Helm", "CRT Screen",
                "Cosmic Orb", "Night Owl", "Dragon Crest", "Astral Ghost",
                "Ember Flame", "Storm Cloud", "Crystal Spire", "Spectral Skull"
            };
            ui_text(u, UI_FONT_SB, lx, ly, "HEAD SILHOUETTE", UCOL_TEXT_SUB, 255); ly += 24;
            for (int i = 0; i < 12; i++) {
                if (ui_btn(u, 8050 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * pbtn_step, bw2, pbtn_h, heads[i], UI_BTN_ACCENT_OUTLINE, f->head_shape == i)) {
                    f->head_shape = i;
                    f->dirty = true;
                }
            }
            ly += 6 * pbtn_step + 14;

            ui_text(u, UI_FONT_SB, lx, ly, "PROPORTIONS", UCOL_TEXT_SUB, 255); ly += 24;
            ui_round_rect(u, lx, ly, lw, 152, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
            int px = lx + 14, pw_s = lw - 28, py = ly + 16;
            char pv[20];
            ui_text(u, UI_FONT_SM, px, py, "Face Width", UCOL_TEXT, 255);
            snprintf(pv, sizeof(pv), "%d%%", (int)lrintf(f->prop_w * 100.0f));
            ui_text(u, UI_FONT_MONO, px + pw_s - 46, py + 2, pv, UCOL_TEXT_SUB, 255);
            py += 24;
            if (ui_slider(u, 8140, px, py, pw_s, &f->prop_w, 0.72f, 1.28f)) f->dirty = true;
            py += 36;

            ui_text(u, UI_FONT_SM, px, py, "Face Height", UCOL_TEXT, 255);
            snprintf(pv, sizeof(pv), "%d%%", (int)lrintf(f->prop_h * 100.0f));
            ui_text(u, UI_FONT_MONO, px + pw_s - 46, py + 2, pv, UCOL_TEXT_SUB, 255);
            py += 24;
            if (ui_slider(u, 8141, px, py, pw_s, &f->prop_h, 0.72f, 1.28f)) f->dirty = true;
            ly += 164;

            if (ui_btn(u, 8142, lx, ly, lw, pbtn_h, "Reset Proportions (100%)", UI_BTN_SECONDARY, false)) {
                f->prop_w = 1.0f; f->prop_h = 1.0f; f->dirty = true;
            }
            ly += pbtn_h + 14;
        } else if (f->build_tab == 1) { /* EARS, HEADGEAR & ACCESSORIES */
            const char *ears[12] = {
                "Cat Ears", "Tall Fox", "Bunny Ears", "Dragon Horns",
                "Antennas", "V-Fin Crest", "Moth Plumes", "Axolotl Gills",
                "Wizard Hat", "Saturn Rings", "Solar Corona", "Royal Crown"
            };
            ui_text(u, UI_FONT_SB, lx, ly, "EARS & HEADGEAR", UCOL_TEXT_SUB, 255); ly += 24;
            for (int i = 0; i < 12; i++) {
                if (ui_btn(u, 8070 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * pbtn_step, bw2, pbtn_h, ears[i], UI_BTN_ACCENT_OUTLINE, f->ears_type == i)) {
                    f->ears_type = i; f->dirty = true;
                }
            }
            ly += 6 * pbtn_step + 14;

            const char *accs[10] = {
                "None", "DJ Headset", "Cyber Shades", "Orbit Rings", "Mini Wings",
                "Flame Aura", "Bowtie", "Starry Glow", "Armor Collar", "Cheek Pods"
            };
            ui_text(u, UI_FONT_SB, lx, ly, "ACCESSORIES", UCOL_TEXT_SUB, 255); ly += 24;
            for (int i = 0; i < 10; i++) {
                if (ui_btn(u, 8125 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * pbtn_step, bw2, pbtn_h, accs[i], UI_BTN_ACCENT_OUTLINE, f->accessory == i)) {
                    f->accessory = i; f->dirty = true;
                }
            }
            ly += 5 * pbtn_step + 12;
        } else if (f->build_tab == 2) { /* FACE MARKINGS & EXPRESSIONS */
            const char *pats[8] = {
                "Solid", "Soft Cheeks", "Tabby Stripes", "Owl / Panda",
                "Cyber Circuit", "Forehead Gem", "Rosy Blush", "Battle Scars"
            };
            ui_text(u, UI_FONT_SB, lx, ly, "FACE MARKINGS", UCOL_TEXT_SUB, 255); ly += 24;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8090 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * pbtn_step, bw2, pbtn_h, pats[i], UI_BTN_ACCENT_OUTLINE, f->pattern == i)) {
                    f->pattern = i; f->dirty = true;
                }
            }
            ly += 4 * pbtn_step + 14;

            const char *mouths[8] = {
                "Cute :3", "Little Fang", "Wolf Snout", "Owl Beak",
                "LED Visor", "CRT Equalizer", "Dragon Grin", "None"
            };
            ui_text(u, UI_FONT_SB, lx, ly, "NOSE & EXPRESSION", UCOL_TEXT_SUB, 255); ly += 24;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8110 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * pbtn_step, bw2, pbtn_h, mouths[i], UI_BTN_ACCENT_OUTLINE, f->mouth == i)) {
                    f->mouth = i; f->dirty = true;
                }
            }
            ly += 4 * pbtn_step + 12;
        } else { /* COLORS */
            uint32_t *targets[3] = { &f->col_body, &f->col_mark, &f->col_glow };
            const char *clab[3] = { "BODY COLOR", "MARKINGS COLOR", "GLOW & ACCENT" };
            for (int r = 0; r < 3; r++) {
                ui_text(u, UI_FONT_SB, lx, ly, clab[r], UCOL_TEXT_SUB, 255); ly += 22;
                ui_round_rect(u, lx, ly, lw, 98, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
                for (int c = 0; c < 12; c++) {
                    int col = c % 6, row = c / 6;
                    float sx = (float)(lx + 28 + col * ((lw - 56) / 5));
                    float sy = (float)(ly + 28 + row * 42);
                    bool sel = (*targets[r] == PAL_SW[c]);
                    bool hov = hypotf((float)u->mx - sx, (float)u->my - sy) <= 16.5f;
                    if (hov) {
                        u->cursor = UI_CURSOR_HAND;
                        if (u->pressed) { *targets[r] = PAL_SW[c]; f->color_mode = 1; f->dirty = true; }
                    }
                    ui_circle(u, sx, sy, sel ? 15.0f : (hov ? 14.0f : 13.0f), PAL_SW[c], 255, UCOL_TEXT, sel ? 255 : 0, 2.4f);
                }
                ly += 112;
            }
            if (ui_btn(u, 8145, lx, ly, lw, pbtn_h, "Shuffle Palette", UI_BTN_SECONDARY, false)) {
                f->rng = f->rng * 1664525u + 1013904223u;
                f->col_body = PAL_SW[(f->rng >> 4) % 12];
                f->col_mark = PAL_SW[(f->rng >> 9) % 12];
                f->col_glow = PAL_SW[(f->rng >> 14) % 12];
                f->color_mode = 1;
                f->dirty = true;
            }
            ly += pbtn_h + 12;
        }
    } else if (f->mode == 1) { /* LIVING IMAGE CREATOR */
        ui_text(u, UI_FONT_XS, lx, ly, "SOURCE IMAGE", UCOL_TEXT_DIM, 255); ly += 18;
        if (ui_btn(u, 8150, lx, ly, lw, 38, f->img_rgba ? "Replace Image..." : "Choose PNG / JPG / BMP...", UI_BTN_PRIMARY, false)) {
            f->want_pick_image = true;
        }
        ly += 44;
        ui_text_ellip(u, UI_FONT_XS, lx, ly, lw, f->img_status[0] ? f->img_status : "Works with anime, art, logos, pets, anything!", UCOL_TEXT_SUB, 255);
        ly += 24;

        ui_text(u, UI_FONT_XS, lx, ly, "EXTRACTION MODE", UCOL_TEXT_DIM, 255); ly += 18;
        const char *exts[4] = { "Auto Cutout", "Ink Sketch", "Luma Pop", "Soft Frame" };
        for (int i = 0; i < 4; i++) {
            int bw = (lw - 8) / 2;
            if (ui_btn(u, 8160 + i, lx + (i % 2) * (bw + 8), ly + (i / 2) * 34, bw, 28, exts[i], UI_BTN_ACCENT_OUTLINE, f->img_extract == i)) {
                f->img_extract = i; f->dirty = true;
            }
        }
        ly += 76;

        ui_text(u, UI_FONT_XS, lx, ly, "LIVING ASCII STYLE", UCOL_TEXT_DIM, 255); ly += 18;
        const char *stys[4] = { "Full Color", "Theme Tint", "Neon Edges", "Duotone" };
        for (int i = 0; i < 4; i++) {
            int bw = (lw - 8) / 2;
            if (ui_btn(u, 8170 + i, lx + (i % 2) * (bw + 8), ly + (i / 2) * 34, bw, 28, stys[i], UI_BTN_ACCENT_OUTLINE, f->img_style == i)) {
                f->img_style = i;
                f->color_mode = (i == 1) ? 0 : 1;
                f->dirty = true;
            }
        }
        ly += 76;

        char vb[20];
        ui_text(u, UI_FONT_XS, lx, ly, "Cutout / Edge Threshold", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(f->cutout_thresh * 100.0f));
        ui_text(u, UI_FONT_MONO, lx + lw - 36, ly, vb, UCOL_TEXT, 255);
        ly += 18;
        if (ui_slider(u, 8151, lx, ly, lw, &f->cutout_thresh, 0.0f, 0.68f)) f->dirty = true;
        ly += 28;

        ui_text(u, UI_FONT_XS, lx, ly, "ASCII Detail Contrast", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%.2fx", (double)f->img_contrast);
        ui_text(u, UI_FONT_MONO, lx + lw - 38, ly, vb, UCOL_TEXT, 255);
        ly += 18;
        if (ui_slider(u, 8152, lx, ly, lw, &f->img_contrast, 0.6f, 2.2f)) f->dirty = true;
        ly += 28;

        ui_text(u, UI_FONT_XS, lx, ly, "Subject Zoom", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(f->img_zoom * 100.0f));
        ui_text(u, UI_FONT_MONO, lx + lw - 38, ly, vb, UCOL_TEXT, 255);
        ly += 18;
        if (ui_slider(u, 8153, lx, ly, lw, &f->img_zoom, 0.6f, 1.8f)) f->dirty = true;
        ly += 30;

        ui_text(u, UI_FONT_SM, lx, ly + 3, "Flip Horizontal", UCOL_TEXT, 255);
        if (ui_toggle(u, 8154, lx + lw - 38, ly, &f->img_flip_x)) f->dirty = true;
        ly += 34;

        if (ui_btn(u, 8155, lx, ly, lw, 30, "Reset Pan & Zoom", UI_BTN_SECONDARY, false)) {
            f->img_zoom = 1.0f; f->img_pan_x = 0.0f; f->img_pan_y = 0.0f; f->dirty = true;
        }
        ly += 38;
    } else { /* PRO ARTIST PAINT STUDIO — LEFT TOOL & CANVAS PANEL */
        int lg = u->font_large ? 1 : 0;
        int lh_xs = ui_get_font(u, UI_FONT_XS)->line_h;
        int tb_h = lg ? 38 : 34;

        ui_text(u, UI_FONT_XS, lx, ly, "DRAWING TOOLS", UCOL_TEXT_DIM, 255);
        ly += lh_xs + 6;
        const char *tools[8] = { "Brush", "Eraser", "Fill", "Picker", "Line", "Oval", "Box", "Shade" };
        int tbw = (lw - 8) / 2;
        for (int i = 0; i < 8; i++) {
            int tx = lx + (i % 2) * (tbw + 8);
            int ty = ly + (i / 2) * (tb_h + 6);
            if (ui_btn(u, 8200 + i, tx, ty, tbw, tb_h, tools[i], UI_BTN_ACCENT_OUTLINE, f->brush_tool == i)) {
                f->brush_tool = i;
                f->shape_dragging = false;
            }
        }
        ly += 4 * (tb_h + 6) + 10;

        /* Contextual Tool Settings Card — only shows controls relevant to the selected tool! */
        bool show_size = (f->brush_tool != FTOOL_FILL && f->brush_tool != FTOOL_PICKER &&
                          !((f->brush_tool == FTOOL_OVAL || f->brush_tool == FTOOL_BOX) && f->shape_filled));
        bool show_op   = (f->brush_tool != FTOOL_PICKER);
        bool show_hard = (f->brush_tool == FTOOL_BRUSH || f->brush_tool == FTOOL_ERASER ||
                          f->brush_tool == FTOOL_LINE  || f->brush_tool == FTOOL_SHADE);
        bool show_shape_mode = (f->brush_tool == FTOOL_OVAL || f->brush_tool == FTOOL_BOX);
        bool show_shade_mode = (f->brush_tool == FTOOL_SHADE);
        bool show_alock = (f->brush_tool == FTOOL_BRUSH || f->brush_tool == FTOOL_FILL ||
                           f->brush_tool == FTOOL_LINE  || f->brush_tool == FTOOL_OVAL || f->brush_tool == FTOOL_BOX);

        int sl_step = lg ? 50 : 44;
        int opt_h = 22;
        if (f->brush_tool == FTOOL_PICKER) opt_h += (lg ? 46 : 40);
        if (show_shape_mode) opt_h += (lg ? 44 : 38);
        if (show_shade_mode) opt_h += (lg ? 44 : 38);
        if (show_size)  opt_h += sl_step;
        if (show_op)    opt_h += sl_step;
        if (show_hard)  opt_h += sl_step;
        if (show_alock) opt_h += (lg ? 38 : 34);

        ui_text(u, UI_FONT_XS, lx, ly, "TOOL OPTIONS", UCOL_TEXT_DIM, 255);
        ly += lh_xs + 6;
        ui_round_rect(u, lx, ly, lw, opt_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int ox = lx + 12, ow = lw - 24, oy = ly + 12;
        char vb[24];

        if (f->brush_tool == FTOOL_PICKER) {
            ui_text_ellip(u, UI_FONT_SM, ox, oy, ow, "Click canvas to sample color.", UCOL_TEXT, 255);
            ui_text_ellip(u, UI_FONT_XS, ox, oy + (lg ? 22 : 18), ow, "Tip: Right-click anytime to pick!", UCOL_TEXT_SUB, 255);
            oy += lg ? 44 : 38;
        }
        if (show_shape_mode) {
            const char *smodes[2] = { "Outline", "Filled" };
            int sm = f->shape_filled ? 1 : 0;
            if (ui_segmented(u, 8212, ox, oy, ow, lg ? 34 : 30, smodes, 2, &sm)) f->shape_filled = (sm == 1);
            oy += lg ? 44 : 38;
        }
        if (show_shade_mode) {
            const char *shmodes[3] = { "Lighten", "Darken", "Soften" };
            ui_segmented(u, 8213, ox, oy, ow, lg ? 34 : 30, shmodes, 3, &f->shade_mode);
            oy += lg ? 44 : 38;
        }
        if (show_size) {
            ui_text(u, UI_FONT_XS, ox, oy, "Size", UCOL_TEXT_SUB, 255);
            snprintf(vb, sizeof(vb), "%d px", (int)lrintf(f->brush_rad));
            ui_text(u, UI_FONT_MONO, ox + ow - ui_text_w_ctx(u, UI_FONT_MONO, vb), oy, vb, UCOL_TEXT, 255);
            ui_slider(u, 8214, ox, oy + (lg ? 20 : 17), ow, &f->brush_rad, 1.0f, 14.0f);
            oy += sl_step;
        }
        if (show_op) {
            ui_text(u, UI_FONT_XS, ox, oy, "Opacity", UCOL_TEXT_SUB, 255);
            snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(f->brush_opacity * 100.0f));
            ui_text(u, UI_FONT_MONO, ox + ow - ui_text_w_ctx(u, UI_FONT_MONO, vb), oy, vb, UCOL_TEXT, 255);
            ui_slider(u, 8215, ox, oy + (lg ? 20 : 17), ow, &f->brush_opacity, 0.15f, 1.0f);
            oy += sl_step;
        }
        if (show_hard) {
            ui_text(u, UI_FONT_XS, ox, oy, "Edge Hardness", UCOL_TEXT_SUB, 255);
            snprintf(vb, sizeof(vb), "%s", f->brush_hardness > 0.85f ? "Hard" : (f->brush_hardness < 0.25f ? "Soft" : "Smooth"));
            ui_text(u, UI_FONT_MONO, ox + ow - ui_text_w_ctx(u, UI_FONT_MONO, vb), oy, vb, UCOL_TEXT, 255);
            ui_slider(u, 8216, ox, oy + (lg ? 20 : 17), ow, &f->brush_hardness, 0.0f, 1.0f);
            oy += sl_step;
        }
        if (show_alock) {
            ui_text_ellip(u, UI_FONT_SM, ox, oy + 3, ow - 52, "Alpha Lock (Paint Inside)", UCOL_TEXT, 255);
            ui_toggle(u, 8217, ox + ow - 44, oy, &f->alpha_lock);
        }
        ly += opt_h + 14;

        /* Symmetry & Canvas Guides */
        ui_text(u, UI_FONT_XS, lx, ly, "SYMMETRY & GUIDES", UCOL_TEXT_DIM, 255);
        ly += lh_xs + 6;
        const char *syms[4] = { "Off", "H", "V", "4-Way" };
        ui_segmented(u, 8225, lx, ly, lw, lg ? 36 : 32, syms, 4, &f->sym_mode);
        ly += (lg ? 44 : 40);

        int guide_h = lg ? 84 : 74;
        ui_round_rect(u, lx, ly, lw, guide_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int gx_u = lx + 12, gw_u = lw - 24, gy_u = ly + 12;
        ui_text_ellip(u, UI_FONT_SM, gx_u, gy_u + 2, gw_u - 52, "Show Pixel Grid", UCOL_TEXT, 255);
        ui_toggle(u, 8226, gx_u + gw_u - 44, gy_u, &f->paint_grid);
        gy_u += lg ? 36 : 32;
        ui_text_ellip(u, UI_FONT_SM, gx_u, gy_u + 2, gw_u - 52, "Move Eye Rings", UCOL_TEXT, 255);
        ui_toggle(u, 8227, gx_u + gw_u - 44, gy_u, &f->paint_move_eyes);
        ly += guide_h + 14;

        /* Canvas Base: Start Blank OR Load Any of the 45 Built-In Companions to Paint Over! */
        ui_text(u, UI_FONT_XS, lx, ly, "START FROM / PAINT OVER", UCOL_TEXT_DIM, 255);
        ly += lh_xs + 6;
        int cyc_w = lw - (lg ? 90 : 82);
        int cyc_h = lg ? 38 : 34;
        ui_round_rect(u, lx, ly, cyc_w, cyc_h, 9.0f, UCOL_BG_SURF, 255, ui_col_line_strong(u), 255);
        if (ui_btn(u, 8230, lx + 3, ly + 3, 28, cyc_h - 6, "<", UI_BTN_GHOST, false)) {
            f->trace_style = (f->trace_style + NUM_CAT_STYLES - 1) % NUM_CAT_STYLES;
        }
        char comp_lbl[40];
        if (f->trace_style < 15) snprintf(comp_lbl, sizeof(comp_lbl), "Creature #%d", f->trace_style + 1);
        else if (f->trace_style < 30) snprintf(comp_lbl, sizeof(comp_lbl), "Mecha #%d", f->trace_style - 14);
        else snprintf(comp_lbl, sizeof(comp_lbl), "Cosmic #%d", f->trace_style - 29);
        ui_text_center(u, UI_FONT_SB, lx + 32, ly, cyc_w - 64, cyc_h, comp_lbl, UCOL_TEXT, 255);
        if (ui_btn(u, 8231, lx + cyc_w - 31, ly + 3, 28, cyc_h - 6, ">", UI_BTN_GHOST, false)) {
            f->trace_style = (f->trace_style + 1) % NUM_CAT_STYLES;
        }
        if (ui_btn(u, 8232, lx + cyc_w + 6, ly, lw - cyc_w - 6, cyc_h, "Load", UI_BTN_ACCENT_OUTLINE, true)) {
            forge_load_builtin_to_paint(f, prev_eng, f->trace_style, variant);
        }
        ly += cyc_h + 8;

        int bw3 = (lw - 12) / 3;
        if (ui_btn(u, 8233, lx, ly, bw3, tb_h, "Blank", UI_BTN_DANGER, false)) {
            forge_push_undo(f);
            memset(f->paint_cells, 0, sizeof(f->paint_cells));
            f->dirty = true;
        }
        if (ui_btn(u, 8234, lx + bw3 + 6, ly, bw3, tb_h, "From Build", UI_BTN_SECONDARY, false)) {
            forge_push_undo(f);
            forge_bake_build(f);
            memcpy(f->paint_cells, f->cells, sizeof(f->cells));
            f->color_mode = 1;
            f->dirty = true;
        }
        if (ui_btn(u, 8235, lx + (bw3 + 6) * 2, ly, lw - (bw3 + 6) * 2, tb_h, "Center", UI_BTN_SECONDARY, false)) {
            forge_canvas_center(f);
        }
        ly += tb_h + 8;

        int bw2p = (lw - 8) / 2;
        if (ui_btn(u, 8236, lx, ly, bw2p, tb_h, "Auto Outline", UI_BTN_SECONDARY, false)) {
            forge_canvas_auto_outline(f);
        }
        if (ui_btn(u, 8237, lx + bw2p + 8, ly, bw2p, tb_h, "Flip H", UI_BTN_SECONDARY, false)) {
            forge_canvas_flip_h(f);
        }
        ly += tb_h + 14;
    }

    int left_content_h = ly - start_ly + 20;
    f->left_scroll_max = (float)(left_content_h - body_h);
    if (f->left_scroll_max < 0.0f) f->left_scroll_max = 0.0f;
    if (f->left_scroll_max > 2.0f) {
        float ratio = (float)body_h / (float)left_content_h;
        int sb_h = (int)((float)(body_h - 16) * ratio); if (sb_h < 28) sb_h = 28;
        int sb_y = body_y + 8 + (int)((f->left_scroll / f->left_scroll_max) * (float)(body_h - 16 - sb_h));
        ui_round_rect(u, mx + left_w - 7, sb_y, 4, sb_h, 2.0f, UCOL_LINE_STRONG, 180, 0, 0);
    }
    ui_clip_pop(u);

    /* ==================== CENTER CRISP HIGH-RES STAGE ==================== */
    int cw = mid_w - 28;
    if (cw > FORGE_STAGE_MAX_W) cw = FORGE_STAGE_MAX_W;
    if (cw < 240) cw = 240;
    int ch = (cw * 100) / 146; /* Spacious 128x88 / 192x100 drawing stage */
    if (ch > body_h - 104) { ch = body_h - 104; cw = (ch * 146) / 100; }
    if (cw > FORGE_STAGE_MAX_W) cw = FORGE_STAGE_MAX_W;
    if (ch > FORGE_STAGE_MAX_H) ch = FORGE_STAGE_MAX_H;
    int cx = mid_x + (mid_w - cw) / 2;
    int cy = body_y + (body_h - ch) / 2 + 6;

    /* Top bar above center stage: Undo/Redo + Zoom controls in Paint, or Mode Badge + Live/Guide switch */
    if (!(f->mode == 1 && !f->img_rgba)) {
        if (f->mode == 2) {
            int ux = cx;
            if (ui_btn(u, 8270, ux, cy - 38, 62, 28, "Undo", UI_BTN_SECONDARY, f->undo_count > 0)) {
                forge_do_undo(f);
            }
            ux += 68;
            if (ui_btn(u, 8271, ux, cy - 38, 62, 28, "Redo", UI_BTN_SECONDARY, f->redo_count > 0)) {
                forge_do_redo(f);
            }
            ux += 70;
            /* Zoom Pill (- / 100% / +) */
            if (ui_btn(u, 8272, ux, cy - 38, 28, 28, "-", UI_BTN_SECONDARY, false)) {
                f->paint_zoom = clampf(f->paint_zoom - 0.5f, 1.0f, 4.0f);
            }
            char ztxt[16];
            snprintf(ztxt, sizeof(ztxt), "%d%%", (int)lrintf(f->paint_zoom * 100.0f));
            if (ui_btn(u, 8273, ux + 30, cy - 38, 52, 28, ztxt, UI_BTN_GHOST, f->paint_zoom > 1.05f)) {
                f->paint_zoom = 1.0f; f->paint_pan_x = 0.5f; f->paint_pan_y = 0.5f;
            }
            if (ui_btn(u, 8274, ux + 84, cy - 38, 28, 28, "+", UI_BTN_SECONDARY, false)) {
                f->paint_zoom = clampf(f->paint_zoom + 0.5f, 1.0f, 4.0f);
            }
        } else {
            const char *mode_pill = (f->mode == 0) ? "BUILD \xc2\xb7 LIVE" : "IMAGE \xc2\xb7 LIVE";
            ui_round_rect(u, cx, cy - 36, 118, 24, 7.0f, ui_col_accent_bg(u), 235, ui_col_accent_line(u), 255);
            ui_text_center(u, UI_FONT_MONO, cx, cy - 36, 118, 24, mode_pill, ui_col_accent(u), 255);
        }

        int vmode = f->show_guide ? 1 : 0;
        int vw_seg = u->font_large ? 168 : 158;
        const char *vlabs[2] = { (f->mode == 2) ? "Canvas" : "ASCII", (f->mode == 2) ? "ASCII" : "Guide" };
        if (ui_segmented(u, 8280, cx + cw - vw_seg, cy - 38, vw_seg, 28, vlabs, 2, &vmode)) {
            f->show_guide = (vmode == 1);
        }
    }

    ui_round_rect(u, cx - 2, cy - 2, cw + 4, ch + 4, 14.0f, 0x06080Du, 255, UCOL_LINE_STRONG, 255);

    /* Always advance live ASCII Engine once per frame when valid */
    if (prev_eng->cchar.valid) {
        engine_set_cursor(prev_eng,
            clamp01((float)(u->mx - mx) / (float)mw),
            clamp01((float)(u->my - my) / (float)mh), 0, t);
        render_eye_frame(prev_eng, t);
    }

    if (f->mode == 1 && !f->img_rgba) {
        ui_round_rect(u, cx, cy, cw, ch, 12.0f, UCOL_BG_CHROME, 255, UCOL_LINE, 255);
        ui_circle(u, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 24.0f, ui_col_accent_bg(u), 255, ui_col_accent_line(u), 255, 1.5f);
        ui_draw_icon(u, UI_ICON_UPLOAD, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 20.0f, ui_col_accent(u), 255);
        ui_text_center(u, UI_FONT_MD, cx, cy + ch / 2 - 6, cw, 22, "Turn Any Image Into a Living ASCII Companion", UCOL_TEXT, 255);
        ui_text_center(u, UI_FONT_XS, cx, cy + ch / 2 + 18, cw, 18, "Anime, portraits, logos, planets, pets \xe2\x80\x94 Ink Sketch, Neon Edges & 3D Parallax.", UCOL_TEXT_SUB, 255);
        if (ui_btn(u, 8290, cx + (cw - 200) / 2, cy + ch / 2 + 48, 200, 36, "Choose Image File...", UI_BTN_PRIMARY, false)) {
            f->want_pick_image = true;
        }
    } else {
        /* Compute Paint zoom/pan viewport bounds [pu0..pu1] x [pv0..pv1] */
        float pz = (f->mode == 2 && !f->show_guide) ? clampf(f->paint_zoom, 1.0f, 4.0f) : 1.0f;
        float half_v = 0.5f / pz;
        f->paint_pan_x = clampf(f->paint_pan_x, half_v, 1.0f - half_v);
        f->paint_pan_y = clampf(f->paint_pan_y, half_v, 1.0f - half_v);
        float pu0 = (pz > 1.01f) ? (f->paint_pan_x - half_v) : 0.0f;
        float pv0 = (pz > 1.01f) ? (f->paint_pan_y - half_v) : 0.0f;
        float pu1 = (pz > 1.01f) ? (f->paint_pan_x + half_v) : 1.0f;
        float pv1 = (pz > 1.01f) ? (f->paint_pan_y + half_v) : 1.0f;

        bool draw_live_ascii = (f->mode == 2) ? f->show_guide : !f->show_guide;
        if (draw_live_ascii && prev_eng->cchar.valid) {
            /* RAZOR-SHARP FULL-RESOLUTION LIVE ASCII RIGHT IN THE BIG CENTER CANVAS! */
            blit_to_screen(prev_eng, f->stage_fb, cw, ch, f->stage_xmap);
            ui_blit_rounded(u, cx, cy, cw, ch, 12.0f, f->stage_fb, cw, ch);
        } else {
            /* Crisp nearest-neighbor zoomed/panned Paint canvas (ZERO muddy bilinear smear!) */
            ui_blit_rounded_crop(u, cx, cy, cw, ch, 12.0f, f->sculpt_fb, FORGE_W, FORGE_H, pu0, pv0, pu1, pv1);

            ui_clip_push(u, cx + 1, cy + 1, cw - 2, ch - 2);
            /* Optional subtle pixel grid overlay */
            if (f->mode == 2 && f->paint_grid) {
                float cell_px_w = (float)cw / ((pu1 - pu0) * (float)FORGE_W);
                float cell_px_h = (float)ch / ((pv1 - pv0) * (float)FORGE_H);
                int step_g = (cell_px_w < 5.0f) ? 4 : ((cell_px_w < 9.0f) ? 2 : 1);
                int gx_start = (int)floorf(pu0 * (float)FORGE_W);
                int gx_end   = (int)ceilf(pu1 * (float)FORGE_W);
                for (int gx = gx_start - (gx_start % step_g); gx <= gx_end; gx += step_g) {
                    int sx = cx + (int)lrintf((((float)gx / (float)FORGE_W) - pu0) / (pu1 - pu0) * (float)cw);
                    ui_fill_rect(u, sx, cy, 1, ch, UCOL_LINE_STRONG, 52);
                }
                int gy_start = (int)floorf(pv0 * (float)FORGE_H);
                int gy_end   = (int)ceilf(pv1 * (float)FORGE_H);
                for (int gy = gy_start - (gy_start % step_g); gy <= gy_end; gy += step_g) {
                    int sy = cy + (int)lrintf((((float)gy / (float)FORGE_H) - pv0) / (pv1 - pv0) * (float)ch);
                    ui_fill_rect(u, cx, sy, cw, 1, UCOL_LINE_STRONG, 52);
                }
                (void)cell_px_h;
            }
            /* Crisp subtle dashed Symmetry Guides (H / V / 4-Way) */
            if (f->mode == 2 && f->sym_mode > 0) {
                uint32_t acc = ui_col_accent(u);
                if (f->sym_mode == 1 || f->sym_mode == 3) {
                    int sx = cx + (int)lrintf((0.5f - pu0) / (pu1 - pu0) * (float)cw);
                    for (int dy = 6; dy < ch - 6; dy += 10) ui_fill_rect(u, sx, cy + dy, 1, 5, acc, 115);
                }
                if (f->sym_mode == 2 || f->sym_mode == 3) {
                    int sy = cy + (int)lrintf((0.5f - pv0) / (pv1 - pv0) * (float)ch);
                    for (int dx = 6; dx < cw - 6; dx += 10) ui_fill_rect(u, cx + dx, sy, 5, 1, acc, 115);
                }
            }
            ui_clip_pop(u);
        }

        /* Interactive draggable eye rings (in Paint mode, locked out of the way unless Move Eye Rings is ON!) */
        bool stage_hov = ui_in_rect(u, cx, cy, cw, ch);
        bool eyes_editable = (f->mode != 2) || f->paint_move_eyes;
        bool over_eye = false;
        if (eyes_editable) {
            for (int ei = 0; ei < f->eye_count; ei++) {
                float ex = (float)cx + ((f->eye_x[ei] - pu0) / (pu1 - pu0)) * (float)cw;
                float ey = (float)cy + ((f->eye_y[ei] - pv0) / (pv1 - pv0)) * (float)ch;
                float r = (f->eye_w * (float)cw * 0.56f + f->eye_h * (float)ch * 0.74f) * 0.5f * pz;
                if (hypotf((float)u->mx - ex, (float)u->my - ey) <= r + 8.0f) {
                    over_eye = true;
                    u->cursor = UI_CURSOR_MOVE;
                    if (u->pressed && f->drag_eye < 0) { f->drag_eye = ei; u->active_id = 8300 + ei; }
                }
            }
        }
        if (f->drag_eye >= 0) {
            if (u->down) {
                u->cursor = UI_CURSOR_MOVE;
                float nu = clampf(pu0 + ((float)(u->mx - cx) / (float)cw) * (pu1 - pu0), 0.12f, 0.88f);
                float nv = clampf(pv0 + ((float)(u->my - cy) / (float)ch) * (pv1 - pv0), 0.12f, 0.88f);
                f->eye_x[f->drag_eye] = nu; f->eye_y[f->drag_eye] = nv;
                if (f->eye_count == 2) {
                    int other = 1 - f->drag_eye;
                    f->eye_x[other] = clampf(1.0f - nu, 0.12f, 0.88f);
                    f->eye_y[other] = nv;
                }
                f->dirty = true;
            } else {
                f->drag_eye = -1;
            }
        }

        if (f->mode == 1 && f->drag_eye < 0 && !over_eye && stage_hov) {
            u->cursor = UI_CURSOR_MOVE;
            if (u->pressed) {
                f->img_panning = true;
                f->pan_start_mx = u->mx; f->pan_start_my = u->my;
                f->pan_orig_x = f->img_pan_x; f->pan_orig_y = f->img_pan_y;
            }
            if (u->wheel != 0) {
                f->img_zoom = clampf(f->img_zoom + (float)u->wheel * 0.08f, 0.6f, 1.8f);
                f->dirty = true;
            }
        }
        if (f->img_panning) {
            if (u->down) {
                u->cursor = UI_CURSOR_MOVE;
                f->img_pan_x = clampf(f->pan_orig_x + (float)(u->mx - f->pan_start_mx) / (float)cw, -0.4f, 0.4f);
                f->img_pan_y = clampf(f->pan_orig_y + (float)(u->my - f->pan_start_my) / (float)ch, -0.4f, 0.4f);
                f->dirty = true;
            } else f->img_panning = false;
        }

        /* ==================== PRO PAINT CANVAS INTERACTION ==================== */
        if (f->mode == 2 && !draw_live_ascii && f->drag_eye < 0 && !over_eye) {
            /* Middle-mouse pan when zoomed */
            if (stage_hov && u->mmb_down && !f->paint_panning) {
                f->paint_panning = true;
                f->ppan_sx = u->mx; f->ppan_sy = u->my;
                f->ppan_ox = f->paint_pan_x; f->ppan_oy = f->paint_pan_y;
            }
            if (f->paint_panning) {
                if (u->mmb_down) {
                    u->cursor = UI_CURSOR_MOVE;
                    f->paint_pan_x = clampf(f->ppan_ox - (float)(u->mx - f->ppan_sx) / (float)cw * (pu1 - pu0), half_v, 1.0f - half_v);
                    f->paint_pan_y = clampf(f->ppan_oy - (float)(u->my - f->ppan_sy) / (float)ch * (pv1 - pv0), half_v, 1.0f - half_v);
                } else f->paint_panning = false;
            }

            /* Scroll wheel zooms smoothly around cursor */
            if (stage_hov && u->wheel != 0) {
                float nu = pu0 + ((float)(u->mx - cx) / (float)cw) * (pu1 - pu0);
                float nv = pv0 + ((float)(u->my - cy) / (float)ch) * (pv1 - pv0);
                float nz = clampf(f->paint_zoom + (float)u->wheel * 0.35f, 1.0f, 4.0f);
                f->paint_zoom = nz;
                if (nz <= 1.02f) { f->paint_zoom = 1.0f; f->paint_pan_x = 0.5f; f->paint_pan_y = 0.5f; }
                else {
                    float nh = 0.5f / nz;
                    f->paint_pan_x = clampf(mixf(f->paint_pan_x, nu, 0.25f), nh, 1.0f - nh);
                    f->paint_pan_y = clampf(mixf(f->paint_pan_y, nv, 0.25f), nh, 1.0f - nh);
                }
            }

            float fgx = (pu0 + ((float)(u->mx - cx) / (float)cw) * (pu1 - pu0)) * (float)FORGE_W;
            float fgy = (pv0 + ((float)(u->my - cy) / (float)ch) * (pv1 - pv0)) * (float)FORGE_H;
            int igx = (int)floorf(fgx), igy = (int)floorf(fgy);
            if (igx < 0) igx = 0; else if (igx >= FORGE_W) igx = FORGE_W - 1;
            if (igy < 0) igy = 0; else if (igy >= FORGE_H) igy = FORGE_H - 1;

            /* Instant Right-Click Eyedropper anytime without leaving your active tool! */
            if (stage_hov && u->rmb_pressed) {
                forge_pick_color_at(f, igx, igy);
            }

            if (stage_hov && !f->paint_panning) {
                u->cursor = UI_CURSOR_CROSS;
                if (u->pressed) {
                    if (f->brush_tool == FTOOL_PICKER) {
                        forge_pick_color_at(f, igx, igy);
                    } else if (f->brush_tool == FTOOL_FILL) {
                        forge_push_undo(f);
                        f->color_mode = 1;
                        forge_flood_fill(f, igx, igy);
                    } else if (f->brush_tool == FTOOL_LINE || f->brush_tool == FTOOL_OVAL || f->brush_tool == FTOOL_BOX) {
                        f->color_mode = 1;
                        f->shape_dragging = true;
                        f->shape_x0 = f->shape_x1 = igx;
                        f->shape_y0 = f->shape_y1 = igy;
                    } else {
                        forge_push_undo(f);
                        if (f->brush_tool == FTOOL_BRUSH) f->color_mode = 1;
                        f->painting_stroke = true;
                        f->last_px = fgx; f->last_py = fgy;
                        forge_paint_dab_f(f, fgx, fgy, f->brush_tool);
                    }
                }
            }

            if (f->painting_stroke && u->down) {
                forge_stroke_segment(f, f->last_px, f->last_py, fgx, fgy, f->brush_tool);
                f->last_px = fgx; f->last_py = fgy;
            }
            if (f->shape_dragging) {
                f->shape_x1 = igx; f->shape_y1 = igy;
                if (!u->down) {
                    forge_push_undo(f);
                    forge_commit_shape(f, f->shape_x0, f->shape_y0, f->shape_x1, f->shape_y1, f->brush_tool, u->shift_down);
                    f->shape_dragging = false;
                }
            }

            /* Live Rubber-Band Shape Preview + Crisp Circular Brush Cursor Preview! */
            ui_clip_push(u, cx + 1, cy + 1, cw - 2, ch - 2);
            if (f->shape_dragging) {
                int sx0 = f->shape_x0, sy0 = f->shape_y0, sx1 = f->shape_x1, sy1 = f->shape_y1;
                forge_constrain_shape(f->brush_tool, sx0, sy0, &sx1, &sy1, u->shift_down);
                float p0x[4], p0y[4], p1x[4], p1y[4];
                int np = forge_sym_coords_f(f->sym_mode, (float)sx0, (float)sy0, p0x, p0y);
                forge_sym_coords_f(f->sym_mode, (float)sx1, (float)sy1, p1x, p1y);
                uint32_t pcol = f->paint_color;
                for (int p = 0; p < np; p++) {
                    float ax = (float)cx + ((p0x[p] / (float)FORGE_W - pu0) / (pu1 - pu0)) * (float)cw;
                    float ay = (float)cy + ((p0y[p] / (float)FORGE_H - pv0) / (pv1 - pv0)) * (float)ch;
                    float bx = (float)cx + ((p1x[p] / (float)FORGE_W - pu0) / (pu1 - pu0)) * (float)cw;
                    float by = (float)cy + ((p1y[p] / (float)FORGE_H - pv0) / (pv1 - pv0)) * (float)ch;
                    if (f->brush_tool == FTOOL_LINE) {
                        ui_line_aa(u, ax, ay, bx, by, 2.0f, pcol, 230);
                    } else if (f->brush_tool == FTOOL_BOX) {
                        int rx0 = (int)fminf(ax, bx), ry0 = (int)fminf(ay, by);
                        int rw0 = (int)fabsf(bx - ax) + 1, rh0 = (int)fabsf(by - ay) + 1;
                        ui_round_rect(u, rx0, ry0, rw0, rh0, 0.0f, pcol, f->shape_filled ? 60 : 0, pcol, 235);
                    } else if (f->brush_tool == FTOOL_OVAL) {
                        float ecx = (ax + bx) * 0.5f, ecy = (ay + by) * 0.5f;
                        float erx = fabsf(bx - ax) * 0.5f, ery = fabsf(by - ay) * 0.5f;
                        float ox = ecx + erx, oy = ecy;
                        for (int k = 1; k <= 40; k++) {
                            float ang = (float)k * (2.0f * (float)M_PI / 40.0f);
                            float nx = ecx + cosf(ang) * erx, ny = ecy + sinf(ang) * ery;
                            ui_line_aa(u, ox, oy, nx, ny, 1.8f, pcol, 230);
                            ox = nx; oy = ny;
                        }
                    }
                }
            } else if (stage_hov && !f->paint_panning &&
                       (f->brush_tool == FTOOL_BRUSH || f->brush_tool == FTOOL_ERASER || f->brush_tool == FTOOL_SHADE)) {
                float px_rad = f->brush_rad * ((float)cw / ((pu1 - pu0) * (float)FORGE_W));
                if (px_rad < 3.0f) px_rad = 3.0f;
                uint32_t ring_col = (f->brush_tool == FTOOL_ERASER) ? UCOL_DANGER
                                  : ((f->brush_tool == FTOOL_SHADE) ? UCOL_WARN : f->paint_color);
                float gpx[4], gpy[4];
                int np = forge_sym_coords_f(f->sym_mode, fgx, fgy, gpx, gpy);
                for (int p = 0; p < np; p++) {
                    float sx = (float)cx + ((gpx[p] / (float)FORGE_W - pu0) / (pu1 - pu0)) * (float)cw;
                    float sy = (float)cy + ((gpy[p] / (float)FORGE_H - pv0) / (pv1 - pv0)) * (float)ch;
                    ui_circle(u, sx, sy, px_rad, 0, 0, ring_col, (p == 0) ? 235 : 110, (p == 0) ? 1.6f : 1.1f);
                }
            }
            ui_clip_pop(u);
        }
        if (!u->down) f->painting_stroke = false;

        /* Draw clean eye handles when enabled and hovered/dragging or in Solid Guide mode */
        if (eyes_editable && (stage_hov || f->drag_eye >= 0 || !draw_live_ascii)) {
            ui_clip_push(u, cx + 1, cy + 1, cw - 2, ch - 2);
            for (int ei = 0; ei < f->eye_count; ei++) {
                float ex = (float)cx + ((f->eye_x[ei] - pu0) / (pu1 - pu0)) * (float)cw;
                float ey = (float)cy + ((f->eye_y[ei] - pv0) / (pv1 - pv0)) * (float)ch;
                float r = (f->eye_w * (float)cw * 0.54f + f->eye_h * (float)ch * 0.70f) * 0.5f * pz;
                bool act = (f->drag_eye == ei);
                ui_circle(u, ex, ey, r, ui_col_accent(u), act ? 36 : 12, ui_col_accent(u), act ? 245 : 155, act ? 2.0f : 1.3f);
                ui_circle(u, ex, ey, 2.5f, ui_col_accent(u), 220, 0, 0, 0);
            }
            ui_clip_pop(u);
        }
    }

    const char *hint = (f->mode == 1)
        ? "Drag to frame image \xc2\xb7 Scroll to zoom \xc2\xb7 Toggle Living Motion FX on the right"
        : ((f->mode == 2) ? "Drag: Paint \xc2\xb7 RMB: Pick \xc2\xb7 Scroll: Zoom \xc2\xb7 MMB: Pan \xc2\xb7 Ctrl+Z/Y"
                          : "Live high-res ASCII preview \xc2\xb7 Hover canvas to drag eye placement");
    ui_text_center(u, UI_FONT_XS, mid_x, cy + ch + 14, mid_w, 18, hint, UCOL_TEXT_DIM, 255);

    /* ==================== RIGHT PANEL (COLOR STUDIO + LIVE ASCII + LIVING FX) ==================== */
    if (ui_in_rect(u, right_x, body_y, right_w, body_h) && u->wheel != 0) f->right_scroll -= (float)u->wheel * 34.0f;
    if (f->right_scroll < 0.0f) f->right_scroll = 0.0f;
    if (f->right_scroll > f->right_scroll_max) f->right_scroll = f->right_scroll_max;

    ui_clip_push(u, right_x + 1, body_y, right_w - 2, body_h - 1);
    int rx = right_x + 16, rw = right_w - 32;
    int start_ry = body_y + 16 - (int)lrintf(f->right_scroll);
    int ry = start_ry;

    /* In Paint mode, show crisp Live ASCII Output + Pro Color Studio right on the top! */
    if (f->mode == 2) {
        int lg = u->font_large ? 1 : 0;
        int lh_xs = ui_get_font(u, UI_FONT_XS)->line_h;

        if (prev_eng->cchar.valid) {
            ui_text(u, UI_FONT_XS, rx, ry, "LIVE ASCII OUTPUT", UCOL_TEXT_DIM, 255);
            ry += lh_xs + 4;
            int pw = rw; if (pw > 286) pw = 286;
            int ph = 152;
            blit_to_screen(prev_eng, f->preview_fb, pw, ph, f->preview_xmap);
            ui_round_rect(u, rx - 1, ry - 1, pw + 2, ph + 2, 11.0f, UCOL_BG_WELL, 255, UCOL_LINE_STRONG, 255);
            ui_blit_rounded(u, rx, ry, pw, ph, 10.0f, f->preview_fb, pw, ph);
            ry += ph + 14;
        }

        /* Artist Color Studio: Primary/Secondary + Auto 5-Step Shade Ramp + 16 Swatches + HSV Bars */
        ui_text(u, UI_FONT_SB, rx, ry, "COLOR STUDIO", UCOL_TEXT_SUB, 255);
        char hex_s[16];
        snprintf(hex_s, sizeof(hex_s), "#%06X", (unsigned)(f->paint_color & 0xFFFFFFu));
        ui_text(u, UI_FONT_MONO, rx + rw - ui_text_w_ctx(u, UI_FONT_MONO, hex_s), ry + 1, hex_s, UCOL_TEXT_SUB, 255);
        ry += ui_get_font(u, UI_FONT_SB)->line_h + 6;

        int ccard_h = lg ? 286 : 262;
        ui_round_rect(u, rx, ry, rw, ccard_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int cx_r = rx + 12, cw_r = rw - 24, cy_r = ry + 12;

        /* Primary & Secondary Swatch Chips + Swap (X) button */
        ui_round_rect(u, cx_r, cy_r, 56, 30, 8.0f, f->paint_color, 255, UCOL_TEXT, 220);
        if (ui_btn(u, 8360, cx_r + 62, cy_r, 64, 30, "Swap", UI_BTN_SECONDARY, false)) {
            uint32_t tmp = f->paint_color;
            forge_set_paint_rgb(f, f->paint_color_alt);
            f->paint_color_alt = tmp;
        }
        bool alt_hov = ui_in_rect(u, cx_r + 132, cy_r, 42, 30);
        if (alt_hov) {
            u->cursor = UI_CURSOR_HAND;
            if (u->pressed) {
                uint32_t tmp = f->paint_color;
                forge_set_paint_rgb(f, f->paint_color_alt);
                f->paint_color_alt = tmp;
            }
        }
        ui_round_rect(u, cx_r + 132, cy_r, 42, 30, 8.0f, f->paint_color_alt, 255, alt_hov ? UCOL_TEXT : ui_col_line_strong(u), 255);
        ui_text_ellip(u, UI_FONT_XS, cx_r + 180, cy_r + 7, cw_r - 180, "2nd / Rim", UCOL_TEXT_DIM, 255);
        cy_r += 38;

        /* 5-Step Auto Shade Ramp (Shadow -> Base -> Highlight) — makes pro shading 1-click easy! */
        ui_text(u, UI_FONT_XS, cx_r, cy_r, "SHADE RAMP", UCOL_TEXT_DIM, 255);
        cy_r += lh_xs + 3;
        int ramp_gap = 5, ramp_w = (cw_r - ramp_gap * 4) / 5;
        float rv_mult[5] = { 0.38f, 0.66f, 1.00f, 1.00f, 1.00f };
        float rs_mult[5] = { 1.12f, 1.06f, 1.00f, 0.68f, 0.30f };
        float rv_lift[5] = { 0.00f, 0.00f, 0.00f, 0.24f, 0.56f };
        for (int s = 0; s < 5; s++) {
            float sh = f->paint_h;
            float ss = clamp01(f->paint_s * rs_mult[s]);
            float sv = clamp01(f->paint_v * rv_mult[s] + rv_lift[s]);
            uint32_t sc = ui_hsv_to_rgb(sh, ss, sv);
            int sx = cx_r + s * (ramp_w + ramp_gap);
            bool hov = ui_in_rect(u, sx, cy_r, ramp_w, 22);
            if (hov) {
                u->cursor = UI_CURSOR_HAND;
                if (u->pressed) { forge_set_paint_rgb(f, sc); f->color_mode = 1; f->dirty = true; }
            }
            ui_round_rect(u, sx, cy_r, ramp_w, 22, 6.0f, sc, 255, hov ? UCOL_TEXT : ui_col_line(u), hov ? 255 : 180);
        }
        cy_r += 30;

        /* 16 Curated Artist Swatches (2 rows x 8) */
        static const uint32_t ART_PAL[16] = {
            0xFFF8F0u, 0xFCD5B5u, 0xF59E42u, 0xFACC15u, 0x8FE64Cu, 0x34D399u, 0x38BDF8u, 0x6366F1u,
            0xC084FCu, 0xF472B6u, 0xEF4444u, 0xB45309u, 0x94A3B8u, 0x475569u, 0x1E293Bu, 0x0F1117u
        };
        for (int i = 0; i < 16; i++) {
            int col = i % 8, row = i / 8;
            float sx = (float)cx_r + 13.0f + (float)col * ((float)(cw_r - 26) / 7.0f);
            float sy = (float)cy_r + 12.0f + (float)row * 29.0f;
            bool sel = (f->paint_color == ART_PAL[i]);
            bool hov = hypotf((float)u->mx - sx, (float)u->my - sy) <= 12.5f;
            if (hov) {
                u->cursor = UI_CURSOR_HAND;
                if (u->pressed) { forge_set_paint_rgb(f, ART_PAL[i]); f->color_mode = 1; f->dirty = true; }
            }
            ui_circle(u, sx, sy, sel ? 11.5f : (hov ? 10.8f : 9.8f), ART_PAL[i], 255,
                      sel ? UCOL_TEXT : ui_col_line_strong(u), sel ? 255 : 160, sel ? 2.2f : 1.0f);
        }
        cy_r += 62;

        /* Rainbow Hue + Saturation + Brightness Gradient Sliders */
        if (ui_hsv_slider(u, 8370, cx_r, cy_r, cw_r, 0, f->paint_h, f->paint_s, f->paint_v, &f->paint_h)) { forge_sync_hsv_to_rgb(f); f->color_mode = 1; }
        cy_r += lg ? 30 : 27;
        if (ui_hsv_slider(u, 8371, cx_r, cy_r, cw_r, 1, f->paint_h, f->paint_s, f->paint_v, &f->paint_s)) { forge_sync_hsv_to_rgb(f); f->color_mode = 1; }
        cy_r += lg ? 30 : 27;
        if (ui_hsv_slider(u, 8372, cx_r, cy_r, cw_r, 2, f->paint_h, f->paint_s, f->paint_v, &f->paint_v)) { forge_sync_hsv_to_rgb(f); f->color_mode = 1; }

        ry += ccard_h + 16;
    }

    ui_text(u, UI_FONT_SB, rx, ry, "COLOR MODE", UCOL_TEXT_SUB, 255); ry += 22;
    const char *cmodes[2] = { "Theme Colors", "Original RGB" };
    if (ui_segmented(u, 8400, rx, ry, rw, 38, cmodes, 2, &f->color_mode)) f->dirty = true;
    ry += 50;

    ui_text(u, UI_FONT_SB, rx, ry, "LIVING MOTION FX", UCOL_TEXT_SUB, 255); ry += 22;
    ui_round_rect(u, rx, ry, rw, 190, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    int fx_x = rx + 14, fx_w = rw - 28, fx_y = ry + 14;
    ui_text(u, UI_FONT_SM, fx_x, fx_y + 3, "3D Mouse Parallax", UCOL_TEXT, 255);
    if (ui_toggle(u, 8442, fx_x + fx_w - 44, fx_y, &f->live_parallax)) f->dirty = true;
    fx_y += 34;
    ui_text(u, UI_FONT_SM, fx_x, fx_y + 3, "Beat Neon Rim Glow", UCOL_TEXT, 255);
    if (ui_toggle(u, 8440, fx_x + fx_w - 44, fx_y, &f->beat_rim)) f->dirty = true;
    fx_y += 34;
    ui_text(u, UI_FONT_SM, fx_x, fx_y + 3, "Energy Scan Wave", UCOL_TEXT, 255);
    if (ui_toggle(u, 8443, fx_x + fx_w - 44, fx_y, &f->live_wave)) f->dirty = true;
    fx_y += 34;
    ui_text(u, UI_FONT_SM, fx_x, fx_y + 3, "Orbiting Aura Sparks", UCOL_TEXT, 255);
    if (ui_toggle(u, 8444, fx_x + fx_w - 44, fx_y, &f->live_sparks)) f->dirty = true;
    fx_y += 34;
    ui_text(u, UI_FONT_SM, fx_x, fx_y + 3, "Animated Whiskers", UCOL_TEXT, 255);
    if (ui_toggle(u, 8441, fx_x + fx_w - 44, fx_y, &f->whiskers)) f->dirty = true;
    ry += 206;

    ui_text(u, UI_FONT_SB, rx, ry, "OPTIONAL LIVING EYES", UCOL_TEXT_SUB, 255); ry += 22;
    const char *ecnt[3] = { "None", "1 Eye", "2 Eyes" };
    if (ui_segmented(u, 8410, rx, ry, rw, 38, ecnt, 3, &f->eye_count)) {
        if (f->eye_count == 1) { f->eye_x[0] = 0.50f; f->eye_y[0] = 0.50f; f->eye_w = 0.165f; f->eye_h = 0.145f; }
        else if (f->eye_count == 2) { f->eye_x[0] = 0.36f; f->eye_x[1] = 0.64f; f->eye_y[0] = f->eye_y[1] = 0.52f; f->eye_w = 0.115f; f->eye_h = 0.085f; }
        f->dirty = true;
    }
    ry += 48;

    if (f->eye_count > 0) {
        const char *esh[5] = { "Round", "Slit", "Fierce", "Cyber", "Star" };
        if (ui_segmented(u, 8420, rx, ry, rw, 36, esh, 5, &f->eye_shape)) f->dirty = true;
        ry += 46;

        ui_round_rect(u, rx, ry, rw, 142, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int ex_x = rx + 14, ex_w = rw - 28, ex_y = ry + 14;
        char vtxt[24];
        ui_text(u, UI_FONT_SM, ex_x, ex_y, "Eye Size", UCOL_TEXT, 255);
        snprintf(vtxt, sizeof(vtxt), "%d%%", (int)(f->eye_w / 0.115f * 100.0f));
        ui_text(u, UI_FONT_MONO, ex_x + ex_w - 46, ex_y + 2, vtxt, UCOL_TEXT_SUB, 255);
        ex_y += 24;
        float esz = f->eye_w;
        if (ui_slider(u, 8430, ex_x, ex_y, ex_w, &esz, 0.055f, 0.21f)) {
            f->eye_w = esz; f->eye_h = esz * 0.78f; f->dirty = true;
        }
        ex_y += 36;

        ui_text(u, UI_FONT_SM, ex_x, ex_y, "Eye Tilt", UCOL_TEXT, 255);
        snprintf(vtxt, sizeof(vtxt), "%+d\xc2\xb0", (int)(f->eye_tilt * 100.0f));
        ui_text(u, UI_FONT_MONO, ex_x + ex_w - 46, ex_y + 2, vtxt, UCOL_TEXT_SUB, 255);
        ex_y += 24;
        if (ui_slider(u, 8431, ex_x, ex_y, ex_w, &f->eye_tilt, -0.35f, 0.35f)) f->dirty = true;
        ry += 154;
    }

    int right_content_h = ry - start_ry + 18;
    f->right_scroll_max = (float)(right_content_h - body_h);
    if (f->right_scroll_max < 0.0f) f->right_scroll_max = 0.0f;
    ui_clip_pop(u);

    return saved;
}

#endif /* GLIMDESK_FORGE_H */
