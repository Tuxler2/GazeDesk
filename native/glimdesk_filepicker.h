/*
 * GlimDesk Built-In Native File Picker Modal (Pure C11, Zero Dependencies)
 * Used seamlessly on Linux when zenity/kdialog are absent (e.g., minimal Arch/dwm/i3 setups)
 * so picking photos or character images ALWAYS works smoothly without freezing the window!
 */

#ifndef GLIMDESK_FILEPICKER_H
#define GLIMDESK_FILEPICKER_H

#include "glimdesk_ui.h"
#include "glimdesk_platform.h"

#define FP_MAX_ENTRIES 256

typedef struct {
    char name[160];
    bool is_dir;
} FpEntry;

typedef struct {
    bool open;
    int target; /* 1=Backdrop Photo, 2=Character Forge Image */
    char dir[1024];
    FpEntry entries[FP_MAX_ENTRIES];
    int count;
    int selected;
    float scroll_y;

    /* Live thumbnail preview of selected image */
    uint32_t preview[200 * 140];
    bool has_preview;
    char preview_info[96];
} FilePicker;

#ifndef _WIN32
static bool fp_is_image_ext(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return false;
    return ve_ends_with_ci(dot, ".png") || ve_ends_with_ci(dot, ".jpg") ||
           ve_ends_with_ci(dot, ".jpeg") || ve_ends_with_ci(dot, ".bmp") ||
           ve_ends_with_ci(dot, ".gif") || ve_ends_with_ci(dot, ".tga");
}

static int fp_cmp_entries(const void *a, const void *b) {
    const FpEntry *ea = (const FpEntry *)a, *eb = (const FpEntry *)b;
    if (ea->is_dir != eb->is_dir) return ea->is_dir ? -1 : 1;
    for (int i = 0; ea->name[i] || eb->name[i]; i++) {
        int ca = tolower((unsigned char)ea->name[i]);
        int cb = tolower((unsigned char)eb->name[i]);
        if (ca != cb) return ca - cb;
    }
    return 0;
}
#endif

static void fp_load_dir(FilePicker *fp, const char *dir_path) {
    snprintf(fp->dir, sizeof(fp->dir), "%s", dir_path);
    fp->count = 0;
    fp->selected = -1;
    fp->scroll_y = 0.0f;
    fp->has_preview = false;
    fp->preview_info[0] = '\0';

#ifndef _WIN32
    DIR *d = opendir(fp->dir);
    if (!d) return;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL && fp->count < FP_MAX_ENTRIES) {
        if (ent->d_name[0] == '.') continue; /* skip hidden dotfiles */
        char full[1280];
        snprintf(full, sizeof(full), "%s/%s", fp->dir, ent->d_name);
        struct stat st;
        if (stat(full, &st) != 0) continue;
        bool is_dir = S_ISDIR(st.st_mode);
        if (!is_dir && !fp_is_image_ext(ent->d_name)) continue;
        snprintf(fp->entries[fp->count].name, sizeof(fp->entries[fp->count].name), "%.155s", ent->d_name);
        fp->entries[fp->count].is_dir = is_dir;
        fp->count++;
    }
    closedir(d);
    if (fp->count > 1) qsort(fp->entries, (size_t)fp->count, sizeof(FpEntry), fp_cmp_entries);
#endif
}

static void fp_load_preview(FilePicker *fp, const char *full_path) {
    fp->has_preview = false;
    fp->preview_info[0] = '\0';
    size_t flen = 0;
    char *buf = ve_read_file_alloc(full_path, &flen);
    if (!buf || flen < 16) { free(buf); return; }
    int w = 0, h = 0, comp = 0;
    unsigned char *rgb = stbi_load_from_memory((const stbi_uc *)buf, (int)flen, &w, &h, &comp, 3);
    free(buf);
    if (!rgb || w < 4 || h < 4) { stbi_image_free(rgb); return; }

    float sc = fminf(200.0f / (float)w, 140.0f / (float)h);
    int dw = (int)lrintf((float)w * sc); if (dw < 2) dw = 2;
    int dh = (int)lrintf((float)h * sc); if (dh < 2) dh = 2;
    int ox = (200 - dw) / 2, oy = (140 - dh) / 2;
    for (int i = 0; i < 200 * 140; i++) fp->preview[i] = ui_px_opaque(UCOL_BG_WELL);
    for (int y = 0; y < dh; y++) {
        int sy = (y * h) / dh;
        for (int x = 0; x < dw; x++) {
            int sx = (x * w) / dw;
            const uint8_t *p = rgb + ((size_t)sy * (size_t)w + (size_t)sx) * 3u;
            fp->preview[(size_t)(oy + y) * 200u + (size_t)(ox + x)] =
                (0xFFu << 24) | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
        }
    }
    stbi_image_free(rgb);
    fp->has_preview = true;
    snprintf(fp->preview_info, sizeof(fp->preview_info), "%d \xc3\x97 %d", w, h);
}

#ifndef _WIN32
static void fp_open(FilePicker *fp, int target) {
    fp->open = true;
    fp->target = target;
    if (!fp->dir[0]) {
        const char *home = getenv("HOME");
        if (!home || !home[0]) home = "/";
        char pics[1024];
        snprintf(pics, sizeof(pics), "%s/Pictures", home);
        struct stat st;
        if (stat(pics, &st) == 0 && S_ISDIR(st.st_mode)) fp_load_dir(fp, pics);
        else fp_load_dir(fp, home);
    } else {
        char keep[1024];
        snprintf(keep, sizeof(keep), "%s", fp->dir);
        fp_load_dir(fp, keep);
    }
}
#endif

/* Returns true when user selects an image file (writes full path into out_path) */
static bool fp_draw_modal(UiCtx *u, FilePicker *fp, char *out_path, size_t cap) {
    if (!fp->open) return false;
    bool chosen = false;

    ui_fill_rect(u, 0, 0, u->w, u->h, 0x030407u, 220);
    int mw = u->w - 120; if (mw > 760) mw = 760; if (mw < 560) mw = 560;
    int mh = u->h - 100; if (mh > 520) mh = 520; if (mh < 400) mh = 400;
    int mx = (u->w - mw) / 2, my = (u->h - mh) / 2;

    ui_round_rect(u, mx, my, mw, mh, 14.0f, UCOL_BG_PANEL, 255, UCOL_LINE_STRONG, 255);
    ui_fill_rect(u, mx + 1, my + 52, mw - 2, 1, UCOL_LINE, 255);
    ui_text(u, UI_FONT_MD, mx + 20, my + 16, "Choose Image (PNG, JPG, BMP, GIF)", UCOL_TEXT, 255);
    if (ui_btn(u, 9600, mx + mw - 94, my + 11, 78, 30, "Cancel", UI_BTN_SECONDARY, false)) {
        fp->open = false;
        return false;
    }

    /* Quick folder shortcuts strip */
    const char *home = getenv("HOME");
    if (!home || !home[0]) home = "/";
    const char *qnames[5] = { "Up ..", "Home", "Pictures", "Downloads", "Desktop" };
    int qx = mx + 16, qy = my + 62;
    for (int i = 0; i < 5; i++) {
        int qw = (i == 0) ? 62 : 84;
        if (ui_btn(u, 9610 + i, qx, qy, qw, 26, qnames[i], UI_BTN_SECONDARY, false)) {
            char nd[1024];
            if (i == 0) {
                snprintf(nd, sizeof(nd), "%s", fp->dir);
                char *sl = strrchr(nd, '/');
                if (sl && sl != nd) *sl = '\0';
                else snprintf(nd, sizeof(nd), "/");
            } else if (i == 1) snprintf(nd, sizeof(nd), "%s", home);
            else snprintf(nd, sizeof(nd), "%s/%s", home, qnames[i]);
            struct stat st;
            if (stat(nd, &st) == 0 && S_ISDIR(st.st_mode)) fp_load_dir(fp, nd);
        }
        qx += qw + 6;
    }
    ui_text_ellip(u, UI_FONT_MONO, mx + 16, my + 96, mw - 32, fp->dir, UCOL_TEXT_DIM, 255);

    /* File List (Left) + Preview Pane (Right) */
    int lx = mx + 16, ly = my + 118, lw = mw - 248, lh = mh - 180;
    int rx = lx + lw + 12, rw = 204;

    ui_round_rect(u, lx, ly, lw, lh, 10.0f, UCOL_BG_CHROME, 255, UCOL_LINE, 255);
    if (ui_in_rect(u, lx, ly, lw, lh) && u->wheel != 0) fp->scroll_y -= (float)u->wheel * 34.0f;
    float max_sc = (float)(fp->count * 30 - lh + 10);
    if (max_sc < 0.0f) max_sc = 0.0f;
    if (fp->scroll_y < 0.0f) fp->scroll_y = 0.0f;
    if (fp->scroll_y > max_sc) fp->scroll_y = max_sc;

    ui_clip_push(u, lx + 2, ly + 2, lw - 4, lh - 4);
    if (fp->count == 0) {
        ui_text_center(u, UI_FONT_SM, lx, ly + 30, lw, 24, "No images or folders here", UCOL_TEXT_DIM, 255);
    }
    for (int i = 0; i < fp->count; i++) {
        int ry = ly + 6 + i * 30 - (int)lrintf(fp->scroll_y);
        if (ry + 28 < ly || ry > ly + lh) continue;
        bool sel = (fp->selected == i);
        bool hov = ui_in_rect(u, lx + 6, ry, lw - 12, 26);
        if (hov) {
            u->cursor = UI_CURSOR_HAND;
            if (u->pressed) {
                if (fp->entries[i].is_dir) {
                    char nd[1280];
                    snprintf(nd, sizeof(nd), "%s/%s", fp->dir, fp->entries[i].name);
                    fp_load_dir(fp, nd);
                    break;
                } else {
                    fp->selected = i;
                    char full[1280];
                    snprintf(full, sizeof(full), "%s/%s", fp->dir, fp->entries[i].name);
                    if (u->double_clicked) {
                        snprintf(out_path, cap, "%s", full);
                        fp->open = false;
                        chosen = true;
                        break;
                    } else {
                        fp_load_preview(fp, full);
                    }
                }
            }
        }
        if (sel) ui_round_rect(u, lx + 6, ry, lw - 12, 26, 6.0f, UCOL_ACCENT_BG, 255, UCOL_ACCENT_LINE, 255);
        else if (hov) ui_round_rect(u, lx + 6, ry, lw - 12, 26, 6.0f, UCOL_BG_SURF_HI, 255, 0, 0);

        if (fp->entries[i].is_dir) {
            ui_draw_icon(u, UI_ICON_FOLDER, (float)(lx + 20), (float)(ry + 13), 12.0f, UCOL_ACCENT, 255);
            ui_text_ellip(u, UI_FONT_SB, lx + 34, ry + 5, lw - 48, fp->entries[i].name, UCOL_TEXT, 255);
        } else {
            ui_circle(u, (float)(lx + 20), (float)(ry + 13), 3.0f, sel ? UCOL_ACCENT : UCOL_TEXT_DIM, 255, 0, 0, 0);
            ui_text_ellip(u, UI_FONT_SM, lx + 34, ry + 5, lw - 48, fp->entries[i].name, sel ? UCOL_ACCENT : UCOL_TEXT_SUB, 255);
        }
    }
    ui_clip_pop(u);

    /* Right preview card */
    ui_round_rect(u, rx, ly, rw, lh, 10.0f, UCOL_BG_CHROME, 255, UCOL_LINE, 255);
    if (fp->has_preview) {
        ui_blit_rounded(u, rx + 2, ly + 10, 200, 140, 8.0f, fp->preview, 200, 140);
        ui_text_center(u, UI_FONT_MONO, rx, ly + 160, rw, 18, fp->preview_info, UCOL_TEXT_SUB, 255);
    } else {
        ui_text_center(u, UI_FONT_XS, rx, ly + lh / 2 - 10, rw, 20, "Click an image to preview", UCOL_TEXT_DIM, 255);
    }

    /* Bottom Select Button */
    bool can_open = (fp->selected >= 0 && fp->selected < fp->count && !fp->entries[fp->selected].is_dir);
    if (ui_btn(u, 9650, mx + mw - 170, my + mh - 48, 154, 34, "Open Selected",
               can_open ? UI_BTN_PRIMARY : UI_BTN_SECONDARY, false) && can_open) {
        snprintf(out_path, cap, "%s/%s", fp->dir, fp->entries[fp->selected].name);
        fp->open = false;
        chosen = true;
    }
    return chosen;
}

#endif /* GLIMDESK_FILEPICKER_H */
