/*
 * GazeDesk Native 3-Mode Character Forge (Pure C11)
 *   Mode 0: Build      — 10 presets, 8 heads, 8 ears, 8 patterns, 8 mouths, 8 accessories, proportions & 3 color rails
 *   Mode 1: From Image — Non-cat-assuming Living Image Engine: 4 extraction modes (Auto Cutout / Ink Sketch / Luma Pop / Soft Frame),
 *                        4 ASCII art styles (Full Color / Theme Tint / Neon Edges / Duotone), zoom/pan framing, Flip H
 *   Mode 2: Paint      — Symmetrical 128x88 freehand ASCII brush with 12-step undo & existing character editing
 * All modes support 5 Living Animation FX (3D Mouse Parallax, Beat Neon Rim, Energy Scan Wave, Aura Sparks, Whiskers)
 * + optional draggable Living Eyes (0, 1, or 2) + live 60 FPS native ASCII Engine preview.
 */

#ifndef GAZEDESK_FORGE_H
#define GAZEDESK_FORGE_H

#include "gazedesk_ui.h"
#include "gazedesk_platform.h"

#define FORGE_W 128
#define FORGE_H 88
#define FORGE_CELLS (FORGE_W * FORGE_H)
#define FORGE_UNDO_MAX 12

typedef struct {
    bool open;
    int mode;      /* 0=Build, 1=From Image, 2=Paint */
    int build_tab; /* 0=Shape, 1=Head, 2=Face, 3=Colors */
    int cur_preset;
    char edit_id[64];
    bool want_pick_image;

    /* Left panel scroll (for rich Build / Image / Paint controls) */
    float left_scroll;
    float left_scroll_max;
    float right_scroll;
    float right_scroll_max;

    /* Build mode parameters */
    int head_shape; /* 0=Plush, 1=Fox, 2=Feline, 3=Mecha, 4=Ghost, 5=Bear, 6=Skull, 7=Slime */
    int ears_type;  /* 0=Cat, 1=Tall Fox, 2=Bunny, 3=Horns, 4=Antennas, 5=Halo, 6=Crown, 7=None */
    int pattern;    /* 0=Solid, 1=Cheeks, 2=Stripes, 3=Mask, 4=Gem, 5=Circuit, 6=Blush, 7=Scars */
    int mouth;      /* 0=Cute :3, 1=Fang, 2=Snout, 3=Beak, 4=Visor, 5=Grin, 6=Stitched, 7=None */
    int accessory;  /* 0=None, 1=Shades, 2=Bowtie, 3=Headset, 4=Starry, 5=Flames, 6=Wings, 7=Collar */
    float prop_w;   /* 0.72..1.28 */
    float prop_h;   /* 0.72..1.28 */
    uint32_t col_body;
    uint32_t col_mark;
    uint32_t col_glow;

    /* Unique Living Image mode parameters */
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

    /* Output VGCH cells + 2D visual sculpt buffer + live ASCII preview */
    uint8_t cells[FORGE_CELLS * 6];
    uint32_t sculpt_fb[FORGE_W * FORGE_H];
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

static void forge_apply_preset(ForgeState *f, int idx) {
    if (idx < 0) idx = 9;
    if (idx > 9) idx = 0;
    f->cur_preset = idx;
    f->mode = 0;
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
        case 0: /* Cyber Fox */
            f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 0; f->accessory = 3;
            f->col_body = 0xF58634u; f->col_mark = 0xFCE8D5u; f->col_glow = 0x38BDF8u;
            f->eye_shape = 1; f->eye_tilt = 0.14f; f->whiskers = true; f->color_mode = 1;
            break;
        case 1: /* Astral Ghost */
            f->head_shape = 4; f->ears_type = 5; f->pattern = 4; f->mouth = 7; f->accessory = 4;
            f->col_body = 0xB8C7F0u; f->col_mark = 0xE8F1FFu; f->col_glow = 0xC084FCu;
            f->eye_shape = 4; f->eye_tilt = 0.0f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 2: /* Mecha Bunny */
            f->head_shape = 3; f->ears_type = 2; f->pattern = 5; f->mouth = 4; f->accessory = 0;
            f->col_body = 0xC8D4E8u; f->col_mark = 0x38BDF8u; f->col_glow = 0x8FE64Cu;
            f->eye_shape = 3; f->eye_tilt = 0.06f; f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        case 3: /* Red Panda */
            f->head_shape = 5; f->ears_type = 0; f->pattern = 3; f->mouth = 2; f->accessory = 2;
            f->col_body = 0xD95D39u; f->col_mark = 0xFFF2E2u; f->col_glow = 0xF59E0Bu;
            f->eye_shape = 0; f->eye_tilt = 0.04f; f->whiskers = true; f->color_mode = 1;
            break;
        case 4: /* Void Demon */
            f->head_shape = 2; f->ears_type = 3; f->pattern = 7; f->mouth = 1; f->accessory = 5;
            f->col_body = 0x5B3A70u; f->col_mark = 0xE0485Au; f->col_glow = 0xF87171u;
            f->eye_shape = 2; f->eye_tilt = 0.22f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
            break;
        case 5: /* Cozy Bear */
            f->head_shape = 5; f->ears_type = 0; f->pattern = 6; f->mouth = 2; f->accessory = 2;
            f->col_body = 0xC89F72u; f->col_mark = 0xF5E3C8u; f->col_glow = 0x8FE64Cu;
            f->eye_shape = 0; f->eye_tilt = 0.0f; f->whiskers = false; f->color_mode = 1;
            break;
        case 6: /* Shadow Owl */
            f->head_shape = 0; f->ears_type = 1; f->pattern = 2; f->mouth = 3; f->accessory = 6;
            f->col_body = 0x6B7491u; f->col_mark = 0xD8DFEEu; f->col_glow = 0xFACC15u;
            f->eye_shape = 0; f->eye_tilt = -0.05f; f->eye_w = 0.13f; f->eye_h = 0.10f; f->whiskers = false; f->color_mode = 1;
            break;
        case 7: /* Pixel Slime */
            f->head_shape = 7; f->ears_type = 6; f->pattern = 6; f->mouth = 0; f->accessory = 4;
            f->col_body = 0x4CE68Fu; f->col_mark = 0xC4FFD9u; f->col_glow = 0x38BDF8u;
            f->eye_shape = 4; f->eye_tilt = 0.0f; f->eye_y[0] = 0.56f; f->eye_y[1] = 0.56f; f->whiskers = false; f->color_mode = 1;
            break;
        case 8: /* Astro Bot */
            f->head_shape = 3; f->ears_type = 4; f->pattern = 5; f->mouth = 4; f->accessory = 1;
            f->col_body = 0xE2E8F0u; f->col_mark = 0x475569u; f->col_glow = 0x38BDF8u;
            f->eye_shape = 3; f->eye_tilt = 0.0f; f->whiskers = false; f->color_mode = 1; f->live_wave = true;
            break;
        default: /* Dragon */
            f->head_shape = 6; f->ears_type = 3; f->pattern = 7; f->mouth = 5; f->accessory = 6;
            f->col_body = 0xB91C1Cu; f->col_mark = 0xFDE68Au; f->col_glow = 0xFB923Cu;
            f->eye_shape = 2; f->eye_tilt = 0.24f; f->whiskers = false; f->color_mode = 1; f->live_sparks = true;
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
    forge_apply_preset(f, 0);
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

/* Load an already-created .vgch file directly into Forge so the user can customize it! */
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

    /* Resample into 128x88 paint_cells cleanly */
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
    f->mode = 2; /* Paint & Customize */
    f->undo_count = 0;
    f->left_scroll = 0.0f;
    f->right_scroll = 0.0f;
    f->open = true;
    f->dirty = true;
    return true;
}

/* Open ANY built-in character (0..11) as a razor-sharp procedural SDF model in Forge —
 * ZERO blurry ASCII-of-ASCII resampling or pixel glitches! */
static void forge_open_builtin_style(ForgeState *f, int cat_style, int variant) {
    int st = (cat_style >= 0 && cat_style < NUM_CAT_STYLES) ? cat_style : 0;
    int vi = (variant >= 0 && variant < NUM_EYES) ? variant : 10;
    bool classic = (st >= 6);
    int sub = st % 6; /* 0=tabby, 1=lynx, 2=siamese, 3=kawaii, 4=cyber, 5=panther */

    f->edit_id[0] = '\0'; /* saves as new custom character */
    f->mode = 0;
    f->build_tab = 0;
    f->left_scroll = 0.0f;
    f->right_scroll = 0.0f;
    f->prop_w = classic ? 0.94f : 1.04f;
    f->prop_h = classic ? 0.96f : 1.00f;
    f->accessory = 0;
    f->eye_count = 2;
    f->eye_x[0] = 0.35f; f->eye_y[0] = 0.51f;
    f->eye_x[1] = 0.65f; f->eye_y[1] = 0.51f;
    f->eye_w = classic ? 0.112f : 0.125f;
    f->eye_h = classic ? 0.080f : 0.095f;
    f->eye_tilt = classic ? 0.16f : 0.06f;
    f->whiskers = true;
    f->beat_rim = true;
    f->live_parallax = true;
    f->live_wave = (sub == 4);
    f->live_sparks = (sub == 3 || sub == 5);
    f->color_mode = 0; /* respects user's live Color Theme right away! */

    /* Pull clean RGB colors from active theme so sculpt canvas matches theme immediately */
    if (vi == 0) {
        f->col_body = 0xE07078u; f->col_mark = 0xF8D4D8u; f->col_glow = 0xF87171u;
    } else {
        uint32_t b0 = ((uint32_t)INKS[vi][0][0][0] << 16) | ((uint32_t)INKS[vi][0][0][1] << 8) | (uint32_t)INKS[vi][0][0][2];
        uint32_t m0 = ((uint32_t)INKS[vi][2][0][0] << 16) | ((uint32_t)INKS[vi][2][0][1] << 8) | (uint32_t)INKS[vi][2][0][2];
        uint32_t g0 = ((uint32_t)INKS[vi][1][0][0] << 16) | ((uint32_t)INKS[vi][1][0][1] << 8) | (uint32_t)INKS[vi][1][0][2];
        f->col_body = b0; f->col_mark = m0; f->col_glow = g0;
    }

    switch (sub) {
        case 0: /* Tabby */
            f->head_shape = classic ? 2 : 0; f->ears_type = 0; f->pattern = 2; f->mouth = 0; f->eye_shape = classic ? 1 : 0;
            break;
        case 1: /* Lynx */
            f->head_shape = 1; f->ears_type = 1; f->pattern = 1; f->mouth = 0; f->eye_shape = 1;
            break;
        case 2: /* Siamese */
            f->head_shape = 2; f->ears_type = 1; f->pattern = 3; f->mouth = 0; f->eye_shape = classic ? 2 : 1;
            break;
        case 3: /* Kawaii */
            f->head_shape = 0; f->ears_type = 0; f->pattern = 6; f->mouth = 0; f->eye_shape = 4;
            f->eye_w = 0.138f; f->eye_h = 0.108f; f->eye_tilt = 0.0f;
            break;
        case 4: /* Cyber */
            f->head_shape = 3; f->ears_type = 0; f->pattern = 5; f->mouth = 4; f->eye_shape = 3;
            break;
        default: /* Panther */
            f->head_shape = 2; f->ears_type = 0; f->pattern = 0; f->mouth = 1; f->eye_shape = classic ? 2 : 1;
            f->col_body = 0x525B70u;
            break;
    }
    f->open = true;
    f->dirty = true;
}

/* ==================== PROCEDURAL MODULAR BUILDER (8x8x8x8x8) ==================== */

static void forge_bake_build(ForgeState *f) {
    float br = (float)((f->col_body >> 16) & 255), bg = (float)((f->col_body >> 8) & 255), bb = (float)(f->col_body & 255);
    float mr = (float)((f->col_mark >> 16) & 255), mg = (float)((f->col_mark >> 8) & 255), mb = (float)(f->col_mark & 255);
    float gr = (float)((f->col_glow >> 16) & 255), gg = (float)((f->col_glow >> 8) & 255), gb = (float)(f->col_glow & 255);
    float inv_pw = 1.0f / clampf(f->prop_w, 0.72f, 1.28f);
    float inv_ph = 1.0f / clampf(f->prop_h, 0.72f, 1.28f);

    for (int y = 0; y < FORGE_H; y++) {
        float v = ((float)y + 0.5f) / (float)FORGE_H;
        float py = (v - 0.55f) * 2.0f * inv_ph;
        for (int x = 0; x < FORGE_W; x++) {
            float u = ((float)x + 0.5f) / (float)FORGE_W;
            float px = (u - 0.50f) * 2.0f * inv_pw;
            float ax = fabsf(px);

            /* 1. Head Shape (8 styles) */
            float d_head = 1.0f;
            if (f->head_shape == 0) { /* Plush */
                float d1 = hypotf(px / 0.62f, (py - 0.04f) / 0.56f) - 1.0f;
                float d2 = hypotf((ax - 0.34f) / 0.30f, (py - 0.22f) / 0.26f) - 1.0f;
                d_head = (d1 < d2 ? d1 : d2) * 0.45f;
            } else if (f->head_shape == 1) { /* Fox */
                float w = 0.62f + 0.14f * expf(-powf((py - 0.14f) / 0.26f, 2.0f)) - 0.28f * clamp01((py - 0.22f) / 0.55f);
                d_head = (hypotf(px / fmaxf(0.18f, w), (py - 0.05f) / 0.56f) - 1.0f) * 0.42f;
            } else if (f->head_shape == 2) { /* Feline */
                float w = 0.56f - 0.16f * clamp01((py - 0.15f) / 0.55f);
                d_head = (hypotf(px / w, (py - 0.04f) / 0.58f) - 1.0f) * 0.42f;
            } else if (f->head_shape == 3) { /* Mecha */
                d_head = forge_sd_box(px, py - 0.05f, 0.56f, 0.50f, 0.14f);
            } else if (f->head_shape == 4) { /* Ghost */
                float wave = 0.07f * sinf(px * 13.0f);
                float d_top = hypotf(px / 0.54f, (py + 0.04f) / 0.56f) - 1.0f;
                float d_bot = forge_sd_box(px, py - 0.24f, 0.54f, 0.42f + wave, 0.08f);
                d_head = (py < 0.0f ? d_top * 0.45f : fminf(d_top * 0.45f, d_bot));
            } else if (f->head_shape == 5) { /* Bear */
                d_head = (hypotf(px / 0.66f, (py - 0.06f) / 0.56f) - 1.0f) * 0.46f;
            } else if (f->head_shape == 6) { /* Skull / Dragon */
                float cr = (hypotf(px / 0.58f, (py + 0.06f) / 0.48f) - 1.0f) * 0.42f;
                float jaw = forge_sd_box(px, py - 0.34f, 0.34f, 0.24f, 0.09f);
                d_head = fminf(cr, jaw);
            } else { /* Slime blob */
                float w = 0.52f + 0.24f * clamp01((py + 0.25f) / 0.85f);
                d_head = (hypotf(px / w, (py - 0.12f) / 0.50f) - 1.0f) * 0.44f;
            }

            /* 2. Ears & Headgear (8 styles) */
            float d_ear = 1.0f, d_in_ear = 1.0f;
            bool ear_is_glow = false;
            if (f->ears_type == 0) { /* Cat */
                d_ear    = forge_sd_tri(ax, py, 0.16f, -0.32f, 0.54f, -0.82f, 0.58f, -0.14f);
                d_in_ear = forge_sd_tri(ax, py, 0.25f, -0.36f, 0.49f, -0.69f, 0.51f, -0.22f);
            } else if (f->ears_type == 1) { /* Tall Fox */
                d_ear    = forge_sd_tri(ax, py, 0.14f, -0.32f, 0.52f, -1.00f, 0.62f, -0.10f);
                d_in_ear = forge_sd_tri(ax, py, 0.24f, -0.36f, 0.48f, -0.84f, 0.53f, -0.18f);
            } else if (f->ears_type == 2) { /* Bunny */
                float bx = (ax - 0.30f) * 0.94f - (py + 0.66f) * 0.18f;
                float by = (ax - 0.30f) * 0.18f + (py + 0.66f) * 0.94f;
                d_ear    = (hypotf(bx / 0.17f, by / 0.42f) - 1.0f) * 0.20f;
                d_in_ear = (hypotf(bx / 0.09f, by / 0.30f) - 1.0f) * 0.14f;
            } else if (f->ears_type == 3) { /* Horns */
                d_ear = forge_sd_tri(ax, py, 0.20f, -0.36f, 0.68f, -0.96f, 0.48f, -0.22f);
                if (py < -0.58f) ear_is_glow = true;
            } else if (f->ears_type == 4) { /* Antennas */
                float stem = forge_sd_box(ax - 0.34f, py + 0.66f, 0.035f, 0.24f, 0.01f);
                float orb  = hypotf(ax - 0.34f, py + 0.92f) - 0.09f;
                d_ear = fminf(stem, orb);
                if (orb < 0.02f) ear_is_glow = true;
            } else if (f->ears_type == 5) { /* Halo */
                d_ear = fabsf(hypotf(px / 0.44f, (py + 0.78f) / 0.11f) - 1.0f) * 0.18f - 0.03f;
                ear_is_glow = true;
            } else if (f->ears_type == 6) { /* Royal Crown */
                float base = forge_sd_box(px, py + 0.56f, 0.38f, 0.10f, 0.02f);
                float p1 = forge_sd_tri(px, py, -0.36f, -0.54f, -0.30f, -0.88f, -0.10f, -0.54f);
                float p2 = forge_sd_tri(px, py, -0.14f, -0.54f,  0.00f, -0.95f,  0.14f, -0.54f);
                float p3 = forge_sd_tri(px, py,  0.10f, -0.54f,  0.30f, -0.88f,  0.36f, -0.54f);
                d_ear = fminf(fminf(base, p1), fminf(p2, p3));
                ear_is_glow = true;
            }

            /* 3. Optional Silhouette Accessories (Headset / Bowtie / Wings / Flames / Collar) */
            float d_acc = 1.0f;
            bool acc_glow = false, acc_mark = false;
            if (f->accessory == 2) { /* Bowtie below chin */
                float t1 = forge_sd_tri(ax, py, 0.0f, 0.64f, 0.30f, 0.50f, 0.30f, 0.78f);
                float kn = hypotf(px, py - 0.64f) - 0.08f;
                d_acc = fminf(t1, kn);
                acc_glow = true;
            } else if (f->accessory == 3) { /* Gaming Headset */
                float band = fabsf(hypotf(px / 0.66f, (py + 0.02f) / 0.64f) - 1.0f) * 0.45f - 0.04f;
                if (py > 0.04f) band = 1.0f;
                float cup = forge_sd_box(ax - 0.64f, py - 0.04f, 0.11f, 0.24f, 0.06f);
                d_acc = fminf(band, cup);
                acc_glow = (ax > 0.68f); acc_mark = !acc_glow;
            } else if (f->accessory == 5) { /* Flame Aura Wisps */
                float fl = forge_sd_tri(ax, py, 0.45f, 0.25f, 0.90f, -0.42f + 0.08f * sinf(px * 12.0f), 0.72f, 0.48f);
                d_acc = fl;
                acc_glow = true;
            } else if (f->accessory == 6) { /* Mini Wings */
                float w1 = forge_sd_tri(ax, py, 0.52f, 0.14f, 1.02f, -0.26f, 0.90f, 0.34f);
                float w2 = forge_sd_tri(ax, py, 0.54f, 0.26f, 0.96f, 0.18f, 0.78f, 0.50f);
                d_acc = fminf(w1, w2);
                acc_mark = true;
            } else if (f->accessory == 7) { /* Spike Collar */
                float col_b = forge_sd_box(px, py - 0.62f, 0.42f, 0.08f, 0.04f);
                float bell  = hypotf(px, py - 0.72f) - 0.09f;
                d_acc = fminf(col_b, bell);
                acc_glow = (bell < 0.01f); acc_mark = !acc_glow;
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
                if (acc_glow) { cr = gr; cg = gg; cb = gb; reg = 1; lum = clamp01(lum + 0.24f); }
                else if (acc_mark) { cr = mr; cg = mg; cb = mb; reg = 2; }
            } else if (d_ear < d_head && ear_is_glow) {
                cr = gr; cg = gg; cb = gb; reg = 1; lum = clamp01(lum + 0.26f);
            } else if (d_in_ear < 0.0f && d_head > -0.02f) {
                cr = mr; cg = mg; cb = mb; reg = 2; lum = clamp01(lum * 0.92f + 0.12f);
            }

            /* 4. Face Patterns (8 styles) */
            if (d_head < 0.0f) {
                if (f->pattern == 1) { /* Cheeks */
                    float ch = smoothf(1.0f - hypotf((ax - 0.34f) / 0.24f, (py - 0.28f) / 0.20f));
                    float mz = smoothf(1.0f - hypotf(px / 0.32f, (py - 0.34f) / 0.22f));
                    float k = fmaxf(ch, mz);
                    if (k > 0.2f) { cr = mixf(cr, mr, k * 0.85f); cg = mixf(cg, mg, k * 0.85f); cb = mixf(cb, mb, k * 0.85f); if (k > 0.55f) reg = 2; }
                } else if (f->pattern == 2) { /* Stripes */
                    float st = expf(-powf((ax - 0.06f) / 0.05f, 2.0f)) * smoothf((-0.18f - py) / 0.20f);
                    float st2 = expf(-powf((ax - 0.20f) / 0.045f, 2.0f)) * smoothf((-0.14f - py) / 0.22f);
                    float side = smoothf((ax - 0.34f) / 0.18f) * (0.5f + 0.5f * sinf(py * 24.0f));
                    float k = clamp01(st + st2 + side * 0.55f);
                    if (k > 0.25f) { lum *= (1.0f - 0.38f * k); cr = mixf(cr, mr, k * 0.45f); cg = mixf(cg, mg, k * 0.45f); cb = mixf(cb, mb, k * 0.45f); }
                } else if (f->pattern == 3) { /* Bandit Mask */
                    float msk = smoothf(1.0f - hypotf(px / 0.44f, (py - 0.04f) / 0.22f));
                    float low = smoothf(1.0f - hypotf(px / 0.38f, (py - 0.36f) / 0.22f));
                    if (msk > 0.3f) { cr = mixf(cr, mr, 0.25f); cg = mixf(cg, mg, 0.25f); cb = mixf(cb, mb, 0.25f); lum *= 0.65f; }
                    if (low > 0.35f) { cr = mr; cg = mg; cb = mb; reg = 2; lum = clamp01(lum + 0.15f); }
                } else if (f->pattern == 4) { /* Forehead Gem */
                    if (fabsf(px) * 1.4f + fabsf(py + 0.24f) * 1.1f < 0.13f) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.96f; }
                } else if (f->pattern == 5) { /* Circuit */
                    bool l1 = fabsf(ax - 0.42f) < 0.024f && py > -0.25f && py < 0.28f;
                    bool l2 = fabsf(py + 0.26f) < 0.024f && ax < 0.28f;
                    if (l1 || l2) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.94f; }
                } else if (f->pattern == 6) { /* Kawaii Rosy Blush */
                    float bl = smoothf(1.0f - hypotf((ax - 0.34f) / 0.16f, (py - 0.18f) / 0.09f));
                    if (bl > 0.1f) { cr = mixf(cr, 255.0f, bl * 0.65f); cg = mixf(cg, 125.0f, bl * 0.55f); cb = mixf(cb, 155.0f, bl * 0.55f); }
                } else if (f->pattern == 7) { /* Battle Scars */
                    float s1 = fabsf((px - 0.24f) * 0.85f + (py + 0.04f) * 0.52f);
                    if (s1 < 0.020f && py > -0.30f && py < 0.24f) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.90f; }
                }
            }

            /* Overlay Accessories on Face (Shades / Starry Freckles) */
            if (f->accessory == 1) { /* Cyber Shades */
                float lens = forge_sd_box(ax - 0.26f, py + 0.02f, 0.20f, 0.12f, 0.04f);
                float bridge = forge_sd_box(px, py + 0.02f, 0.46f, 0.03f, 0.01f);
                if (lens < 0.0f || bridge < 0.0f) {
                    cr = mixf(18.0f, gr, 0.35f); cg = mixf(22.0f, gg, 0.35f); cb = mixf(32.0f, gb, 0.35f);
                    lum = (lens > -0.028f) ? 0.92f : 0.42f;
                    if (lens > -0.028f) { cr = gr; cg = gg; cb = gb; reg = 1; }
                }
            } else if (f->accessory == 4 && d_head < -0.04f) { /* Starry Freckles */
                uint32_t hsh = (uint32_t)(x * 73856093u ^ y * 19349663u);
                if ((hsh & 127u) == 0u) { cr = gr; cg = gg; cb = gb; reg = 1; lum = 0.98f; }
            }

            /* 5. Nose & Mouth (8 styles) */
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
                } else if (f->mouth == 2) { /* Snout */
                    if (hypotf(px / 0.24f, (ny - 0.06f) / 0.17f) < 1.0f) { cr = mr; cg = mg; cb = mb; reg = 2; lum = clamp01(lum + 0.12f); }
                    if (hypotf(px / 0.09f, (ny + 0.01f) / 0.06f) < 1.0f) { cr = 44; cg = 34; cb = 32; lum = 0.32f; }
                } else if (f->mouth == 3) { /* Beak */
                    if (forge_sd_tri(px, ny, -0.14f, -0.02f, 0.14f, -0.02f, 0.0f, 0.19f) < 0.0f) {
                        cr = 246; cg = 185; cb = 64; reg = 1; lum = 0.86f;
                    }
                } else if (f->mouth == 4) { /* Cyber Visor */
                    if (fabsf(py - 0.04f) < 0.14f && ax < 0.48f) {
                        cr = mixf(cr, gr, 0.48f); cg = mixf(cg, gg, 0.48f); cb = mixf(cb, gb, 0.48f);
                        lum = clamp01(lum * 0.72f + 0.18f); reg = 2;
                    }
                } else if (f->mouth == 5) { /* Wide Grin */
                    float arc = fabsf(hypotf(px / 0.28f, (ny - 0.02f) / 0.14f) - 1.0f);
                    if (ny > 0.04f && arc < 0.22f && ax < 0.28f) { cr = 248; cg = 248; cb = 255; lum = 0.95f; reg = 2; }
                } else if (f->mouth == 6) { /* Stitched Smile */
                    if (fabsf(ny - 0.08f) < 0.018f && ax < 0.24f) lum = 0.20f;
                    if (fabsf(fmodf(ax + 0.04f, 0.09f) - 0.045f) < 0.015f && fabsf(ny - 0.08f) < 0.055f && ax < 0.24f) lum = 0.22f;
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

/* ==================== UNIQUE LIVING IMAGE FORGE (ZERO CAT ASSUMPTIONS!) ==================== */

static void forge_bake_image(ForgeState *f) {
    if (!f->img_rgba || f->img_w < 8 || f->img_h < 8) {
        memset(f->cells, 0, sizeof(f->cells));
        return;
    }

    /* Sample img_rgba into FORGE_W x FORGE_H with interactive Zoom, Pan, and Flip H */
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

    /* Precompute grayscale luma + Sobel edge magnitude for Ink Sketch & Neon Edges */
    float lum_map[FORGE_CELLS];
    float edge_map[FORGE_CELLS];
    for (int i = 0; i < FORGE_CELLS; i++) {
        const uint8_t *p = rgba + (size_t)i * 4u;
        lum_map[i] = (p[3] > 16) ? ((0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2]) / 255.0f) : 0.0f;
    }
    memset(edge_map, 0, sizeof(edge_map));
    int ex0 = bx0 + 2; if (ex0 < 1) ex0 = 1;
    int ey0 = by0 + 2; if (ey0 < 1) ey0 = 1;
    int ex1 = bx1 - 1; if (ex1 > FORGE_W - 1) ex1 = FORGE_W - 1;
    int ey1 = by1 - 1; if (ey1 > FORGE_H - 1) ey1 = FORGE_H - 1;
    for (int y = ey0; y < ey1; y++) {
        for (int x = ex0; x < ex1; x++) {
            float tl = lum_map[(y - 1) * FORGE_W + (x - 1)], tc = lum_map[(y - 1) * FORGE_W + x], tr = lum_map[(y - 1) * FORGE_W + (x + 1)];
            float ml = lum_map[y * FORGE_W + (x - 1)],                                             mr = lum_map[y * FORGE_W + (x + 1)];
            float bl = lum_map[(y + 1) * FORGE_W + (x - 1)], bc = lum_map[(y + 1) * FORGE_W + x], br = lum_map[(y + 1) * FORGE_W + (x + 1)];
            float gx = -tl - 2.0f * ml - bl + tr + 2.0f * mr + br;
            float gy = -tl - 2.0f * tc - tr + bl + 2.0f * bc + br;
            edge_map[y * FORGE_W + x] = clamp01(sqrtf(gx * gx + gy * gy) * 1.45f);
        }
    }

    /* Mode 0: Edge-connected Auto Cutout flood-fill */
    uint8_t bg_mask[FORGE_CELLS];
    memset(bg_mask, 0, sizeof(bg_mask));
    if (f->img_extract == 0 && !has_real_alpha && f->cutout_thresh > 0.01f) {
        int cx[4] = { bx0, bx1, bx0, bx1 }, cy[4] = { by0, by0, by1, by1 };
        float br = 0, bg = 0, bb = 0;
        for (int k = 0; k < 4; k++) {
            const uint8_t *p = rgba + ((size_t)cy[k] * FORGE_W + (size_t)cx[k]) * 4u;
            br += p[0]; bg += p[1]; bb += p[2];
        }
        br *= 0.25f; bg *= 0.25f; bb *= 0.25f;
        float max_d = f->cutout_thresh * 230.0f;

        int q[FORGE_CELLS], qh = 0, qt = 0;
        for (int x = bx0; x <= bx1; x++) {
            int i0 = by0 * FORGE_W + x, i1 = by1 * FORGE_W + x;
            bg_mask[i0] = 1; q[qt++] = i0;
            if (!bg_mask[i1]) { bg_mask[i1] = 1; q[qt++] = i1; }
        }
        for (int y = by0; y <= by1; y++) {
            int i0 = y * FORGE_W + bx0, i1 = y * FORGE_W + bx1;
            if (!bg_mask[i0]) { bg_mask[i0] = 1; q[qt++] = i0; }
            if (!bg_mask[i1]) { bg_mask[i1] = 1; q[qt++] = i1; }
        }
        while (qh < qt) {
            int idx = q[qh++];
            const uint8_t *p = rgba + (size_t)idx * 4u;
            float dist = sqrtf((p[0]-br)*(p[0]-br) + (p[1]-bg)*(p[1]-bg) + (p[2]-bb)*(p[2]-bb));
            if (dist > max_d) { bg_mask[idx] = 0; continue; }
            bg_mask[idx] = 2;
            int ix = idx % FORGE_W, iy = idx / FORGE_W;
            const int dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, -1, 1 };
            for (int k = 0; k < 4; k++) {
                int nx = ix + dx[k], ny = iy + dy[k];
                if (nx >= bx0 && nx <= bx1 && ny >= by0 && ny <= by1) {
                    int ni = ny * FORGE_W + nx;
                    if (bg_mask[ni] == 0) { bg_mask[ni] = 1; q[qt++] = ni; }
                }
            }
        }
    }

    for (int y = 0; y < FORGE_H; y++) {
        float ny = ((float)y + 0.5f) / (float)FORGE_H - 0.5f;
        for (int x = 0; x < FORGE_W; x++) {
            float nx = ((float)x + 0.5f) / (float)FORGE_W - 0.5f;
            int idx = y * FORGE_W + x;
            const uint8_t *p = rgba + (size_t)idx * 4u;
            uint8_t *c = f->cells + (size_t)idx * 6u;
            if (p[3] < 20) { c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0; continue; }

            float lum = lum_map[idx];
            float edg = edge_map[idx];
            float alpha = (float)p[3] / 255.0f;

            if (f->img_extract == 0) { /* Auto Cutout */
                if (bg_mask[idx] == 2) alpha = 0.0f;
            } else if (f->img_extract == 1) { /* Ink Sketch — crisp floating ASCII contours! */
                float cut = 0.08f + f->cutout_thresh * 0.55f;
                float ink = smoothf((edg - cut) / 0.22f);
                float hi  = smoothf((lum - 0.72f) / 0.22f) * 0.45f;
                alpha *= clamp01(fmaxf(ink, hi));
                lum = clamp01(0.45f + edg * 0.75f);
            } else if (f->img_extract == 2) { /* Luma Pop — glowing subject from dark scene */
                float cut = f->cutout_thresh * 0.85f;
                alpha *= smoothf((lum - cut) / 0.20f);
            } else { /* Soft Frame — smooth oval vignette */
                float rad = hypotf(nx / 0.47f, ny / 0.46f);
                alpha *= (1.0f - smoothf((rad - 0.72f) / 0.28f));
            }

            if (alpha < 0.04f) { c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0; continue; }

            float adj_lum = clamp01((lum - 0.45f) * f->img_contrast + 0.52f);
            float cr = (float)p[0], cg = (float)p[1], cb = (float)p[2];
            int reg = (adj_lum > 0.72f) ? 2 : 0;

            if (f->img_style == 2) { /* Neon Edges */
                float boost = smoothf((edg - 0.16f) / 0.30f);
                adj_lum = clamp01(adj_lum * 0.55f + boost * 0.85f);
                if (boost > 0.35f) {
                    reg = 1;
                    cr = mixf(cr, (float)((f->col_glow >> 16) & 255), boost * 0.75f);
                    cg = mixf(cg, (float)((f->col_glow >> 8) & 255), boost * 0.75f);
                    cb = mixf(cb, (float)(f->col_glow & 255), boost * 0.75f);
                }
            } else if (f->img_style == 3) { /* Duotone Comic Pop */
                float q = (adj_lum > 0.62f) ? 0.94f : ((adj_lum > 0.34f) ? 0.58f : 0.22f);
                adj_lum = q;
                reg = (q > 0.8f) ? 1 : ((q > 0.45f) ? 2 : 0);
            }
            if (adj_lum < 0.14f) adj_lum = 0.14f;

            c[0] = (uint8_t)clampf(cr, 0, 255);
            c[1] = (uint8_t)clampf(cg, 0, 255);
            c[2] = (uint8_t)clampf(cb, 0, 255);
            c[3] = (uint8_t)clampf(alpha * 255.0f, 0, 255);
            c[4] = (uint8_t)reg;
            c[5] = (uint8_t)clampf(adj_lum * 255.0f, 0, 255);
        }
    }
}

static void forge_paint_dab(ForgeState *f, int cx, int cy) {
    int rad = (f->brush_size == 0) ? 2 : (f->brush_size == 1 ? 4 : 7);
    uint32_t col = (f->brush_tool == 0) ? f->col_body : ((f->brush_tool == 1) ? f->col_mark : f->col_glow);
    uint8_t r = (uint8_t)((col >> 16) & 255), g = (uint8_t)((col >> 8) & 255), b = (uint8_t)(col & 255);
    uint8_t reg = (f->brush_tool == 0) ? 0 : ((f->brush_tool == 1) ? 2 : 1);
    bool erase = (f->brush_tool == 3);

    int passes = f->mirror_x ? 2 : 1;
    for (int pass = 0; pass < passes; pass++) {
        int px = (pass == 0) ? cx : (FORGE_W - 1 - cx);
        for (int dy = -rad; dy <= rad; dy++) {
            int y = cy + dy;
            if (y < 0 || y >= FORGE_H) continue;
            for (int dx = -rad; dx <= rad; dx++) {
                int x = px + dx;
                if (x < 0 || x >= FORGE_W) continue;
                float d = sqrtf((float)(dx * dx + dy * dy)) / (float)(rad > 0 ? rad : 1);
                if (d > 1.0f) continue;
                uint8_t *c = f->paint_cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
                if (erase) {
                    c[0]=c[1]=c[2]=c[3]=c[4]=c[5]=0;
                } else {
                    float fall = clamp01(1.0f - d * 0.35f);
                    c[0] = r; c[1] = g; c[2] = b;
                    c[3] = 255;
                    c[4] = reg;
                    c[5] = (uint8_t)clampf((0.55f + 0.42f * fall) * 255.0f, 30, 255);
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
    f->img_zoom = 1.0f;
    f->img_pan_x = 0.0f;
    f->img_pan_y = 0.0f;
    /* Do NOT assume a cat face! Default to pure living image (0 eyes, no whiskers, 3D parallax + neon rim + wave + sparks!) */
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

    /* Update visual sculpt buffer (128x88) for the center canvas */
    for (int y = 0; y < FORGE_H; y++) {
        for (int x = 0; x < FORGE_W; x++) {
            const uint8_t *c = f->cells + ((size_t)y * FORGE_W + (size_t)x) * 6u;
            uint32_t bg = (((x >> 3) + (y >> 3)) & 1) ? 0x0D1119u : 0x090C12u;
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

    /* Clean opaque backdrop — ZERO mid-frame dark dim flashing! */
    ui_fill_rect(u, 0, 0, u->w, u->h, UCOL_BG_WELL, 255);

    int mw = u->w - 32; if (mw > 1240) mw = 1240;
    int mh = u->h - 32; if (mh > 760) mh = 760;
    int mx = (u->w - mw) / 2;
    int my = (u->h - mh) / 2;

    ui_round_rect(u, mx, my, mw, mh, 14.0f, UCOL_BG_PANEL, 255, UCOL_LINE_STRONG, 255);

    /* Header Bar (56px) */
    int hh = 56;
    ui_fill_rect(u, mx + 1, my + hh, mw - 2, 1, UCOL_LINE, 255);
    ui_text(u, UI_FONT_MD, mx + 20, my + 18, f->edit_id[0] ? "Customize Character" : "Character Forge", UCOL_TEXT, 255);

    const char *modes[3] = { "Build", "From Image", "Paint" };
    int seg_w = 310;
    if (ui_segmented(u, 8000, mx + (mw - seg_w) / 2, my + 11, seg_w, 34, modes, 3, &f->mode)) {
        f->left_scroll = 0.0f;
        if (f->mode == 2) {
            bool empty = true;
            for (int i = 0; i < FORGE_CELLS; i++) if (f->paint_cells[i * 6 + 3] > 0) { empty = false; break; }
            if (empty) memcpy(f->paint_cells, f->cells, sizeof(f->cells));
        }
        f->dirty = true;
    }

    int right_btn_x = mx + mw - 18;
    const char *save_lbl = f->edit_id[0] ? "Save Changes" : "Save & Use";
    int save_w = f->edit_id[0] ? 116 : 104;
    if (ui_btn(u, 8011, right_btn_x - save_w, my + 11, save_w, 34, save_lbl, UI_BTN_PRIMARY, false)) {
        forge_sync_preview(f, prev_eng);
        if (forge_save_vgch(f, false, out_saved_id, out_cap)) { f->open = false; saved = true; }
    }
    right_btn_x -= (save_w + 8);

    if (f->edit_id[0]) {
        if (ui_btn(u, 8012, right_btn_x - 88, my + 11, 88, 34, "Save Copy", UI_BTN_SECONDARY, false)) {
            forge_sync_preview(f, prev_eng);
            if (forge_save_vgch(f, true, out_saved_id, out_cap)) { f->open = false; saved = true; }
        }
        right_btn_x -= 96;
    }
    if (ui_btn(u, 8010, right_btn_x - 76, my + 11, 76, 34, "Cancel", UI_BTN_SECONDARY, false)) {
        f->open = false;
    }

    int body_y = my + hh + 1;
    int body_h = mh - hh - 1;
    int left_w = 316;
    int right_w = 316;
    if (mw < 1020) { left_w = 276; right_w = 282; }
    int mid_x = mx + left_w;
    int mid_w = mw - left_w - right_w;
    int right_x = mx + mw - right_w;

    ui_fill_rect(u, mid_x, body_y, 1, body_h, UCOL_LINE_SOFT, 255);
    ui_fill_rect(u, right_x, body_y, 1, body_h, UCOL_LINE_SOFT, 255);

    /* ==================== LEFT SCROLLABLE PANEL ==================== */
    if (ui_in_rect(u, mx, body_y, left_w, body_h) && u->wheel != 0) f->left_scroll -= (float)u->wheel * 38.0f;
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

    if (f->mode == 0) { /* CLEAN, SPACIOUS BUILD MODE WITH 4 SUB-TABS & BIG BUTTONS */
        const char *pre[10] = { "Cyber Fox", "Astral Ghost", "Mecha Bunny", "Red Panda", "Void Demon",
                                "Cozy Bear", "Shadow Owl", "Pixel Slime", "Astro Bot", "Dragon" };

        /* Compact Starter Preset Cycler + Randomize */
        ui_text(u, UI_FONT_XS, lx, ly, "STARTER TEMPLATE", UCOL_TEXT_DIM, 255);
        ly += 18;
        int cyc_w = lw - 86;
        ui_round_rect(u, lx, ly, cyc_w, 34, 9.0f, UCOL_BG_SURF, 255, UCOL_LINE, 255);
        if (ui_btn(u, 8018, lx + 3, ly + 3, 28, 28, "<", UI_BTN_GHOST, false)) {
            forge_apply_preset(f, f->cur_preset - 1);
        }
        ui_text_center(u, UI_FONT_SB, lx + 32, ly, cyc_w - 64, 34, pre[f->cur_preset % 10], UCOL_TEXT, 255);
        if (ui_btn(u, 8019, lx + cyc_w - 31, ly + 3, 28, 28, ">", UI_BTN_GHOST, false)) {
            forge_apply_preset(f, f->cur_preset + 1);
        }
        if (ui_btn(u, 8020, lx + cyc_w + 8, ly, 78, 34, "Random", UI_BTN_SECONDARY, false)) {
            f->rng = f->rng * 1664525u + 1013904223u;
            f->head_shape = (int)((f->rng >> 6) % 8);
            f->ears_type  = (int)((f->rng >> 10) % 8);
            f->pattern    = (int)((f->rng >> 14) % 8);
            f->mouth      = (int)((f->rng >> 18) % 8);
            f->accessory  = (int)((f->rng >> 22) % 8);
            f->eye_shape  = (int)((f->rng >> 26) % 5);
            f->col_body   = PAL_SW[(f->rng >> 3) % 12];
            f->col_mark   = PAL_SW[(f->rng >> 5) % 12];
            f->col_glow   = PAL_SW[(f->rng >> 7) % 12];
            f->dirty = true;
        }
        ly += 46;

        /* 4 Clean Sub-Category Tabs -> Big, Spacious, Effortless Controls! */
        const char *btabs[4] = { "Shape", "Head", "Face", "Colors" };
        if (ui_segmented(u, 8025, lx, ly, lw, 34, btabs, 4, &f->build_tab)) {
            f->left_scroll = 0.0f;
        }
        ly += 48;

        int bw2 = (lw - 10) / 2;
        if (f->build_tab == 0) { /* SHAPE & PROPORTIONS */
            const char *heads[8] = { "Plush Round", "Pointed Fox", "Sleek Feline", "Mecha Bot",
                                     "Astral Ghost", "Cozy Bear", "Dragon Skull", "Bouncy Slime" };
            ui_text(u, UI_FONT_XS, lx, ly, "HEAD SILHOUETTE", UCOL_TEXT_DIM, 255); ly += 20;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8050 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * 44, bw2, 36, heads[i], UI_BTN_ACCENT_OUTLINE, f->head_shape == i)) {
                    f->head_shape = i; f->dirty = true;
                }
            }
            ly += 192;

            ui_text(u, UI_FONT_XS, lx, ly, "PROPORTIONS", UCOL_TEXT_DIM, 255); ly += 20;
            ui_round_rect(u, lx, ly, lw, 134, 12.0f, UCOL_BG_SURF, 255, UCOL_LINE, 255);
            int px = lx + 14, pw_s = lw - 28, py = ly + 14;
            char pv[20];
            ui_text(u, UI_FONT_SM, px, py, "Face Width", UCOL_TEXT, 255);
            snprintf(pv, sizeof(pv), "%d%%", (int)lrintf(f->prop_w * 100.0f));
            ui_text(u, UI_FONT_MONO, px + pw_s - 40, py + 2, pv, UCOL_TEXT_SUB, 255);
            py += 20;
            if (ui_slider(u, 8140, px, py, pw_s, &f->prop_w, 0.72f, 1.28f)) f->dirty = true;
            py += 30;

            ui_text(u, UI_FONT_SM, px, py, "Face Height", UCOL_TEXT, 255);
            snprintf(pv, sizeof(pv), "%d%%", (int)lrintf(f->prop_h * 100.0f));
            ui_text(u, UI_FONT_MONO, px + pw_s - 40, py + 2, pv, UCOL_TEXT_SUB, 255);
            py += 20;
            if (ui_slider(u, 8141, px, py, pw_s, &f->prop_h, 0.72f, 1.28f)) f->dirty = true;
            ly += 146;

            if (ui_btn(u, 8142, lx, ly, lw, 34, "Reset Proportions (100%)", UI_BTN_SECONDARY, false)) {
                f->prop_w = 1.0f; f->prop_h = 1.0f; f->dirty = true;
            }
            ly += 44;
        } else if (f->build_tab == 1) { /* EARS, HEADGEAR & ACCESSORIES */
            const char *ears[8] = { "Cat Ears", "Tall Fox", "Bunny Ears", "Demon Horns",
                                    "Antennas", "Angel Halo", "Royal Crown", "None" };
            ui_text(u, UI_FONT_XS, lx, ly, "EARS & HEADGEAR", UCOL_TEXT_DIM, 255); ly += 20;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8070 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * 42, bw2, 34, ears[i], UI_BTN_ACCENT_OUTLINE, f->ears_type == i)) {
                    f->ears_type = i; f->dirty = true;
                }
            }
            ly += 182;

            const char *accs[8] = { "None", "Cyber Shades", "Bowtie", "Headset",
                                    "Starry Glow", "Flame Aura", "Mini Wings", "Spike Collar" };
            ui_text(u, UI_FONT_XS, lx, ly, "ACCESSORIES", UCOL_TEXT_DIM, 255); ly += 20;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8125 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * 42, bw2, 34, accs[i], UI_BTN_ACCENT_OUTLINE, f->accessory == i)) {
                    f->accessory = i; f->dirty = true;
                }
            }
            ly += 180;
        } else if (f->build_tab == 2) { /* FACE PATTERNS & EXPRESSIONS */
            const char *pats[8] = { "Solid Fur", "Soft Cheeks", "Tabby Stripes", "Bandit Mask",
                                    "Forehead Gem", "Cyber Circuit", "Rosy Blush", "Battle Scars" };
            ui_text(u, UI_FONT_XS, lx, ly, "FACE MARKINGS", UCOL_TEXT_DIM, 255); ly += 20;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8090 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * 42, bw2, 34, pats[i], UI_BTN_ACCENT_OUTLINE, f->pattern == i)) {
                    f->pattern = i; f->dirty = true;
                }
            }
            ly += 182;

            const char *mouths[8] = { "Cute :3", "Little Fang", "Plush Snout", "Bird Beak",
                                      "Cyber Visor", "Wide Grin", "Stitched", "None" };
            ui_text(u, UI_FONT_XS, lx, ly, "NOSE & EXPRESSION", UCOL_TEXT_DIM, 255); ly += 20;
            for (int i = 0; i < 8; i++) {
                if (ui_btn(u, 8110 + i, lx + (i % 2) * (bw2 + 10), ly + (i / 2) * 42, bw2, 34, mouths[i], UI_BTN_ACCENT_OUTLINE, f->mouth == i)) {
                    f->mouth = i; f->dirty = true;
                }
            }
            ly += 180;
        } else { /* COLORS (BIG COMFORTABLE SWATCH CARDS!) */
            uint32_t *targets[3] = { &f->col_body, &f->col_mark, &f->col_glow };
            const char *clab[3] = { "BODY COLOR", "MARKINGS COLOR", "GLOW & ACCENT" };
            for (int r = 0; r < 3; r++) {
                ui_text(u, UI_FONT_XS, lx, ly, clab[r], UCOL_TEXT_DIM, 255); ly += 18;
                ui_round_rect(u, lx, ly, lw, 86, 12.0f, UCOL_BG_SURF, 255, UCOL_LINE, 255);
                for (int c = 0; c < 12; c++) {
                    int col = c % 6, row = c / 6;
                    float sx = (float)(lx + 26 + col * ((lw - 52) / 5));
                    float sy = (float)(ly + 24 + row * 38);
                    bool sel = (*targets[r] == PAL_SW[c]);
                    bool hov = hypotf((float)u->mx - sx, (float)u->my - sy) <= 15.0f;
                    if (hov) {
                        u->cursor = UI_CURSOR_HAND;
                        if (u->pressed) { *targets[r] = PAL_SW[c]; f->color_mode = 1; f->dirty = true; }
                    }
                    ui_circle(u, sx, sy, sel ? 13.5f : (hov ? 12.5f : 11.5f), PAL_SW[c], 255, UCOL_TEXT, sel ? 255 : 0, 2.2f);
                }
                ly += 100;
            }
            if (ui_btn(u, 8145, lx, ly, lw, 34, "Shuffle Palette", UI_BTN_SECONDARY, false)) {
                f->rng = f->rng * 1664525u + 1013904223u;
                f->col_body = PAL_SW[(f->rng >> 4) % 12];
                f->col_mark = PAL_SW[(f->rng >> 9) % 12];
                f->col_glow = PAL_SW[(f->rng >> 14) % 12];
                f->color_mode = 1;
                f->dirty = true;
            }
            ly += 44;
        }
    } else if (f->mode == 1) { /* UNIQUE LIVING IMAGE CREATOR */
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
            int bw = (lw - 6) / 2;
            if (ui_btn(u, 8160 + i, lx + (i % 2) * (bw + 6), ly + (i / 2) * 30, bw, 26, exts[i], UI_BTN_ACCENT_OUTLINE, f->img_extract == i)) {
                f->img_extract = i; f->dirty = true;
            }
        }
        ly += 68;

        ui_text(u, UI_FONT_XS, lx, ly, "LIVING ASCII STYLE", UCOL_TEXT_DIM, 255); ly += 18;
        const char *stys[4] = { "Full Color", "Theme Tint", "Neon Edges", "Duotone" };
        for (int i = 0; i < 4; i++) {
            int bw = (lw - 6) / 2;
            if (ui_btn(u, 8170 + i, lx + (i % 2) * (bw + 6), ly + (i / 2) * 30, bw, 26, stys[i], UI_BTN_ACCENT_OUTLINE, f->img_style == i)) {
                f->img_style = i;
                f->color_mode = (i == 1) ? 0 : 1;
                f->dirty = true;
            }
        }
        ly += 70;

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

        if (ui_btn(u, 8155, lx, ly, lw, 28, "Reset Pan & Zoom", UI_BTN_SECONDARY, false)) {
            f->img_zoom = 1.0f; f->img_pan_x = 0.0f; f->img_pan_y = 0.0f; f->dirty = true;
        }
        ly += 36;
    } else { /* PAINT & CUSTOMIZE MODE */
        ui_text(u, UI_FONT_XS, lx, ly, "BRUSH TOOL", UCOL_TEXT_DIM, 255); ly += 18;
        const char *tools[4] = { "Body", "Mark", "Glow", "Erase" };
        for (int i = 0; i < 4; i++) {
            int bw = (lw - 6) / 2;
            if (ui_btn(u, 8200 + i, lx + (i % 2) * (bw + 6), ly + (i / 2) * 30, bw, 26, tools[i], UI_BTN_ACCENT_OUTLINE, f->brush_tool == i)) {
                f->brush_tool = i;
            }
        }
        ly += 68;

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

    /* ==================== CENTER CANVAS (SCULPT / IMAGE / PAINT) ==================== */
    int cw = mid_w - 40; if (cw > 520) cw = 520; if (cw < 200) cw = 200;
    int ch = (cw * FORGE_H) / FORGE_W;
    if (ch > body_h - 96) { ch = body_h - 96; cw = (ch * FORGE_W) / FORGE_H; }
    int cx = mid_x + (mid_w - cw) / 2;
    int cy = body_y + (body_h - ch - 34) / 2;

    ui_round_rect(u, cx - 2, cy - 2, cw + 4, ch + 4, 14.0f, UCOL_BG_WELL, 255, UCOL_LINE_STRONG, 255);

    if (f->mode == 1 && !f->img_rgba) {
        /* Inviting Living-Image Empty State — NEVER just blackness! */
        ui_round_rect(u, cx, cy, cw, ch, 12.0f, UCOL_BG_CHROME, 255, UCOL_LINE, 255);
        ui_circle(u, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 24.0f, UCOL_ACCENT_BG, 255, UCOL_ACCENT_LINE, 255, 1.5f);
        ui_draw_icon(u, UI_ICON_UPLOAD, (float)(cx + cw / 2), (float)(cy + ch / 2 - 44), 20.0f, UCOL_ACCENT, 255);
        ui_text_center(u, UI_FONT_MD, cx, cy + ch / 2 - 6, cw, 22, "Turn Any Image Into a Living ASCII Companion", UCOL_TEXT, 255);
        ui_text_center(u, UI_FONT_XS, cx, cy + ch / 2 + 18, cw, 18, "Anime, portraits, logos, planets, pets — Ink Sketch, Neon Edges & 3D Parallax.", UCOL_TEXT_SUB, 255);
        if (ui_btn(u, 8290, cx + (cw - 200) / 2, cy + ch / 2 + 48, 200, 36, "Choose Image File...", UI_BTN_PRIMARY, false)) {
            f->want_pick_image = true;
        }
    } else {
        ui_blit_rounded_smooth(u, cx, cy, cw, ch, 12.0f, f->sculpt_fb, FORGE_W, FORGE_H);

        /* Interactive draggable eye rings (when eye_count > 0) */
        bool over_eye = false;
        for (int ei = 0; ei < f->eye_count; ei++) {
            float ex = (float)cx + f->eye_x[ei] * (float)cw;
            float ey = (float)cy + f->eye_y[ei] * (float)ch;
            float r = (f->eye_w * (float)cw * 0.58f + f->eye_h * (float)ch * 0.78f) * 0.5f;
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

        /* Mode 1 (Image): drag to pan & scroll to zoom! */
        if (f->mode == 1 && f->drag_eye < 0 && !over_eye && ui_in_rect(u, cx, cy, cw, ch)) {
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

        /* Mode 2 (Paint): freehand symmetrical brush */
        if (f->mode == 2 && f->drag_eye < 0 && !over_eye && ui_in_rect(u, cx, cy, cw, ch)) {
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

        /* Draw eye rings */
        for (int ei = 0; ei < f->eye_count; ei++) {
            float ex = (float)cx + f->eye_x[ei] * (float)cw;
            float ey = (float)cy + f->eye_y[ei] * (float)ch;
            float r = (f->eye_w * (float)cw * 0.55f + f->eye_h * (float)ch * 0.72f) * 0.5f;
            bool act = (f->drag_eye == ei);
            ui_circle(u, ex, ey, r, UCOL_ACCENT, act ? 55 : 28, UCOL_ACCENT, 235, act ? 2.2f : 1.6f);
            ui_circle(u, ex, ey, 3.0f, UCOL_ACCENT, 255, 0, 0, 0);
        }
    }

    const char *hint = (f->mode == 1)
        ? "Drag to frame image · Scroll to zoom · Toggle Living Motion FX on the right"
        : ((f->mode == 2) ? "Paint directly on canvas · Drag green rings to place optional living eyes"
                          : "Sculpt with presets & parts · Drag green rings to position living eyes");
    ui_text_center(u, UI_FONT_XS, mid_x, cy + ch + 12, mid_w, 18, hint, UCOL_TEXT_DIM, 255);

    /* ==================== RIGHT PANEL (LIVE ASCII PREVIEW + LIVING FX) ==================== */
    if (ui_in_rect(u, right_x, body_y, right_w, body_h) && u->wheel != 0) f->right_scroll -= (float)u->wheel * 34.0f;
    if (f->right_scroll < 0.0f) f->right_scroll = 0.0f;
    if (f->right_scroll > f->right_scroll_max) f->right_scroll = f->right_scroll_max;

    ui_clip_push(u, right_x + 1, body_y, right_w - 2, body_h - 1);
    int rx = right_x + 16, rw = right_w - 34;
    int start_ry = body_y + 14 - (int)lrintf(f->right_scroll);
    int ry = start_ry;

    ui_text(u, UI_FONT_XS, rx, ry, "LIVE ASCII PREVIEW", UCOL_TEXT_DIM, 255); ry += 18;
    int pw = rw; if (pw > 280) pw = 280;
    int ph = 164;
    if (prev_eng->cchar.valid) {
        engine_set_cursor(prev_eng,
            clamp01((float)(u->mx - mx) / (float)mw),
            clamp01((float)(u->my - my) / (float)mh), 0, t);
        render_eye_frame(prev_eng, t);
        blit_to_screen(prev_eng, f->preview_fb, pw, ph, f->preview_xmap);
    }
    ui_round_rect(u, rx - 1, ry - 1, pw + 2, ph + 2, 11.0f, UCOL_BG_WELL, 255, UCOL_LINE_STRONG, 255);
    ui_blit_rounded(u, rx, ry, pw, ph, 10.0f, f->preview_fb, pw, ph);
    ui_round_rect(u, rx + 8, ry + 8, 76, 20, 6.0f, UCOL_ACCENT_BG, 235, UCOL_ACCENT_LINE, 255);
    ui_text_center(u, UI_FONT_MONO, rx + 8, ry + 8, 76, 20, "LIVE ASCII", UCOL_ACCENT, 255);
    ry += ph + 14;

    ui_text(u, UI_FONT_XS, rx, ry, "COLOR MODE", UCOL_TEXT_DIM, 255); ry += 16;
    const char *cmodes[2] = { "Theme Colors", "Original RGB" };
    if (ui_segmented(u, 8400, rx, ry, rw, 28, cmodes, 2, &f->color_mode)) f->dirty = true;
    ry += 38;

    ui_text(u, UI_FONT_XS, rx, ry, "LIVING MOTION FX", UCOL_TEXT_DIM, 255); ry += 18;
    ui_text(u, UI_FONT_SM, rx, ry + 2, "3D Mouse Parallax", UCOL_TEXT, 255);
    if (ui_toggle(u, 8442, rx + rw - 38, ry, &f->live_parallax)) f->dirty = true;
    ry += 28;
    ui_text(u, UI_FONT_SM, rx, ry + 2, "Beat Neon Rim Glow", UCOL_TEXT, 255);
    if (ui_toggle(u, 8440, rx + rw - 38, ry, &f->beat_rim)) f->dirty = true;
    ry += 28;
    ui_text(u, UI_FONT_SM, rx, ry + 2, "Energy Scan Wave", UCOL_TEXT, 255);
    if (ui_toggle(u, 8443, rx + rw - 38, ry, &f->live_wave)) f->dirty = true;
    ry += 28;
    ui_text(u, UI_FONT_SM, rx, ry + 2, "Orbiting Aura Sparks", UCOL_TEXT, 255);
    if (ui_toggle(u, 8444, rx + rw - 38, ry, &f->live_sparks)) f->dirty = true;
    ry += 28;
    ui_text(u, UI_FONT_SM, rx, ry + 2, "Animated Whiskers", UCOL_TEXT, 255);
    if (ui_toggle(u, 8441, rx + rw - 38, ry, &f->whiskers)) f->dirty = true;
    ry += 36;

    ui_text(u, UI_FONT_XS, rx, ry, "OPTIONAL LIVING EYES", UCOL_TEXT_DIM, 255); ry += 16;
    const char *ecnt[3] = { "None", "1 Eye", "2 Eyes" };
    if (ui_segmented(u, 8410, rx, ry, rw, 28, ecnt, 3, &f->eye_count)) {
        if (f->eye_count == 1) { f->eye_x[0] = 0.50f; f->eye_y[0] = 0.50f; }
        else if (f->eye_count == 2) { f->eye_x[0] = 0.36f; f->eye_x[1] = 0.64f; f->eye_y[0] = f->eye_y[1] = 0.52f; }
        f->dirty = true;
    }
    ry += 36;

    if (f->eye_count > 0) {
        const char *esh[5] = { "Round", "Slit", "Fierce", "Cyber", "Star" };
        if (ui_segmented(u, 8420, rx, ry, rw, 26, esh, 5, &f->eye_shape)) f->dirty = true;
        ry += 34;

        char vtxt[24];
        ui_text(u, UI_FONT_XS, rx, ry, "Eye Size", UCOL_TEXT_SUB, 255);
        snprintf(vtxt, sizeof(vtxt), "%d%%", (int)(f->eye_w / 0.115f * 100.0f));
        ui_text(u, UI_FONT_MONO, rx + rw - 36, ry, vtxt, UCOL_TEXT, 255);
        ry += 16;
        float esz = f->eye_w;
        if (ui_slider(u, 8430, rx, ry, rw, &esz, 0.055f, 0.21f)) {
            f->eye_w = esz; f->eye_h = esz * 0.74f; f->dirty = true;
        }
        ry += 26;

        ui_text(u, UI_FONT_XS, rx, ry, "Eye Tilt", UCOL_TEXT_SUB, 255);
        snprintf(vtxt, sizeof(vtxt), "%+d\xc2\xb0", (int)(f->eye_tilt * 100.0f));
        ui_text(u, UI_FONT_MONO, rx + rw - 36, ry, vtxt, UCOL_TEXT, 255);
        ry += 16;
        if (ui_slider(u, 8431, rx, ry, rw, &f->eye_tilt, -0.35f, 0.35f)) f->dirty = true;
        ry += 28;
    }

    int right_content_h = ry - start_ry + 18;
    f->right_scroll_max = (float)(right_content_h - body_h);
    if (f->right_scroll_max < 0.0f) f->right_scroll_max = 0.0f;
    ui_clip_pop(u);

    return saved;
}

#endif /* GAZEDESK_FORGE_H */
