/*
 * GazeDesk Native 3-Mode Character Forge (Pure C11)
 *   Mode 0: Build      — 12 presets (Cats, Mecha & Mythic), 10 head silhouettes, 10 headgear, 10 accessories,
 *                        8 markings, 8 expressions, proportions & 3 color rails
 *   Mode 1: From Image — Non-cat-assuming Living Image Engine: 4 extraction modes, 4 ASCII styles, zoom/pan, Flip H
 *   Mode 2: Paint      — Symmetrical 128x88 freehand ASCII brush with crisp nearest-neighbor grid & 12-step undo
 * Center stage renders razor-sharp LIVE ASCII in Build & From Image modes (zero blurry upscaling!)
 * with interactive draggable Living Eyes (0, 1, or 2) and 5 Living Motion FX.
 */

#ifndef GAZEDESK_FORGE_H
#define GAZEDESK_FORGE_H

#include "gazedesk_ui.h"
#include "gazedesk_platform.h"

#define FORGE_W 128
#define FORGE_H 88
#define FORGE_CELLS (FORGE_W * FORGE_H)
#define FORGE_UNDO_MAX 12
#define FORGE_STAGE_MAX_W 580
#define FORGE_STAGE_MAX_H 400

typedef struct {
    bool open;
    int mode;        /* 0=Build, 1=From Image, 2=Paint */
    int build_tab;   /* 0=Shape, 1=Head, 2=Face, 3=Colors */
    int cur_preset;
    bool show_guide; /* false=Crisp Live ASCII (default), true=Flat Sculpt Guide */
    char edit_id[64];
    bool want_pick_image;

    /* Left & right panel scroll */
    float left_scroll;
    float left_scroll_max;
    float right_scroll;
    float right_scroll_max;

    /* Build mode parameters (Cats, Mecha & Mythic modular parts) */
    int head_shape; /* 0=Plush Cat, 1=Fox/Wolf, 2=Mecha Helm, 3=CRT Screen, 4=AI Orb, 5=Owl, 6=Dragon, 7=Ghost, 8=Bear, 9=Drone */
    int ears_type;  /* 0=Cat, 1=Tall Fox, 2=Bunny, 3=Dragon Horns, 4=Antennas, 5=V-Fin, 6=Moth Plumes, 7=Bat Ears, 8=Halo, 9=Crown */
    int pattern;    /* 0=Solid, 1=Cheeks, 2=Stripes, 3=Owl/Panda, 4=Circuit, 5=Gem, 6=Blush, 7=Scars */
    int mouth;      /* 0=Cute :3, 1=Fang, 2=Snout, 3=Beak, 4=LED Visor, 5=CRT EQ, 6=Dragon Grin, 7=None */
    int accessory;  /* 0=None, 1=DJ Headset, 2=Cyber Shades, 3=Orbit Rings, 4=Mini Wings, 5=Flame Aura, 6=Bowtie, 7=Starry, 8=Armor Collar, 9=Cheek Vents */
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

    /* Paint mode */
    uint8_t paint_cells[FORGE_CELLS * 6];
    uint8_t undo_stack[FORGE_UNDO_MAX][FORGE_CELLS * 6];
    int undo_count;
    int brush_tool; /* 0=Body, 1=Mark, 2=Glow, 3=Erase */
    int brush_size; /* 0=S, 1=M, 2=L */
    bool mirror_x;
    bool painting_stroke;
    int last_px, last_py;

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

static void forge_init(ForgeState *f) {
    memset(f, 0, sizeof(*f));
    f->rng = 0x9E3779B9u;
    f->cutout_thresh = 0.26f;
    f->img_contrast = 1.20f;
    f->img_zoom = 1.0f;
    f->prop_w = 1.0f;
    f->prop_h = 1.0f;
    f->mirror_x = true;
    f->brush_size = 1;
    f->drag_eye = -1;
    forge_apply_preset(f, 1); /* Default to Mecha Unit-01 or Fox so Forge shows variety immediately */
}

static void forge_free(ForgeState *f) {
    free(f->img_rgba);
    f->img_rgba = NULL;
}

static void forge_push_undo(ForgeState *f) {
    if (f->undo_count >= FORGE_UNDO_MAX) {
        memmove(f->undo_stack[0], f->undo_stack[1], (size_t)(FORGE_UNDO_MAX - 1) * FORGE_CELLS * 6u);
        f->undo_count = FORGE_UNDO_MAX - 1;
    }
    memcpy(f->undo_stack[f->undo_count++], f->paint_cells, FORGE_CELLS * 6u);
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
    f->mode = 2;
    f->show_guide = false;
    f->undo_count = 0;
    f->left_scroll = 0.0f;
    f->right_scroll = 0.0f;
    f->open = true;
    f->dirty = true;
    return true;
}

/* Open ANY of the 30 built-in characters (Cats 0..9, Mecha 10..19, Mythic 20..29) as a crisp procedural SDF build! */
static void forge_open_builtin_style(ForgeState *f, int cat_style, int variant) {
    int st = (cat_style >= 0 && cat_style < NUM_CAT_STYLES) ? cat_style : 0;
    int vi = (variant >= 0 && variant < NUM_EYES) ? variant : 10;

    f->edit_id[0] = '\0';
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

/* ==================== PAINT MODE BRUSH ==================== */

static void forge_paint_dab(ForgeState *f, int gx, int gy) {
    int rad = (f->brush_size == 0) ? 2 : ((f->brush_size == 1) ? 4 : 7);
    uint32_t col = (f->brush_tool == 1) ? f->col_mark : ((f->brush_tool == 2) ? f->col_glow : f->col_body);
    uint8_t rr = (uint8_t)((col >> 16) & 255), gg = (uint8_t)((col >> 8) & 255), bb = (uint8_t)(col & 255);
    uint8_t reg = (f->brush_tool == 1) ? 2 : ((f->brush_tool == 2) ? 1 : 0);
    bool erase = (f->brush_tool == 3);

    int passes = f->mirror_x ? 2 : 1;
    for (int p = 0; p < passes; p++) {
        int cx = (p == 0) ? gx : (FORGE_W - 1 - gx);
        for (int dy = -rad; dy <= rad; dy++) {
            int y = gy + dy;
            if (y < 0 || y >= FORGE_H) continue;
            for (int dx = -rad; dx <= rad; dx++) {
                int x = cx + dx;
                if (x < 0 || x >= FORGE_W) continue;
                float d = hypotf((float)dx, (float)dy) / (float)(rad > 0 ? rad : 1);
                if (d > 1.0f) continue;
                uint8_t *c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
                if (erase) {
                    c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0;
                } else {
                    float soft = 1.0f - smoothf((d - 0.55f) / 0.45f);
                    uint8_t na = (uint8_t)clampf(soft * 255.0f, 0, 255);
                    if (na >= c[3] || c[3] == 0) {
                        c[0] = rr; c[1] = gg; c[2] = bb;
                        c[3] = na > c[3] ? na : c[3];
                        c[4] = reg;
                        c[5] = (uint8_t)clampf((0.62f + 0.34f * (1.0f - d)) * 255.0f, 0, 255);
                    }
                }
            }
        }
    }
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
        f->show_guide = false;
        if (f->mode == 2) {
            bool empty = true;
            for (int i = 0; i < FORGE_CELLS; i++) if (f->paint_cells[i * 6 + 3] > 0) { empty = false; break; }
            if (empty) memcpy(f->paint_cells, f->cells, sizeof(f->cells));
        }
        f->dirty = true;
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
    } else { /* PAINT MODE */
        ui_text(u, UI_FONT_XS, lx, ly, "BRUSH TOOL", UCOL_TEXT_DIM, 255); ly += 18;
        const char *tools[4] = { "Body", "Mark", "Glow", "Erase" };
        for (int i = 0; i < 4; i++) {
            int bw = (lw - 8) / 2;
            if (ui_btn(u, 8200 + i, lx + (i % 2) * (bw + 8), ly + (i / 2) * 34, bw, 28, tools[i], UI_BTN_ACCENT_OUTLINE, f->brush_tool == i)) {
                f->brush_tool = i;
            }
        }
        ly += 76;

        ui_text(u, UI_FONT_XS, lx, ly, "BRUSH SIZE", UCOL_TEXT_DIM, 255); ly += 18;
        const char *bsz[3] = { "Small", "Medium", "Large" };
        ui_segmented(u, 8210, lx, ly, lw, 30, bsz, 3, &f->brush_size);
        ly += 42;

        ui_text(u, UI_FONT_SM, lx, ly + 3, "Mirror Symmetry (X)", UCOL_TEXT, 255);
        ui_toggle(u, 8215, lx + lw - 38, ly, &f->mirror_x);
        ly += 38;

        ui_text(u, UI_FONT_XS, lx, ly, "BRUSH COLOR", UCOL_TEXT_DIM, 255); ly += 22;
        uint32_t *cur_col = (f->brush_tool == 1) ? &f->col_mark : ((f->brush_tool == 2) ? &f->col_glow : &f->col_body);
        for (int c = 0; c < 8; c++) {
            int sx = lx + 14 + c * 31;
            bool sel = (*cur_col == PAL_SW[c]);
            bool hov = ui_in_rect(u, sx - 12, ly - 12, 24, 24);
            if (hov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) *cur_col = PAL_SW[c]; }
            ui_circle(u, (float)sx, (float)ly, sel ? 10.0f : 8.5f, PAL_SW[c], 255, UCOL_TEXT, sel ? 255 : 0, 2.0f);
        }
        ly += 34;

        int bw = (lw - 8) / 2;
        if (ui_btn(u, 8220, lx, ly, bw, 32, "Undo", UI_BTN_SECONDARY, false)) {
            if (f->undo_count > 0) {
                memcpy(f->paint_cells, f->undo_stack[--f->undo_count], FORGE_CELLS * 6u);
                f->dirty = true;
            }
        }
        if (ui_btn(u, 8221, lx + bw + 8, ly, bw, 32, "Clear", UI_BTN_DANGER, false)) {
            forge_push_undo(f);
            memset(f->paint_cells, 0, sizeof(f->paint_cells));
            f->dirty = true;
        }
        ly += 42;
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

    /* ==================== CENTER CRISP HIGH-RES ASCII STAGE ==================== */
    int cw = mid_w - 36;
    if (cw > FORGE_STAGE_MAX_W) cw = FORGE_STAGE_MAX_W;
    if (cw < 240) cw = 240;
    int ch = (cw * 100) / 160; /* Matches 192*6 : 100*7 (~1.645:1) ASCII frame cleanly! */
    if (ch > body_h - 110) { ch = body_h - 110; cw = (ch * 160) / 100; }
    if (cw > FORGE_STAGE_MAX_W) cw = FORGE_STAGE_MAX_W;
    if (ch > FORGE_STAGE_MAX_H) ch = FORGE_STAGE_MAX_H;
    int cx = mid_x + (mid_w - cw) / 2;
    int cy = body_y + (body_h - ch - 20) / 2 + 10;

    /* Top bar above center stage: crisp mode badge + Live ASCII / Guide view switch */
    if (!(f->mode == 1 && !f->img_rgba)) {
        const char *mode_pill = (f->mode == 0) ? "BUILD · LIVE" : ((f->mode == 1) ? "IMAGE · LIVE" : "PAINT · 128x88");
        ui_round_rect(u, cx, cy - 36, 114, 24, 7.0f, UCOL_ACCENT_BG, 235, UCOL_ACCENT_LINE, 255);
        ui_text_center(u, UI_FONT_MONO, cx, cy - 36, 114, 24, mode_pill, UCOL_ACCENT, 255);

        int vmode = f->show_guide ? 1 : 0;
        const char *vlabs[2] = { (f->mode == 2) ? "Paint Grid" : "Live ASCII", (f->mode == 2) ? "Live ASCII" : "Guide" };
        if (ui_segmented(u, 8280, cx + cw - 170, cy - 38, 170, 28, vlabs, 2, &vmode)) {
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
        ui_circle(u, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 24.0f, UCOL_ACCENT_BG, 255, UCOL_ACCENT_LINE, 255, 1.5f);
        ui_draw_icon(u, UI_ICON_UPLOAD, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 20.0f, UCOL_ACCENT, 255);
        ui_text_center(u, UI_FONT_MD, cx, cy + ch / 2 - 6, cw, 22, "Turn Any Image Into a Living ASCII Companion", UCOL_TEXT, 255);
        ui_text_center(u, UI_FONT_XS, cx, cy + ch / 2 + 18, cw, 18, "Anime, portraits, logos, planets, pets — Ink Sketch, Neon Edges & 3D Parallax.", UCOL_TEXT_SUB, 255);
        if (ui_btn(u, 8290, cx + (cw - 200) / 2, cy + ch / 2 + 48, 200, 36, "Choose Image File...", UI_BTN_PRIMARY, false)) {
            f->want_pick_image = true;
        }
    } else {
        bool draw_live_ascii = (f->mode == 2) ? f->show_guide : !f->show_guide;
        if (draw_live_ascii && prev_eng->cchar.valid) {
            /* RAZOR-SHARP FULL-RESOLUTION LIVE ASCII RIGHT IN THE BIG CENTER CANVAS! */
            blit_to_screen(prev_eng, f->stage_fb, cw, ch, f->stage_xmap);
            ui_blit_rounded(u, cx, cy, cw, ch, 12.0f, f->stage_fb, cw, ch);
        } else {
            /* Crisp nearest-neighbor studio pixel grid (ZERO muddy bilinear smear!) */
            ui_blit_rounded(u, cx, cy, cw, ch, 12.0f, f->sculpt_fb, FORGE_W, FORGE_H);
            if (f->mode == 2 && f->mirror_x) {
                ui_fill_rect(u, cx + cw / 2, cy + 8, 1, ch - 16, UCOL_ACCENT, 70);
            }
        }

        /* Interactive draggable eye rings (subtle crosshair unless hovered/dragging so ASCII stays super clean!) */
        bool stage_hov = ui_in_rect(u, cx, cy, cw, ch);
        bool over_eye = false;
        for (int ei = 0; ei < f->eye_count; ei++) {
            float ex = (float)cx + f->eye_x[ei] * (float)cw;
            float ey = (float)cy + f->eye_y[ei] * (float)ch;
            float r = (f->eye_w * (float)cw * 0.56f + f->eye_h * (float)ch * 0.74f) * 0.5f;
            if (hypotf((float)u->mx - ex, (float)u->my - ey) <= r + 8.0f) {
                over_eye = true;
                u->cursor = UI_CURSOR_MOVE;
                if (u->pressed && f->drag_eye < 0) { f->drag_eye = ei; u->active_id = 8300 + ei; }
            }
        }
        if (f->drag_eye >= 0) {
            if (u->down) {
                u->cursor = UI_CURSOR_MOVE;
                float nu = clampf((float)(u->mx - cx) / (float)cw, 0.12f, 0.88f);
                float nv = clampf((float)(u->my - cy) / (float)ch, 0.12f, 0.88f);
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

        if (f->mode == 2 && f->drag_eye < 0 && !over_eye && stage_hov) {
            u->cursor = UI_CURSOR_CROSS;
            int gx = (int)(((float)(u->mx - cx) / (float)cw) * (float)FORGE_W);
            int gy = (int)(((float)(u->my - cy) / (float)ch) * (float)FORGE_H);
            if (u->pressed) {
                forge_push_undo(f);
                f->painting_stroke = true;
                f->last_px = gx; f->last_py = gy;
                forge_paint_dab(f, gx, gy);
            } else if (u->down && f->painting_stroke) {
                int steps = abs(gx - f->last_px) + abs(gy - f->last_py) + 1;
                if (steps > 64) steps = 64;
                for (int s = 1; s <= steps; s++) {
                    forge_paint_dab(f, f->last_px + ((gx - f->last_px) * s) / steps,
                                       f->last_py + ((gy - f->last_py) * s) / steps);
                }
                f->last_px = gx; f->last_py = gy;
            }
        }
        if (!u->down) f->painting_stroke = false;

        /* Draw clean eye handles when hovered/dragging or in Solid Guide mode */
        if (stage_hov || f->drag_eye >= 0 || !draw_live_ascii) {
            for (int ei = 0; ei < f->eye_count; ei++) {
                float ex = (float)cx + f->eye_x[ei] * (float)cw;
                float ey = (float)cy + f->eye_y[ei] * (float)ch;
                float r = (f->eye_w * (float)cw * 0.54f + f->eye_h * (float)ch * 0.70f) * 0.5f;
                bool act = (f->drag_eye == ei);
                ui_circle(u, ex, ey, r, UCOL_ACCENT, act ? 36 : 12, UCOL_ACCENT, act ? 245 : 155, act ? 2.0f : 1.3f);
                ui_circle(u, ex, ey, 2.5f, UCOL_ACCENT, 220, 0, 0, 0);
            }
        }
    }

    const char *hint = (f->mode == 1)
        ? "Drag to frame image · Scroll to zoom · Toggle Living Motion FX on the right"
        : ((f->mode == 2) ? "Paint directly on the grid · Live ASCII updates on the right · Drag green rings for eyes"
                          : "Live high-res ASCII preview · Hover canvas to drag eye placement · Switch parts on the left");
    ui_text_center(u, UI_FONT_XS, mid_x, cy + ch + 14, mid_w, 18, hint, UCOL_TEXT_DIM, 255);

    /* ==================== RIGHT PANEL (LIVING FX + RIGGING) ==================== */
    if (ui_in_rect(u, right_x, body_y, right_w, body_h) && u->wheel != 0) f->right_scroll -= (float)u->wheel * 34.0f;
    if (f->right_scroll < 0.0f) f->right_scroll = 0.0f;
    if (f->right_scroll > f->right_scroll_max) f->right_scroll = f->right_scroll_max;

    ui_clip_push(u, right_x + 1, body_y, right_w - 2, body_h - 1);
    int rx = right_x + 16, rw = right_w - 32;
    int start_ry = body_y + 16 - (int)lrintf(f->right_scroll);
    int ry = start_ry;

    /* In Paint mode, show crisp Live ASCII preview box on the right while painting on the grid */
    if (f->mode == 2 && prev_eng->cchar.valid) {
        ui_text(u, UI_FONT_XS, rx, ry, "LIVE ASCII OUTPUT", UCOL_TEXT_DIM, 255); ry += 18;
        int pw = rw; if (pw > 272) pw = 272;
        int ph = 160;
        blit_to_screen(prev_eng, f->preview_fb, pw, ph, f->preview_xmap);
        ui_round_rect(u, rx - 1, ry - 1, pw + 2, ph + 2, 11.0f, UCOL_BG_WELL, 255, UCOL_LINE_STRONG, 255);
        ui_blit_rounded(u, rx, ry, pw, ph, 10.0f, f->preview_fb, pw, ph);
        ry += ph + 16;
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

#endif /* GAZEDESK_FORGE_H */
