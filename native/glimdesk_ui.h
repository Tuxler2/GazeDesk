/*
 * GlimDesk Native 2D UI & Widget Kit (Pure C11, Zero Dependencies)
 * Anti-aliased SDF rounded rectangles, circles, hairline borders, vector icons,
 * Inter + JetBrains Mono glyph rasterizer, clip stack, and immediate-mode widgets.
 * Renders directly to a 32-bit BGRA framebuffer (Win32 DIB / Linux X11 MIT-SHM).
 */

#ifndef GLIMDESK_UI_H
#define GLIMDESK_UI_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "glimdesk_font.h"

/* Design System Tokens (Nocturnal Obsidian + Phosphor-Lime) */
#define UCOL_BG_WELL     0x05060Au
#define UCOL_BG_APP      0x090B10u
#define UCOL_BG_CHROME   0x0C0E14u
#define UCOL_BG_PANEL    0x0F1219u
#define UCOL_BG_SURF     0x151923u
#define UCOL_BG_SURF_HI  0x1B202Du
#define UCOL_BG_SURF_ACT 0x222938u
#define UCOL_LINE        0x232938u
#define UCOL_LINE_SOFT   0x1A1F2Cu
#define UCOL_LINE_STRONG 0x313A4Fu
#define UCOL_TEXT        0xF3F5F9u
#define UCOL_TEXT_SUB    0x9AA3B5u
#define UCOL_TEXT_DIM    0x687287u
#define UCOL_ACCENT      0x8FE64Cu
#define UCOL_ACCENT_HI   0xA4F266u
#define UCOL_ACCENT_DARK 0x0A1405u
#define UCOL_ACCENT_BG   0x162410u
#define UCOL_ACCENT_LINE 0x3F6A23u
#define UCOL_LIVE        0x22C55Eu
#define UCOL_LIVE_BG     0x0E2417u
#define UCOL_LIVE_LINE   0x1D5432u
#define UCOL_DANGER      0xF87171u
#define UCOL_DANGER_BG   0x281317u
#define UCOL_DANGER_LINE 0x5A252Cu
#define UCOL_WARN        0xF59E0Bu
#define UCOL_WARN_BG     0x2B1F09u
#define UCOL_WARN_LINE   0x7A5311u
#define UCOL_CYAN        0x38BDF8u

typedef struct { int x0, y0, x1, y1; } UiRect;

enum {
    UI_CURSOR_DEFAULT = 0,
    UI_CURSOR_HAND    = 1,
    UI_CURSOR_MOVE    = 2,
    UI_CURSOR_CROSS   = 3,
    UI_CURSOR_NWSE    = 4
};

enum {
    UI_BTN_SECONDARY = 0,
    UI_BTN_PRIMARY   = 1,
    UI_BTN_GHOST     = 2,
    UI_BTN_DANGER    = 3,
    UI_BTN_ACCENT_OUTLINE = 4
};

enum {
    UI_ICON_LOGO = 0,
    UI_ICON_POWER,
    UI_ICON_PLUS,
    UI_ICON_CLOSE,
    UI_ICON_UPLOAD,
    UI_ICON_CHECK,
    UI_ICON_MOVE,
    UI_ICON_CHEVRON_DOWN,
    UI_ICON_CHEVRON_RIGHT,
    UI_ICON_TRASH,
    UI_ICON_UNDO,
    UI_ICON_REFRESH,
    UI_ICON_FOLDER,
    UI_ICON_SPARKLE,
    UI_ICON_EXPAND
};

typedef struct {
    uint32_t *fb;
    int w, h;

    UiRect clip_stack[16];
    int clip_depth;
    UiRect clip;

    /* Per-frame input state */
    int mx, my;
    bool down;
    bool pressed;
    bool released;
    bool rmb_pressed;
    bool rmb_down;
    bool mmb_down;
    bool double_clicked;
    bool shift_down;
    bool ctrl_down;
    bool key_undo;
    bool key_redo;
    int key_char;
    int wheel;
    double now_ms;

    int active_id;
    int hot_id;
    int cursor;

    /* Live customizable UI appearance & accessibility theme */
    int font_family;     /* 0=Sans, 1=Mono, 2=Serif */
    int font_large;      /* 0=Normal (bigger default), 1=Large */
    int ui_size;         /* 0=Compact, 1=Normal (bigger default), 2=Large */
    int ui_accent_idx;   /* 0=Lime, 1=Sky, 2=Violet, 3=Amber, 4=Rose, 5=Ice */
    bool high_contrast;  /* Stronger visible borders & section cuts */
} UiCtx;

static const uint32_t UI_ACCENT_MAIN[6] = { 0x8FE64Cu, 0x38BDF8u, 0xA855F7u, 0xF59E0Bu, 0xF472B6u, 0xE2E8F0u };
static const uint32_t UI_ACCENT_HOV[6]  = { 0xA4F266u, 0x5CCCFBu, 0xC084FCu, 0xFBBF24u, 0xF9A8D4u, 0xFFFFFFu };
static const uint32_t UI_ACCENT_BG_T[6] = { 0x162410u, 0x0E2230u, 0x201330u, 0x2A1F0Bu, 0x2A1422u, 0x202530u };
static const uint32_t UI_ACCENT_LN_T[6] = { 0x3F6A23u, 0x235B7Au, 0x5A3188u, 0x7A5311u, 0x7C2D55u, 0x64748Bu };

static inline uint32_t ui_col_accent(const UiCtx *u)      { int i = (u->ui_accent_idx >= 0 && u->ui_accent_idx < 6) ? u->ui_accent_idx : 0; return UI_ACCENT_MAIN[i]; }
static inline uint32_t ui_col_accent_hi(const UiCtx *u)   { int i = (u->ui_accent_idx >= 0 && u->ui_accent_idx < 6) ? u->ui_accent_idx : 0; return UI_ACCENT_HOV[i]; }
static inline uint32_t ui_col_accent_bg(const UiCtx *u)   { int i = (u->ui_accent_idx >= 0 && u->ui_accent_idx < 6) ? u->ui_accent_idx : 0; return UI_ACCENT_BG_T[i]; }
static inline uint32_t ui_col_accent_line(const UiCtx *u) { int i = (u->ui_accent_idx >= 0 && u->ui_accent_idx < 6) ? u->ui_accent_idx : 0; return UI_ACCENT_LN_T[i]; }
static inline uint32_t ui_col_line(const UiCtx *u)        { return u->high_contrast ? 0x3C4760u : UCOL_LINE; }
static inline uint32_t ui_col_line_strong(const UiCtx *u) { return u->high_contrast ? 0x566485u : UCOL_LINE_STRONG; }

static inline const UiFont *ui_get_font(const UiCtx *u, int font_id) {
    int fam = (u && u->font_family >= 0 && u->font_family < UI_FAM_COUNT) ? u->font_family : 0;
    int sc  = (u && u->font_large) ? 1 : 0;
    int fid = (font_id >= 0 && font_id < UI_FONT_COUNT) ? font_id : 0;
    return &UI_FONTS_ALL[fam][sc][fid];
}

static inline uint32_t ui_px_opaque(uint32_t rgb) {
    return 0xFF000000u | (rgb & 0xFFFFFFu);
}

static inline uint32_t ui_blend_rgb(uint32_t bg, uint32_t fg, uint32_t a) {
    if (a == 0) return bg;
    if (a >= 255) return 0xFF000000u | (fg & 0xFFFFFFu);
    uint32_t inv = 255u - a;
    uint32_t r = (((bg >> 16) & 255u) * inv + ((fg >> 16) & 255u) * a + 127u) / 255u;
    uint32_t g = (((bg >> 8)  & 255u) * inv + ((fg >> 8)  & 255u) * a + 127u) / 255u;
    uint32_t b = ((bg & 255u) * inv + (fg & 255u) * a + 127u) / 255u;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

static inline void ui_put_px(UiCtx *u, int x, int y, uint32_t rgb, uint32_t a) {
    if (x < u->clip.x0 || x >= u->clip.x1 || y < u->clip.y0 || y >= u->clip.y1 || a == 0) return;
    uint32_t *p = &u->fb[(size_t)y * (size_t)u->w + (size_t)x];
    *p = (a >= 255) ? ui_px_opaque(rgb) : ui_blend_rgb(*p, rgb, a);
}

static inline void ui_begin(UiCtx *u, uint32_t *fb, int w, int h) {
    u->fb = fb;
    u->w = w;
    u->h = h;
    u->clip_depth = 0;
    u->clip = (UiRect){ 0, 0, w, h };
    u->hot_id = 0;
    u->cursor = UI_CURSOR_DEFAULT;
}

static inline void ui_clip_push(UiCtx *u, int x, int y, int w, int h) {
    if (u->clip_depth < 15) {
        u->clip_stack[u->clip_depth++] = u->clip;
    }
    UiRect r = { x, y, x + w, y + h };
    if (r.x0 < u->clip.x0) r.x0 = u->clip.x0;
    if (r.y0 < u->clip.y0) r.y0 = u->clip.y0;
    if (r.x1 > u->clip.x1) r.x1 = u->clip.x1;
    if (r.y1 > u->clip.y1) r.y1 = u->clip.y1;
    if (r.x1 < r.x0) r.x1 = r.x0;
    if (r.y1 < r.y0) r.y1 = r.y0;
    u->clip = r;
}

static inline void ui_clip_pop(UiCtx *u) {
    if (u->clip_depth > 0) {
        u->clip = u->clip_stack[--u->clip_depth];
    } else {
        u->clip = (UiRect){ 0, 0, u->w, u->h };
    }
}

static inline bool ui_in_rect(const UiCtx *u, int x, int y, int w, int h) {
    return u->mx >= x && u->mx < x + w && u->my >= y && u->my < y + h &&
           u->mx >= u->clip.x0 && u->mx < u->clip.x1 &&
           u->my >= u->clip.y0 && u->my < u->clip.y1;
}

static void ui_fill_rect(UiCtx *u, int x, int y, int w, int h, uint32_t rgb, uint8_t alpha) {
    if (alpha == 0 || w <= 0 || h <= 0) return;
    int x0 = x < u->clip.x0 ? u->clip.x0 : x;
    int y0 = y < u->clip.y0 ? u->clip.y0 : y;
    int x1 = x + w > u->clip.x1 ? u->clip.x1 : x + w;
    int y1 = y + h > u->clip.y1 ? u->clip.y1 : y + h;
    if (x0 >= x1 || y0 >= y1) return;
    if (alpha >= 255) {
        uint32_t px = ui_px_opaque(rgb);
        for (int yy = y0; yy < y1; yy++) {
            uint32_t *row = u->fb + (size_t)yy * (size_t)u->w;
            for (int xx = x0; xx < x1; xx++) row[xx] = px;
        }
    } else {
        for (int yy = y0; yy < y1; yy++) {
            uint32_t *row = u->fb + (size_t)yy * (size_t)u->w;
            for (int xx = x0; xx < x1; xx++) row[xx] = ui_blend_rgb(row[xx], rgb, alpha);
        }
    }
}

static inline float ui_sdf_rrect(float px, float py, float bx, float by, float r) {
    float qx = fabsf(px) - bx + r;
    float qy = fabsf(py) - by + r;
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float inside = qx > qy ? qx : qy;
    if (inside > 0.0f) inside = 0.0f;
    return sqrtf(ox * ox + oy * oy) + inside - r;
}

/* Fast SDF anti-aliased rounded rectangle with optional crisp 1px border */
static void ui_round_rect(UiCtx *u, int x, int y, int w, int h, float r,
                          uint32_t fill_rgb, uint8_t fill_a,
                          uint32_t stroke_rgb, uint8_t stroke_a) {
    if (w <= 0 || h <= 0) return;
    if (r < 0.0f) r = 0.0f;
    float max_r = 0.5f * (float)(w < h ? w : h);
    if (r > max_r) r = max_r;

    int x0 = x - 1; if (x0 < u->clip.x0) x0 = u->clip.x0;
    int y0 = y - 1; if (y0 < u->clip.y0) y0 = u->clip.y0;
    int x1 = x + w + 1; if (x1 > u->clip.x1) x1 = u->clip.x1;
    int y1 = y + h + 1; if (y1 > u->clip.y1) y1 = u->clip.y1;
    if (x0 >= x1 || y0 >= y1) return;

    float cx = (float)x + (float)w * 0.5f;
    float cy = (float)y + (float)h * 0.5f;
    float bx = (float)w * 0.5f;
    float by = (float)h * 0.5f;
    int ri = (int)ceilf(r) + 2;

    int in_x0 = x + ri; if (in_x0 < x0) in_x0 = x0;
    int in_x1 = x + w - ri; if (in_x1 > x1) in_x1 = x1;
    int in_y0 = y + ri; if (in_y0 < y0) in_y0 = y0;
    int in_y1 = y + h - ri; if (in_y1 > y1) in_y1 = y1;

    uint32_t fill_px = ui_px_opaque(fill_rgb);

    for (int yy = y0; yy < y1; yy++) {
        uint32_t *row = u->fb + (size_t)yy * (size_t)u->w;
        float py = (float)yy + 0.5f - cy;
        bool mid_y = (yy >= in_y0 && yy < in_y1 && in_x0 < in_x1);

        if (mid_y) {
            /* Left edge strip */
            for (int xx = x0; xx < in_x0; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (fill_a > 0 && d < 0.5f) {
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    uint32_t a = (uint32_t)(cov * (float)fill_a + 0.5f);
                    row[xx] = (a >= 255) ? fill_px : ui_blend_rgb(row[xx], fill_rgb, a);
                }
                if (stroke_a > 0 && d > -1.5f && d < 0.5f) {
                    float cov = 1.0f - fabsf(d + 0.5f);
                    if (cov > 0.0f) {
                        uint32_t a = (uint32_t)(cov * (float)stroke_a + 0.5f);
                        row[xx] = ui_blend_rgb(row[xx], stroke_rgb, a);
                    }
                }
            }
            /* Fast interior span */
            if (fill_a >= 255) {
                for (int xx = in_x0; xx < in_x1; xx++) row[xx] = fill_px;
            } else if (fill_a > 0) {
                for (int xx = in_x0; xx < in_x1; xx++) row[xx] = ui_blend_rgb(row[xx], fill_rgb, fill_a);
            }
            /* Right edge strip */
            for (int xx = in_x1; xx < x1; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (fill_a > 0 && d < 0.5f) {
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    uint32_t a = (uint32_t)(cov * (float)fill_a + 0.5f);
                    row[xx] = (a >= 255) ? fill_px : ui_blend_rgb(row[xx], fill_rgb, a);
                }
                if (stroke_a > 0 && d > -1.5f && d < 0.5f) {
                    float cov = 1.0f - fabsf(d + 0.5f);
                    if (cov > 0.0f) {
                        uint32_t a = (uint32_t)(cov * (float)stroke_a + 0.5f);
                        row[xx] = ui_blend_rgb(row[xx], stroke_rgb, a);
                    }
                }
            }
        } else {
            for (int xx = x0; xx < x1; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (fill_a > 0 && d < 0.5f) {
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    uint32_t a = (uint32_t)(cov * (float)fill_a + 0.5f);
                    row[xx] = (a >= 255) ? fill_px : ui_blend_rgb(row[xx], fill_rgb, a);
                }
                if (stroke_a > 0 && d > -1.5f && d < 0.5f) {
                    float cov = 1.0f - fabsf(d + 0.5f);
                    if (cov > 0.0f) {
                        uint32_t a = (uint32_t)(cov * (float)stroke_a + 0.5f);
                        row[xx] = ui_blend_rgb(row[xx], stroke_rgb, a);
                    }
                }
            }
        }
    }
}

static void ui_circle(UiCtx *u, float cx, float cy, float r,
                      uint32_t fill_rgb, uint8_t fill_a,
                      uint32_t stroke_rgb, uint8_t stroke_a, float stroke_w) {
    float pad = r + stroke_w + 1.5f;
    int x0 = (int)floorf(cx - pad); if (x0 < u->clip.x0) x0 = u->clip.x0;
    int y0 = (int)floorf(cy - pad); if (y0 < u->clip.y0) y0 = u->clip.y0;
    int x1 = (int)ceilf(cx + pad);  if (x1 > u->clip.x1) x1 = u->clip.x1;
    int y1 = (int)ceilf(cy + pad);  if (y1 > u->clip.y1) y1 = u->clip.y1;
    if (x0 >= x1 || y0 >= y1) return;

    float hw = stroke_w * 0.5f;
    for (int yy = y0; yy < y1; yy++) {
        uint32_t *row = u->fb + (size_t)yy * (size_t)u->w;
        float dy = (float)yy + 0.5f - cy;
        for (int xx = x0; xx < x1; xx++) {
            float dx = (float)xx + 0.5f - cx;
            float dist = sqrtf(dx * dx + dy * dy);
            float d = dist - r;
            if (fill_a > 0 && d < 0.5f) {
                float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                uint32_t a = (uint32_t)(cov * (float)fill_a + 0.5f);
                row[xx] = ui_blend_rgb(row[xx], fill_rgb, a);
            }
            if (stroke_a > 0 && stroke_w > 0.0f) {
                float sd = fabsf(d) - hw;
                if (sd < 0.5f) {
                    float cov = sd <= -0.5f ? 1.0f : (0.5f - sd);
                    uint32_t a = (uint32_t)(cov * (float)stroke_a + 0.5f);
                    row[xx] = ui_blend_rgb(row[xx], stroke_rgb, a);
                }
            }
        }
    }
}

static void ui_line_aa(UiCtx *u, float x0, float y0, float x1, float y1,
                       float thickness, uint32_t rgb, uint8_t alpha) {
    if (alpha == 0) return;
    float vx = x1 - x0, vy = y1 - y0;
    float len2 = vx * vx + vy * vy;
    if (len2 < 0.0001f) { ui_circle(u, x0, y0, thickness * 0.5f, rgb, alpha, 0, 0, 0); return; }
    float hw = thickness * 0.5f;
    float pad = hw + 1.5f;
    int bx0 = (int)floorf((x0 < x1 ? x0 : x1) - pad); if (bx0 < u->clip.x0) bx0 = u->clip.x0;
    int by0 = (int)floorf((y0 < y1 ? y0 : y1) - pad); if (by0 < u->clip.y0) by0 = u->clip.y0;
    int bx1 = (int)ceilf((x0 > x1 ? x0 : x1) + pad);  if (bx1 > u->clip.x1) bx1 = u->clip.x1;
    int by1 = (int)ceilf((y0 > y1 ? y0 : y1) + pad);  if (by1 > u->clip.y1) by1 = u->clip.y1;
    if (bx0 >= bx1 || by0 >= by1) return;

    float inv_l2 = 1.0f / len2;
    for (int yy = by0; yy < by1; yy++) {
        uint32_t *row = u->fb + (size_t)yy * (size_t)u->w;
        float py = (float)yy + 0.5f - y0;
        for (int xx = bx0; xx < bx1; xx++) {
            float px = (float)xx + 0.5f - x0;
            float t = (px * vx + py * vy) * inv_l2;
            if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
            float dx = px - t * vx, dy = py - t * vy;
            float d = sqrtf(dx * dx + dy * dy) - hw;
            if (d < 0.5f) {
                float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                uint32_t a = (uint32_t)(cov * (float)alpha + 0.5f);
                row[xx] = ui_blend_rgb(row[xx], rgb, a);
            }
        }
    }
}

/* Blit BGRA image scaled into (x,y,w,h) with smooth rounded-corner mask */
static void ui_blit_rounded(UiCtx *u, int x, int y, int w, int h, float r,
                            const uint32_t *src, int sw, int sh) {
    if (!src || w <= 0 || h <= 0 || sw <= 0 || sh <= 0) return;
    int x0 = x < u->clip.x0 ? u->clip.x0 : x;
    int y0 = y < u->clip.y0 ? u->clip.y0 : y;
    int x1 = x + w > u->clip.x1 ? u->clip.x1 : x + w;
    int y1 = y + h > u->clip.y1 ? u->clip.y1 : y + h;
    if (x0 >= x1 || y0 >= y1) return;

    float cx = (float)x + (float)w * 0.5f;
    float cy = (float)y + (float)h * 0.5f;
    float bx = (float)w * 0.5f;
    float by = (float)h * 0.5f;
    int ri = (int)ceilf(r) + 1;
    int in_x0 = x + ri; if (in_x0 < x0) in_x0 = x0;
    int in_x1 = x + w - ri; if (in_x1 > x1) in_x1 = x1;
    int in_y0 = y + ri; if (in_y0 < y0) in_y0 = y0;
    int in_y1 = y + h - ri; if (in_y1 > y1) in_y1 = y1;

    float inv_w = (float)sw / (float)w;
    float inv_h = (float)sh / (float)h;

    for (int yy = y0; yy < y1; yy++) {
        int sy = (int)(((float)(yy - y) + 0.5f) * inv_h);
        if (sy < 0) sy = 0; else if (sy >= sh) sy = sh - 1;
        const uint32_t *srow = src + (size_t)sy * (size_t)sw;
        uint32_t *drow = u->fb + (size_t)yy * (size_t)u->w;
        float py = (float)yy + 0.5f - cy;
        bool mid_y = (r <= 0.5f) || (yy >= in_y0 && yy < in_y1 && in_x0 < in_x1);

        if (r <= 0.5f) {
            for (int xx = x0; xx < x1; xx++) {
                int sx = (int)(((float)(xx - x) + 0.5f) * inv_w);
                if (sx >= sw) sx = sw - 1;
                drow[xx] = 0xFF000000u | (srow[sx] & 0xFFFFFFu);
            }
        } else if (mid_y) {
            for (int xx = x0; xx < in_x0; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (d < 0.5f) {
                    int sx = (int)(((float)(xx - x) + 0.5f) * inv_w);
                    if (sx >= sw) sx = sw - 1;
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    drow[xx] = ui_blend_rgb(drow[xx], srow[sx], (uint32_t)(cov * 255.0f + 0.5f));
                }
            }
            for (int xx = in_x0; xx < in_x1; xx++) {
                int sx = (int)(((float)(xx - x) + 0.5f) * inv_w);
                if (sx >= sw) sx = sw - 1;
                drow[xx] = 0xFF000000u | (srow[sx] & 0xFFFFFFu);
            }
            for (int xx = in_x1; xx < x1; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (d < 0.5f) {
                    int sx = (int)(((float)(xx - x) + 0.5f) * inv_w);
                    if (sx >= sw) sx = sw - 1;
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    drow[xx] = ui_blend_rgb(drow[xx], srow[sx], (uint32_t)(cov * 255.0f + 0.5f));
                }
            }
        } else {
            for (int xx = x0; xx < x1; xx++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
                if (d < 0.5f) {
                    int sx = (int)(((float)(xx - x) + 0.5f) * inv_w);
                    if (sx >= sw) sx = sw - 1;
                    float cov = d <= -0.5f ? 1.0f : (0.5f - d);
                    drow[xx] = ui_blend_rgb(drow[xx], srow[sx], (uint32_t)(cov * 255.0f + 0.5f));
                }
            }
        }
    }
}

/* Blit zoomed/panned crop [u0..u1] x [v0..v1] of src into (x,y,w,h) with crisp nearest pixels & rounded corners */
static void ui_blit_rounded_crop(UiCtx *u, int x, int y, int w, int h, float r,
                                 const uint32_t *src, int sw, int sh,
                                 float u0, float v0, float u1, float v1) {
    if (!src || w <= 0 || h <= 0 || sw <= 0 || sh <= 0) return;
    int x0 = x < u->clip.x0 ? u->clip.x0 : x;
    int y0 = y < u->clip.y0 ? u->clip.y0 : y;
    int x1 = x + w > u->clip.x1 ? u->clip.x1 : x + w;
    int y1 = y + h > u->clip.y1 ? u->clip.y1 : y + h;
    if (x0 >= x1 || y0 >= y1) return;

    float cx = (float)x + (float)w * 0.5f;
    float cy = (float)y + (float)h * 0.5f;
    float bx = (float)w * 0.5f;
    float by = (float)h * 0.5f;
    float inv_w = (u1 - u0) / (float)w;
    float inv_h = (v1 - v0) / (float)h;

    for (int yy = y0; yy < y1; yy++) {
        float fv = (v0 + ((float)(yy - y) + 0.5f) * inv_h) * (float)sh;
        int sy = (int)floorf(fv);
        bool y_oob = (sy < 0 || sy >= sh);
        const uint32_t *srow = y_oob ? NULL : (src + (size_t)sy * (size_t)sw);
        uint32_t *drow = u->fb + (size_t)yy * (size_t)u->w;
        float py = (float)yy + 0.5f - cy;
        for (int xx = x0; xx < x1; xx++) {
            float d = ui_sdf_rrect((float)xx + 0.5f - cx, py, bx, by, r);
            if (d >= 0.5f) continue;
            uint32_t col = 0xFF06080Du;
            if (!y_oob) {
                float fu = (u0 + ((float)(xx - x) + 0.5f) * inv_w) * (float)sw;
                int sx = (int)floorf(fu);
                if (sx >= 0 && sx < sw) col = 0xFF000000u | (srow[sx] & 0xFFFFFFu);
            }
            if (d <= -0.5f) drow[xx] = col;
            else drow[xx] = ui_blend_rgb(drow[xx], col, (uint32_t)((0.5f - d) * 255.0f + 0.5f));
        }
    }
}

static inline uint32_t ui_hsv_to_rgb(float h_deg, float s, float v) {
    float h = fmodf(h_deg, 360.0f);
    if (h < 0.0f) h += 360.0f;
    if (s < 0.0f) s = 0.0f; else if (s > 1.0f) s = 1.0f;
    if (v < 0.0f) v = 0.0f; else if (v > 1.0f) v = 1.0f;
    float c = v * s;
    float x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    float rf = 0, gf = 0, bf = 0;
    if (h < 60.0f)       { rf = c; gf = x; bf = 0; }
    else if (h < 120.0f) { rf = x; gf = c; bf = 0; }
    else if (h < 180.0f) { rf = 0; gf = c; bf = x; }
    else if (h < 240.0f) { rf = 0; gf = x; bf = c; }
    else if (h < 300.0f) { rf = x; gf = 0; bf = c; }
    else                 { rf = c; gf = 0; bf = x; }
    uint32_t r = (uint32_t)((rf + m) * 255.0f + 0.5f);
    uint32_t g = (uint32_t)((gf + m) * 255.0f + 0.5f);
    uint32_t b = (uint32_t)((bf + m) * 255.0f + 0.5f);
    if (r > 255u) r = 255u;
    if (g > 255u) g = 255u;
    if (b > 255u) b = 255u;
    return (r << 16) | (g << 8) | b;
}

static inline void ui_rgb_to_hsv(uint32_t rgb, float *h_out, float *s_out, float *v_out) {
    float r = (float)((rgb >> 16) & 255u) / 255.0f;
    float g = (float)((rgb >> 8) & 255u) / 255.0f;
    float b = (float)(rgb & 255u) / 255.0f;
    float cmax = fmaxf(r, fmaxf(g, b));
    float cmin = fminf(r, fminf(g, b));
    float d = cmax - cmin;
    float h = 0.0f;
    if (d > 1e-5f) {
        if (cmax == r)      h = 60.0f * fmodf((g - b) / d, 6.0f);
        else if (cmax == g) h = 60.0f * ((b - r) / d + 2.0f);
        else                h = 60.0f * ((r - g) / d + 4.0f);
        if (h < 0.0f) h += 360.0f;
    }
    *h_out = h;
    *s_out = (cmax > 1e-5f) ? (d / cmax) : 0.0f;
    *v_out = cmax;
}

/* Tactile gradient slider bar for Hue (mode 0), Saturation (mode 1), and Brightness (mode 2) */
static bool ui_hsv_slider(UiCtx *u, int id, int x, int y, int w, int mode,
                          float h_deg, float s_val, float v_val, float *out) {
    int h = 22;
    bool hov = ui_in_rect(u, x - 8, y - 3, w + 16, h + 6);
    if (hov) { u->hot_id = id; u->cursor = UI_CURSOR_HAND; }
    if (hov && u->pressed) u->active_id = id;

    bool changed = false;
    float vmax = (mode == 0) ? 360.0f : 1.0f;
    if (u->active_id == id && u->down) {
        u->cursor = UI_CURSOR_HAND;
        float t = (float)(u->mx - x) / (float)(w > 1 ? w : 1);
        if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
        float nv = t * vmax;
        if (fabsf(nv - *out) > 0.0005f) { *out = nv; changed = true; }
    }

    int cy = y + h / 2;
    int bar_y0 = cy - 5, bar_y1 = cy + 5;
    int x0 = x < u->clip.x0 ? u->clip.x0 : x;
    int x1 = x + w > u->clip.x1 ? u->clip.x1 : x + w;
    int y0 = bar_y0 < u->clip.y0 ? u->clip.y0 : bar_y0;
    int y1 = bar_y1 > u->clip.y1 ? u->clip.y1 : bar_y1;
    if (x0 < x1 && y0 < y1) {
        float cx_b = (float)x + (float)w * 0.5f;
        float cy_b = (float)cy;
        float bx = (float)w * 0.5f;
        for (int xx = x0; xx < x1; xx++) {
            float t = (float)(xx - x) / (float)(w > 1 ? w - 1 : 1);
            uint32_t col = (mode == 0) ? ui_hsv_to_rgb(t * 360.0f, 0.92f, 0.96f)
                         : ((mode == 1) ? ui_hsv_to_rgb(h_deg, t, fmaxf(v_val, 0.20f))
                                        : ui_hsv_to_rgb(h_deg, s_val, t));
            for (int yy = y0; yy < y1; yy++) {
                float d = ui_sdf_rrect((float)xx + 0.5f - cx_b, (float)yy + 0.5f - cy_b, bx, 5.0f, 5.0f);
                if (d < 0.5f) {
                    uint32_t a = d <= -0.5f ? 255u : (uint32_t)((0.5f - d) * 255.0f + 0.5f);
                    u->fb[(size_t)yy * (size_t)u->w + (size_t)xx] =
                        (a >= 255u) ? ui_px_opaque(col) : ui_blend_rgb(u->fb[(size_t)yy * (size_t)u->w + (size_t)xx], col, a);
                }
            }
        }
    }
    ui_round_rect(u, x, bar_y0, w, 10, 5.0f, 0, 0, ui_col_line_strong(u), 190);

    float norm = *out / vmax;
    if (norm < 0.0f) norm = 0.0f; else if (norm > 1.0f) norm = 1.0f;
    float kx = (float)x + norm * (float)w;
    uint32_t knob_col = (mode == 0) ? ui_hsv_to_rgb(*out, 0.95f, 0.98f)
                                    : ui_hsv_to_rgb(h_deg, (mode == 1) ? *out : s_val, (mode == 2) ? *out : v_val);
    bool active = (u->active_id == id) || hov;
    ui_circle(u, kx, (float)cy, active ? 9.0f : 7.8f, knob_col, 255, UCOL_TEXT, 255, 2.2f);
    return changed;
}

/* ==================== ANTI-ALIASED INTER / JETBRAINS MONO TEXT ==================== */

static inline int ui_next_glyph_idx(const char **pp) {
    const unsigned char *p = (const unsigned char *)(*pp);
    if (!p || !*p) return -1;
    unsigned char c = *p;
    if (c < 0x80) {
        *pp += 1;
        if (c >= 32 && c <= 126) return (int)(c - 32);
        return 0; /* space */
    }
    /* UTF-8 extras: · (C2 B7), × (C3 97), ° (C2 B0), — (E2 80 94) */
    if (c == 0xC2 && p[1] == 0xB7) { *pp += 2; return 95; }
    if (c == 0xC3 && p[1] == 0x97) { *pp += 2; return 96; }
    if (c == 0xE2 && p[1] == 0x80 && p[2] == 0x94) { *pp += 3; return 97; }
    if (c == 0xC2 && p[1] == 0xB0) { *pp += 2; return 98; }
    /* Skip unknown UTF-8 sequence safely */
    *pp += 1;
    while (((unsigned char)(**pp) & 0xC0) == 0x80) *pp += 1;
    return 0;
}

static int ui_text_w_ctx(const UiCtx *u, int font_id, const char *s) {
    if (!s || font_id < 0 || font_id >= UI_FONT_COUNT) return 0;
    const UiFont *f = ui_get_font(u, font_id);
    int w = 0;
    const char *p = s;
    while (*p) {
        int gi = ui_next_glyph_idx(&p);
        if (gi >= 0 && gi < UI_FONT_NUM_GLYPHS) w += f->glyphs[gi].adv;
    }
    return w;
}

static void ui_text(UiCtx *u, int font_id, int x, int y, const char *s, uint32_t rgb, uint8_t alpha) {
    if (!s || !s[0] || alpha == 0 || font_id < 0 || font_id >= UI_FONT_COUNT) return;
    const UiFont *f = ui_get_font(u, font_id);
    int pen_x = x;
    const char *p = s;
    while (*p) {
        int gi = ui_next_glyph_idx(&p);
        if (gi < 0 || gi >= UI_FONT_NUM_GLYPHS) continue;
        const UiGlyph *g = &f->glyphs[gi];
        int gx = pen_x + g->ox;
        int gy = y + g->oy;
        if (g->w > 0 && g->h > 0 &&
            gx + g->w > u->clip.x0 && gx < u->clip.x1 &&
            gy + g->h > u->clip.y0 && gy < u->clip.y1) {
            const uint8_t *bm = UI_FONT_ATLAS + g->off;
            int sx0 = gx < u->clip.x0 ? (u->clip.x0 - gx) : 0;
            int sy0 = gy < u->clip.y0 ? (u->clip.y0 - gy) : 0;
            int sx1 = gx + g->w > u->clip.x1 ? (u->clip.x1 - gx) : g->w;
            int sy1 = gy + g->h > u->clip.y1 ? (u->clip.y1 - gy) : g->h;
            for (int r = sy0; r < sy1; r++) {
                uint32_t *drow = u->fb + (size_t)(gy + r) * (size_t)u->w + (size_t)gx;
                const uint8_t *srow = bm + (size_t)r * (size_t)g->w;
                for (int c = sx0; c < sx1; c++) {
                    uint32_t cov = srow[c];
                    if (cov) {
                        uint32_t a = (alpha >= 255) ? cov : ((cov * (uint32_t)alpha) / 255u);
                        drow[c] = ui_blend_rgb(drow[c], rgb, a);
                    }
                }
            }
        }
        pen_x += g->adv;
    }
}

/* Draw single-line text clipped cleanly with "..." if wider than max_w */
static void ui_text_ellip(UiCtx *u, int font_id, int x, int y, int max_w, const char *s, uint32_t rgb, uint8_t alpha) {
    if (!s || !s[0] || max_w <= 8) return;
    if (ui_text_w_ctx(u, font_id, s) <= max_w) {
        ui_text(u, font_id, x, y, s, rgb, alpha);
        return;
    }
    int ell_w = ui_text_w_ctx(u, font_id, "...");
    char buf[256];
    size_t len = 0;
    int cur_w = 0;
    const UiFont *f = ui_get_font(u, font_id);
    const char *p = s;
    while (*p && len + 5 < sizeof(buf)) {
        const char *prev = p;
        int gi = ui_next_glyph_idx(&p);
        int adv = (gi >= 0 && gi < UI_FONT_NUM_GLYPHS) ? f->glyphs[gi].adv : 0;
        if (cur_w + adv + ell_w > max_w) break;
        size_t bytes = (size_t)(p - prev);
        memcpy(buf + len, prev, bytes);
        len += bytes;
        cur_w += adv;
    }
    memcpy(buf + len, "...", 4);
    ui_text(u, font_id, x, y, buf, rgb, alpha);
}

/* Draw text centered inside rect (x,y,w,h), strictly contained & auto-ellipsized so Large text NEVER escapes its frame! */
static void ui_text_center(UiCtx *u, int font_id, int x, int y, int w, int h, const char *s, uint32_t rgb, uint8_t alpha) {
    if (!s || !s[0] || w <= 4 || h <= 2) return;
    const UiFont *f = ui_get_font(u, font_id);
    int tw = ui_text_w_ctx(u, font_id, s);
    int ty = y + (h - f->line_h) / 2;
    ui_clip_push(u, x + 2, y, w - 4, h);
    if (tw <= w - 8) {
        ui_text(u, font_id, x + (w - tw) / 2, ty, s, rgb, alpha);
    } else {
        ui_text_ellip(u, font_id, x + 4, ty, w - 8, s, rgb, alpha);
    }
    ui_clip_pop(u);
}

/* ==================== CRISP VECTOR ICONS (ZERO EMOJI) ==================== */

static void ui_draw_icon(UiCtx *u, int icon, float cx, float cy, float sz, uint32_t rgb, uint8_t a) {
    float r = sz * 0.5f;
    switch (icon) {
        case UI_ICON_LOGO:
            ui_circle(u, cx - r * 0.42f, cy, r * 0.28f, rgb, a, 0, 0, 0);
            ui_circle(u, cx + r * 0.42f, cy, r * 0.28f, rgb, a, 0, 0, 0);
            break;
        case UI_ICON_POWER:
            ui_circle(u, cx, cy + r * 0.1f, r * 0.68f, 0, 0, rgb, a, 1.8f);
            ui_fill_rect(u, (int)(cx - 2.5f), (int)(cy - r * 0.9f), 5, (int)(r * 0.9f), UCOL_DANGER_BG, 255);
            ui_line_aa(u, cx, cy - r * 0.85f, cx, cy + r * 0.05f, 1.9f, rgb, a);
            break;
        case UI_ICON_PLUS:
            ui_line_aa(u, cx - r * 0.65f, cy, cx + r * 0.65f, cy, 1.8f, rgb, a);
            ui_line_aa(u, cx, cy - r * 0.65f, cx, cy + r * 0.65f, 1.8f, rgb, a);
            break;
        case UI_ICON_CLOSE:
            ui_line_aa(u, cx - r * 0.55f, cy - r * 0.55f, cx + r * 0.55f, cy + r * 0.55f, 1.7f, rgb, a);
            ui_line_aa(u, cx + r * 0.55f, cy - r * 0.55f, cx - r * 0.55f, cy + r * 0.55f, 1.7f, rgb, a);
            break;
        case UI_ICON_UPLOAD:
            ui_line_aa(u, cx, cy + r * 0.55f, cx, cy - r * 0.55f, 1.8f, rgb, a);
            ui_line_aa(u, cx, cy - r * 0.55f, cx - r * 0.48f, cy - r * 0.05f, 1.8f, rgb, a);
            ui_line_aa(u, cx, cy - r * 0.55f, cx + r * 0.48f, cy - r * 0.05f, 1.8f, rgb, a);
            break;
        case UI_ICON_CHECK:
            ui_line_aa(u, cx - r * 0.55f, cy + r * 0.05f, cx - r * 0.12f, cy + r * 0.48f, 2.0f, rgb, a);
            ui_line_aa(u, cx - r * 0.12f, cy + r * 0.48f, cx + r * 0.60f, cy - r * 0.45f, 2.0f, rgb, a);
            break;
        case UI_ICON_MOVE:
            ui_line_aa(u, cx - r * 0.72f, cy, cx + r * 0.72f, cy, 1.6f, rgb, a);
            ui_line_aa(u, cx, cy - r * 0.72f, cx, cy + r * 0.72f, 1.6f, rgb, a);
            ui_line_aa(u, cx - r * 0.72f, cy, cx - r * 0.42f, cy - r * 0.28f, 1.4f, rgb, a);
            ui_line_aa(u, cx - r * 0.72f, cy, cx - r * 0.42f, cy + r * 0.28f, 1.4f, rgb, a);
            ui_line_aa(u, cx + r * 0.72f, cy, cx + r * 0.42f, cy - r * 0.28f, 1.4f, rgb, a);
            ui_line_aa(u, cx + r * 0.72f, cy, cx + r * 0.42f, cy + r * 0.28f, 1.4f, rgb, a);
            break;
        case UI_ICON_CHEVRON_DOWN:
            ui_line_aa(u, cx - r * 0.5f, cy - r * 0.22f, cx, cy + r * 0.30f, 1.6f, rgb, a);
            ui_line_aa(u, cx, cy + r * 0.30f, cx + r * 0.5f, cy - r * 0.22f, 1.6f, rgb, a);
            break;
        case UI_ICON_CHEVRON_RIGHT:
            ui_line_aa(u, cx - r * 0.22f, cy - r * 0.5f, cx + r * 0.30f, cy, 1.6f, rgb, a);
            ui_line_aa(u, cx + r * 0.30f, cy, cx - r * 0.22f, cy + r * 0.5f, 1.6f, rgb, a);
            break;
        case UI_ICON_TRASH:
            ui_line_aa(u, cx - r * 0.6f, cy - r * 0.45f, cx + r * 0.6f, cy - r * 0.45f, 1.5f, rgb, a);
            ui_line_aa(u, cx - r * 0.42f, cy - r * 0.45f, cx - r * 0.34f, cy + r * 0.6f, 1.5f, rgb, a);
            ui_line_aa(u, cx + r * 0.42f, cy - r * 0.45f, cx + r * 0.34f, cy + r * 0.6f, 1.5f, rgb, a);
            ui_line_aa(u, cx - r * 0.34f, cy + r * 0.6f, cx + r * 0.34f, cy + r * 0.6f, 1.5f, rgb, a);
            break;
        case UI_ICON_UNDO:
            ui_line_aa(u, cx - r * 0.55f, cy - r * 0.1f, cx + r * 0.45f, cy - r * 0.1f, 1.6f, rgb, a);
            ui_line_aa(u, cx - r * 0.55f, cy - r * 0.1f, cx - r * 0.15f, cy - r * 0.52f, 1.6f, rgb, a);
            ui_line_aa(u, cx - r * 0.55f, cy - r * 0.1f, cx - r * 0.15f, cy + r * 0.32f, 1.6f, rgb, a);
            break;
        case UI_ICON_REFRESH:
            ui_circle(u, cx, cy, r * 0.62f, 0, 0, rgb, a, 1.6f);
            ui_line_aa(u, cx + r * 0.35f, cy - r * 0.72f, cx + r * 0.68f, cy - r * 0.25f, 1.6f, rgb, a);
            break;
        case UI_ICON_FOLDER:
            ui_round_rect(u, (int)(cx - r * 0.72f), (int)(cy - r * 0.42f), (int)(sz * 0.72f), (int)(sz * 0.52f), 2.5f, 0, 0, rgb, a);
            ui_line_aa(u, cx - r * 0.65f, cy - r * 0.48f, cx - r * 0.12f, cy - r * 0.48f, 1.7f, rgb, a);
            break;
        case UI_ICON_SPARKLE:
            ui_line_aa(u, cx, cy - r * 0.75f, cx, cy + r * 0.75f, 1.5f, rgb, a);
            ui_line_aa(u, cx - r * 0.75f, cy, cx + r * 0.75f, cy, 1.5f, rgb, a);
            break;
        case UI_ICON_EXPAND:
            ui_line_aa(u, cx - r * 0.65f, cy - r * 0.65f, cx - r * 0.18f, cy - r * 0.65f, 1.5f, rgb, a);
            ui_line_aa(u, cx - r * 0.65f, cy - r * 0.65f, cx - r * 0.65f, cy - r * 0.18f, 1.5f, rgb, a);
            ui_line_aa(u, cx + r * 0.65f, cy + r * 0.65f, cx + r * 0.18f, cy + r * 0.65f, 1.5f, rgb, a);
            ui_line_aa(u, cx + r * 0.65f, cy + r * 0.65f, cx + r * 0.65f, cy + r * 0.18f, 1.5f, rgb, a);
            break;
    }
}

/* ==================== IMMEDIATE-MODE WIDGETS ==================== */

static bool ui_btn(UiCtx *u, int id, int x, int y, int w, int h, const char *label, int style, bool active) {
    bool hov = ui_in_rect(u, x, y, w, h);
    if (hov) { u->hot_id = id; u->cursor = UI_CURSOR_HAND; }
    if (hov && u->pressed) u->active_id = id;
    bool clicked = (u->active_id == id && u->released && hov);

    uint32_t acc = ui_col_accent(u), acc_hi = ui_col_accent_hi(u);
    uint32_t acc_bg = ui_col_accent_bg(u), acc_ln = ui_col_accent_line(u);
    uint32_t ln = ui_col_line(u), ln_s = ui_col_line_strong(u);

    uint32_t bg = UCOL_BG_SURF_HI, brd = ln_s, txt = UCOL_TEXT;
    uint8_t bg_a = 255, brd_a = 255;
    int font_id = UI_FONT_SB;

    if (style == UI_BTN_PRIMARY) {
        bg = hov ? acc_hi : acc;
        brd_a = 0;
        txt = UCOL_ACCENT_DARK;
    } else if (style == UI_BTN_DANGER) {
        bg = hov ? 0x35181Du : UCOL_DANGER_BG;
        brd = UCOL_DANGER_LINE;
        txt = UCOL_DANGER;
    } else if (style == UI_BTN_ACCENT_OUTLINE) {
        bg = active ? acc_bg : (hov ? UCOL_BG_SURF_HI : UCOL_BG_SURF);
        brd = active ? acc : (hov ? ln_s : ln);
        txt = active ? acc : UCOL_TEXT;
    } else if (style == UI_BTN_GHOST) {
        bg = active ? acc_bg : (hov ? UCOL_BG_SURF_HI : 0);
        bg_a = (active || hov) ? 255 : 0;
        brd = active ? acc_ln : 0;
        brd_a = active ? 255 : 0;
        txt = active ? acc : (hov ? UCOL_TEXT : UCOL_TEXT_SUB);
        font_id = active ? UI_FONT_SB : UI_FONT_SM;
    } else {
        bg = active ? UCOL_BG_SURF_ACT : (hov ? 0x222938u : UCOL_BG_SURF_HI);
        brd = active ? acc_ln : (hov ? 0x4A5878u : ln_s);
        txt = active ? acc : UCOL_TEXT;
    }

    ui_round_rect(u, x, y, w, h, 9.0f, bg, bg_a, brd, brd_a);
    if (label && label[0]) ui_text_center(u, font_id, x, y, w, h, label, txt, 255);
    return clicked;
}

static bool ui_toggle(UiCtx *u, int id, int x, int y, bool *val) {
    int w = 44, h = 24;
    bool hov = ui_in_rect(u, x - 3, y - 3, w + 6, h + 6);
    if (hov) { u->hot_id = id; u->cursor = UI_CURSOR_HAND; }
    if (hov && u->pressed) u->active_id = id;
    bool changed = false;
    if (u->active_id == id && u->released && hov) {
        *val = !(*val);
        changed = true;
    }
    bool on = *val;
    uint32_t acc = ui_col_accent(u);
    ui_round_rect(u, x, y, w, h, 12.0f,
                  on ? acc : UCOL_BG_SURF_ACT, 255,
                  on ? acc : ui_col_line_strong(u), 255);
    float kx = on ? (float)(x + w - 12) : (float)(x + 12);
    ui_circle(u, kx, (float)y + 12.0f, 9.0f, on ? UCOL_ACCENT_DARK : UCOL_TEXT, 255, 0, 0, 0);
    return changed;
}

static bool ui_slider(UiCtx *u, int id, int x, int y, int w, float *val, float vmin, float vmax) {
    int h = 24;
    bool hov = ui_in_rect(u, x - 8, y - 3, w + 16, h + 6);
    if (hov) { u->hot_id = id; u->cursor = UI_CURSOR_HAND; }
    if (hov && u->pressed) u->active_id = id;

    bool changed = false;
    if (u->active_id == id && u->down) {
        u->cursor = UI_CURSOR_HAND;
        float t = (float)(u->mx - x) / (float)(w > 1 ? w : 1);
        if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
        float nv = vmin + t * (vmax - vmin);
        if (fabsf(nv - *val) > 0.0001f) { *val = nv; changed = true; }
    }

    float norm = (*val - vmin) / ((vmax - vmin) != 0.0f ? (vmax - vmin) : 1.0f);
    if (norm < 0.0f) norm = 0.0f; else if (norm > 1.0f) norm = 1.0f;
    int cy = y + h / 2;
    int fill_w = (int)(norm * (float)w + 0.5f);
    uint32_t acc = ui_col_accent(u);

    /* Bigger, thicker, easier-to-grab slider track (6px) & knob (8.5px)! */
    ui_round_rect(u, x, cy - 3, w, 6, 3.0f, UCOL_BG_SURF_ACT, 255, ui_col_line(u), u->high_contrast ? 255 : 140);
    if (fill_w > 3) ui_round_rect(u, x, cy - 3, fill_w, 6, 3.0f, acc, 255, 0, 0);
    float kx = (float)x + norm * (float)w;
    bool active = (u->active_id == id) || hov;
    ui_circle(u, kx, (float)cy, active ? 9.0f : 7.8f, UCOL_TEXT, 255, acc, active ? 255 : 190, 2.0f);
    return changed;
}

static bool ui_segmented(UiCtx *u, int base_id, int x, int y, int w, int h,
                         const char **labels, int count, int *selected) {
    if (count <= 0) return false;
    uint32_t acc = ui_col_accent(u), acc_bg = ui_col_accent_bg(u), acc_ln = ui_col_accent_line(u);
    ui_round_rect(u, x, y, w, h, 10.0f, UCOL_BG_CHROME, 255, ui_col_line_strong(u), 255);
    int pad = 3;
    int iw = (w - pad * 2) / count;
    bool changed = false;
    for (int i = 0; i < count; i++) {
        int bx = x + pad + i * iw;
        int bw = (i == count - 1) ? (x + w - pad - bx) : iw;
        int by = y + pad, bh = h - pad * 2;
        bool act = (*selected == i);
        bool hov = ui_in_rect(u, bx, by, bw, bh);
        if (hov) { u->hot_id = base_id + i; u->cursor = UI_CURSOR_HAND; }
        if (hov && u->pressed) u->active_id = base_id + i;
        if (u->active_id == base_id + i && u->released && hov) {
            if (*selected != i) { *selected = i; changed = true; }
        }
        if (act) {
            ui_round_rect(u, bx, by, bw, bh, 7.5f, acc_bg, 255, acc_ln, 255);
        } else if (hov) {
            ui_round_rect(u, bx, by, bw, bh, 7.5f, UCOL_BG_SURF, 220, 0, 0);
        }
        ui_text_center(u, act ? UI_FONT_SB : UI_FONT_SM, bx, by, bw, bh,
                       labels[i], act ? acc : (hov ? UCOL_TEXT : UCOL_TEXT_SUB), 255);
    }
    return changed;
}

#endif /* GLIMDESK_UI_H */
