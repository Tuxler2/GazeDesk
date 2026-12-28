/*
 * GlimDesk Native C11 Desktop Studio (Windows Win32 + Linux X11)
 * 100% Native GUI — zero browser, zero HTML, zero HTTP server, true double-buffered 60 FPS.
 *
 * Features:
 *   - True Double-Buffered Rendering (Linux X11 back_fb + XSync + XShm; Win32 DIB + GdiFlush)
 *     for zero black flashing, zero tearing, and minimal CPU usage.
 *   - Instant Live Auto-Apply (configurable in Settings): hot-reloads the live wallpaper in-place
 *     without tearing down or removing the desktop window.
 *   - Characters tab: pure visual ASCII-art gallery rendered directly by the native Engine
 *     (no breed names), 11-color theme rail, Edit/Customize existing characters & remix built-ins.
 *   - Music tab: 60 FPS 24-bar 3-band spectrum visualizer, BPM/Mood/Track, 5 Dance Styles, 5 Personalities.
 *   - Backdrop tab: 6 Ambient Scenes, native Photo import (Win32 dialog / Linux built-in FilePicker / drag-drop),
 *     palette matching, bokeh blur, fit/blend, and 1:1 Screen Move & Resize.
 *   - Settings tab: App-wide settings ONLY (Engine ON/OFF/Restart, Autostart, Fullscreen Pause,
 *     Auto-Apply toggle, 20/30/45/60 FPS target, Global Mouse/Invert/Left+Right Click, Auto-Updater,
 *     Config Folder, Backup Config, Engine Log, Reset Defaults, Shortcuts, GPLv3).
 *   - Character Forge: 3-mode (Build / Living Image / Paint) creator with live 60 FPS ASCII preview.
 */

#ifndef GLIMDESK_STUDIO_H
#define GLIMDESK_STUDIO_H

#include "glimdesk_platform.h"
#include "glimdesk_ui.h"
#include "glimdesk_filepicker.h"
#include "glimdesk_forge.h"

#define THUMB_W 168
#define THUMB_H 106
#define MAX_TOTAL_THUMBS (NUM_CAT_STYLES + STUDIO_MAX_CUSTOM_CHARS)

static const uint32_t STUDIO_THEME_SWATCH[NUM_EYES] = {
    0xE0485Au, 0xE3A53Bu, 0x38BDF8u, 0xC8965Au, 0x34D399u,
    0xC084FCu, 0xFB7138u, 0xF9A8D4u, 0x7DD3FCu, 0xFACC15u, 0x8FE64Cu
};

static const int STUDIO_THEME_ORDER[NUM_EYES] = { 10, 1, 0, 2, 3, 4, 5, 6, 7, 8, 9 };

/* Rich dark wallpaper base tints (actual desktop RGB) + vibrant swatch preview colors so every tint is immediately readable! */
#define STUDIO_BG_SWATCH_COUNT 8
static const uint32_t STUDIO_BG_SWATCHES[STUDIO_BG_SWATCH_COUNT] = {
    0x06070Bu, /* Obsidian */
    0x0E1B36u, /* Midnight Blue */
    0x1F1238u, /* Royal Violet */
    0x0B261Fu, /* Deep Emerald */
    0x2E111Au, /* Crimson Wine */
    0x2B1D0Eu, /* Warm Amber */
    0x0C2630u, /* Ocean Teal */
    0x1D2432u  /* Cool Slate */
};
static const uint32_t STUDIO_BG_SWATCH_VIS[STUDIO_BG_SWATCH_COUNT] = {
    0x181C28u, /* Obsidian */
    0x2563EBu, /* Midnight Blue */
    0x8B5CF6u, /* Royal Violet */
    0x10B981u, /* Deep Emerald */
    0xE11D48u, /* Crimson Wine */
    0xD97706u, /* Warm Amber */
    0x06B6D4u, /* Ocean Teal */
    0x64748Bu  /* Cool Slate */
};
static const char *STUDIO_BG_SWATCH_NAMES[STUDIO_BG_SWATCH_COUNT] = {
    "Obsidian", "Midnight Blue", "Royal Violet", "Deep Emerald",
    "Crimson Wine", "Warm Amber", "Ocean Teal", "Cool Slate"
};

typedef struct {
    Config cfg;
    Engine live_eng;
    Engine forge_eng;
    Engine thumb_eng;
    ForgeState forge;
    FilePicker picker;

    /* Live 1:1 monitor preview framebuffer */
    uint32_t *stage_fb;
    int *stage_xmap;
    int stage_w, stage_h;

    /* Pre-rendered real ASCII-art thumbnails for built-in (0..11) + custom chars */
    uint32_t thumbs[MAX_TOTAL_THUMBS][THUMB_W * THUMB_H];
    bool thumbs_valid[MAX_TOTAL_THUMBS];
    int thumbs_variant;
    bool thumbs_custom_pal;
    CustomCharMeta custom_chars[STUDIO_MAX_CUSTOM_CHARS];
    int custom_count;

    /* Ambient scene mini preview thumbnails (6 x 96x52) */
    uint32_t scene_thumbs[6][96 * 52];
    bool scene_thumbs_ready;

    /* Navigation & UI state */
    int tab;          /* 0=Gallery, 1=Behavior, 2=Backdrop, 3=Settings */
    int behavior_sub; /* 0=Music, 1=Animations */
    int char_filter;  /* 0=All, 1=Soft (0..5), 2=Sharp (6..11), 3=Custom */
    bool look_open;
    bool move_mode;
    bool adapt_photo_colors;
    bool auto_apply;  /* default true: every edit syncs live to desktop automatically */
    float scroll_y[4];
    float scroll_max[4];

    /* Dragging state on 1:1 stage */
    int stage_drag;   /* 0=none, 1=move, 2=resize */
    int drag_start_mx, drag_start_my;
    float drag_orig_ox, drag_orig_oy, drag_orig_zoom;

    /* Wallpaper daemon & live auto-apply state */
    bool wp_running;
    long wp_pid;
    bool user_disabled_wp;
    bool autostart;
    int screen_w, screen_h;
    bool dirty_cfg;
    bool pending_manual_sync;
    double dirty_since_ms;
    double last_status_poll_ms;

    /* Toast feedback */
    char toast_msg[128];
    double toast_until_ms;

    /* Background auto-updater state */
    volatile int upd_checking;      /* 0=idle, 1=checking, 2=done */
    volatile int upd_installing;    /* 0=idle, 1=downloading, 2=restarting, -1=error */
    UpdateCheckResult upd_res;
    char upd_install_err[160];
    bool upd_popup_dismissed;

    /* Live audio spectrum smoothing */
    float eq_bars[24];
    bool quit_requested;
} StudioApp;

/* ==================== BACKGROUND UPDATE CHECK THREAD ==================== */

#ifdef _WIN32
static DWORD WINAPI studio_upd_check_thread(LPVOID arg) {
    StudioApp *app = (StudioApp *)arg;
    UpdateCheckResult r;
    studio_check_github_update(&r);
    app->upd_res = r;
    app->upd_checking = 2;
    return 0;
}
#else
static void *studio_upd_check_thread(void *arg) {
    StudioApp *app = (StudioApp *)arg;
    UpdateCheckResult r;
    studio_check_github_update(&r);
    app->upd_res = r;
    app->upd_checking = 2;
    return NULL;
}
#endif

static void studio_start_update_check(StudioApp *app) {
    if (app->upd_checking == 1) return;
    app->upd_checking = 1;
#ifdef _WIN32
    HANDLE th = CreateThread(NULL, 0, studio_upd_check_thread, app, 0, NULL);
    if (th) CloseHandle(th); else app->upd_checking = 0;
#else
    pthread_t th;
    if (pthread_create(&th, NULL, studio_upd_check_thread, app) == 0) pthread_detach(th);
    else app->upd_checking = 0;
#endif
}

static void studio_begin_update_install(StudioApp *app) {
    if (app->upd_installing == 1 || app->upd_installing == 2) return;
    if (!app->upd_res.download_url[0]) return;
    app->upd_installing = 1;
    app->upd_install_err[0] = '\0';

    UpdateInstallTask *t = (UpdateInstallTask *)calloc(1, sizeof(UpdateInstallTask));
    if (!t) { app->upd_installing = -1; return; }
    snprintf(t->download_url, sizeof(t->download_url), "%s", app->upd_res.download_url);
    studio_get_self_exe(t->exe_path, sizeof(t->exe_path));
    snprintf(t->new_path, sizeof(t->new_path), "%s.new", t->exe_path);
    t->was_running = (studio_get_daemon_pid() > 0);
    t->status_flag = &app->upd_installing;
    t->err_out = app->upd_install_err;
    t->err_cap = sizeof(app->upd_install_err);

#ifdef _WIN32
    HANDLE th = CreateThread(NULL, 0, studio_install_update_thread, t, 0, NULL);
    if (th) CloseHandle(th); else { free(t); app->upd_installing = -1; }
#else
    pthread_t th;
    if (pthread_create(&th, NULL, studio_install_update_thread, t) == 0) pthread_detach(th);
    else { free(t); app->upd_installing = -1; }
#endif
}

/* ==================== LIVE AUTO-APPLY, IMAGE PICKING & THUMBNAILS ==================== */

static void studio_toast(StudioApp *app, const char *msg, double dur_ms) {
    snprintf(app->toast_msg, sizeof(app->toast_msg), "%s", msg);
    app->toast_until_ms = now_ms() + dur_ms;
}

typedef struct {
    const char *badge;
    bool has_eyes;
    bool can_wink;
    bool can_blink;
    bool can_happy;
    const char *happy_label;
    const char *happy_desc;
    const char *happy_trig;
    bool can_sleep;
    const char *sleep_label;
    const char *sleep_desc;
    bool can_scan;
    bool has_personality;
    bool has_halo;
    bool has_orbit;
    bool has_night_glow;
    bool has_gaze_speed;
} CharAnimCaps;

/* Compute exact supported animations & labels for the currently selected companion */
static CharAnimCaps studio_get_char_caps(const StudioApp *app) {
    CharAnimCaps c;
    memset(&c, 0, sizeof(c));
    int cs = app->cfg.cat_style;

    if (cs < 0) {
        int ec = app->live_eng.cchar.valid ? (int)app->live_eng.cchar.eye_count : 2;
        if (ec <= 0) {
            c.badge = "Custom \xc2\xb7 Eyeless";
            return c;
        }
        c.badge = (ec == 1) ? "Custom \xc2\xb7 1-Eye" : "Custom \xc2\xb7 2-Eye";
        c.has_eyes = true;
        c.can_wink = (ec >= 2);
        c.can_blink = true;
        c.can_happy = true;
        c.happy_label = "Happy Smile";
        c.happy_desc  = "Warm joyful expression";
        c.happy_trig  = "Happy";
        c.can_sleep = true;
        c.sleep_label = "Cozy Sleep";
        c.sleep_desc  = "Calm drowsy rest";
        c.can_scan = true;
        c.has_personality = true;
        c.has_halo = true;
        c.has_orbit = true;
        c.has_night_glow = true;
        c.has_gaze_speed = true;
        return c;
    }

    if (cs < 15) {
        /* Creatures (0..4 Felines, 5..14 Diverse Wild & Mythic Beasts) */
        bool is_cat = (cs <= 4);
        bool fierce = (cs == 7 || cs == 10); /* Dragon, Bat */
        c.badge = is_cat ? "Creatures \xc2\xb7 Feline"
                         : (fierce ? "Creatures \xc2\xb7 Fierce" : "Creatures \xc2\xb7 Companion");
        c.has_eyes = true;
        c.can_wink = true;
        c.can_blink = true;
        c.can_happy = !fierce;
        c.happy_label = is_cat ? "Happy Purr" : "Happy Smile";
        c.happy_desc  = is_cat ? "Always smiling & warm" : "Cheerful warm expression";
        c.happy_trig  = is_cat ? "Purr" : "Happy";
        c.can_sleep = true;
        c.sleep_label = fierce ? "Slumber" : "Cozy Sleep";
        c.sleep_desc  = is_cat ? "Drowsy snooze & purr" : "Calm low-lidded rest";
        c.can_scan = true;
        c.has_personality = true;
        c.has_halo = true;
        c.has_orbit = true;
        c.has_night_glow = true;
        c.has_gaze_speed = true;
        return c;
    }

    if (cs < 30) {
        /* Mecha (15..29): organic eye orbit/night glow do NOT apply to LED/cyber optics */
        int ms = cs - 15;
        bool screen_bot = (ms == 0 || ms == 1 || ms == 6 || ms == 9); /* CRT, DJ, Byte, Arcade */
        bool twin_optic = (ms == 0 || ms == 1 || ms == 3 || ms == 4 || ms == 6 || ms == 7 || ms == 9 || ms == 13);
        c.badge = screen_bot ? "Mecha \xc2\xb7 Screen Bot"
                : (twin_optic ? "Mecha \xc2\xb7 Twin Optic"
                : (ms == 10 ? "Mecha \xc2\xb7 Tri-Optic"
                : (ms == 11 ? "Mecha \xc2\xb7 Speaker Rig" : "Mecha \xc2\xb7 Single Core")));
        c.has_eyes = true;
        c.can_wink = twin_optic;
        c.can_blink = true;
        c.can_happy = screen_bot;
        c.happy_label = "Happy ^ ^";
        c.happy_desc  = "Joyful ^ ^ LED eyes";
        c.happy_trig  = "^ ^ Joy";
        c.can_sleep = true;
        c.sleep_label = "Standby";
        c.sleep_desc  = "Low-power dimmed optics";
        c.can_scan = true;
        c.has_personality = true;
        c.has_halo = true;
        c.has_orbit = false;
        c.has_night_glow = false;
        c.has_gaze_speed = true;
        return c;
    }

    /* Cosmic (30..44) */
    int ks = cs - 30;
    bool single_eye = (ks == 3 || ks == 5); /* Crescent Moon, Ophanim Seraph */
    bool friendly_cosmic = (ks == 0 || ks == 2 || ks == 6 || ks == 7 || ks == 12 || ks == 13);
    c.badge = single_eye ? "Cosmic \xc2\xb7 Single Eye"
                         : (friendly_cosmic ? "Cosmic \xc2\xb7 Astral" : "Cosmic \xc2\xb7 Arcane");
    c.has_eyes = true;
    c.can_wink = !single_eye;
    c.can_blink = true;
    c.can_happy = friendly_cosmic;
    c.happy_label = "Radiant Joy";
    c.happy_desc  = "Warm astral smiling glow";
    c.happy_trig  = "Joy";
    c.can_sleep = true;
    c.sleep_label = "Dormant";
    c.sleep_desc  = "Quiet celestial slumber";
    c.can_scan = true;
    c.has_personality = true;
    c.has_halo = true;
    c.has_orbit = true;
    c.has_night_glow = true;
    c.has_gaze_speed = true;
    return c;
}

static bool studio_idle_anim_supported(const CharAnimCaps *caps, int id) {
    if (id == 0 || id == 1 || id == 2) return true; /* Breathing, Floating, Vibe Bounce */
    if (id == 3) return caps->can_sleep;
    if (id == 4) return caps->can_scan;
    if (id == 5) return caps->can_happy;
    return false;
}

static void studio_sanitize_char_anim(StudioApp *app) {
    CharAnimCaps caps = studio_get_char_caps(app);
    if (!studio_idle_anim_supported(&caps, app->cfg.idle_anim)) {
        app->cfg.idle_anim = 0;
    }
}

static void studio_mark_dirty(StudioApp *app, bool immediate) {
    double t = now_ms();
    apply_config_to_engine(&app->live_eng, &app->cfg, t);
    app->dirty_cfg = true;
    app->pending_manual_sync = !app->auto_apply;
    app->dirty_since_ms = immediate ? (t - 500.0) : t;
}

static void studio_commit_to_desktop(StudioApp *app) {
    app->dirty_cfg = false;
    app->pending_manual_sync = false;
    if (!studio_save_config(&app->cfg)) return;

    long pid = studio_get_daemon_pid();
    if (pid <= 0 && app->wp_pid > 0 && studio_pid_alive(app->wp_pid)) {
        /* Daemon is still alive even if daemon.json was transiently busy/missing: recover & reload in-place! */
        pid = app->wp_pid;
        studio_write_daemon_state(pid);
    }
    if (pid > 0) {
        studio_reload_wallpaper_pid(pid);
        app->wp_running = true;
        app->wp_pid = pid;
    } else if (!app->user_disabled_wp) {
        long npid = studio_spawn_wallpaper();
        app->wp_pid = npid;
        app->wp_running = (npid > 0);
        if (app->wp_running) studio_toast(app, "Wallpaper active on desktop", 2200.0);
    }
}

static void studio_flush_auto_apply(StudioApp *app, double t) {
    if (!app->dirty_cfg || !app->auto_apply) return;
    if (t - app->dirty_since_ms < 75.0) return;
    studio_commit_to_desktop(app);
}

static void studio_invalidate_thumbs(StudioApp *app) {
    memset(app->thumbs_valid, 0, sizeof(app->thumbs_valid));
}

static void studio_refresh_custom_list(StudioApp *app) {
    app->custom_count = studio_list_custom_chars(app->custom_chars, STUDIO_MAX_CUSTOM_CHARS);
    for (int i = NUM_CAT_STYLES; i < MAX_TOTAL_THUMBS; i++) app->thumbs_valid[i] = false;
}

static void studio_handle_dropped_file(StudioApp *app, const char *path) {
    if (!path || !path[0]) return;
    if (app->forge.open) {
        if (forge_load_image_path(&app->forge, path)) {
            studio_toast(app, "Image loaded — customize extraction & Living FX!", 2400.0);
        } else {
            studio_toast(app, "Unsupported image (use PNG/JPG/BMP/GIF)", 2400.0);
        }
    } else {
        if (studio_import_backdrop_photo(path, &app->cfg, app->adapt_photo_colors)) {
            studio_invalidate_thumbs(app);
            studio_mark_dirty(app, true);
            app->tab = 2;
            studio_toast(app, "Custom photo applied to desktop", 2400.0);
        } else {
            studio_toast(app, "Unsupported image file (use PNG/JPG/BMP)", 2600.0);
        }
    }
}

/* Open native Windows dialog OR built-in fast dark Linux FilePicker (never freezes or fails silently!) */
static void studio_request_image_pick(StudioApp *app, int target) {
#ifdef _WIN32
    char picked[1024];
    if (studio_pick_image_file(picked, sizeof(picked))) {
        if (target == 2) forge_load_image_path(&app->forge, picked);
        else studio_handle_dropped_file(app, picked);
    }
#else
    fp_open(&app->picker, target);
#endif
}

/* Render ONE vivid ASCII-art character thumbnail using peak-preserving area downsampling */
static void studio_bake_one_thumb(StudioApp *app, int slot) {
    if (slot < 0 || slot >= MAX_TOTAL_THUMBS) return;
    Config tc;
    set_default_config(&tc);
    tc.variant = app->cfg.variant;
    tc.custom_palette = app->cfg.custom_palette;
    memcpy(tc.cp, app->cfg.cp, sizeof(tc.cp));
    tc.bg_r = 7; tc.bg_g = 9; tc.bg_b = 14;
    tc.bg_preset = 0;
    tc.bg_image_enabled = false;
    tc.music_reactive = false;
    tc.idle_life = false;
    tc.brightness = 1.38f;
    tc.contrast = 1.18f;
    tc.zoom = 1.04f;

    if (slot < NUM_CAT_STYLES) {
        tc.cat_style = slot;
        tc.custom_char_id[0] = '\0';
    } else {
        int ci = slot - NUM_CAT_STYLES;
        if (ci >= app->custom_count) return;
        tc.cat_style = -1;
        snprintf(tc.custom_char_id, sizeof(tc.custom_char_id), "%s", app->custom_chars[ci].id);
        tc.custom_char_rev = app->cfg.custom_char_rev + 1;
    }

    double t = 4200.0;
    app->thumb_eng.blink_start = -5000.0;
    app->thumb_eng.next_blink = 999999.0;
    app->thumb_eng.lid = 0.0f;
    app->thumb_eng.yaw = 0.0f;
    app->thumb_eng.pitch = 0.0f;
    app->thumb_eng.target_x = 0.0f;
    app->thumb_eng.target_y = 0.0f;
    app->thumb_eng.vibe_lvl = app->thumb_eng.vibe_bass = app->thumb_eng.vibe_beat = 0.0f;
    app->thumb_eng.last_t = t - 16.0;
    apply_config_to_engine(&app->thumb_eng, &tc, t);
    render_eye_frame(&app->thumb_eng, t);

    /* Crop central 82% of padded eye_buf so Gallery thumbnails stay bold & centered */
    uint32_t *dst = app->thumbs[slot];
    float crop_x0 = (float)EYE_W * 0.09f, crop_w = (float)EYE_W * 0.82f;
    float crop_y0 = (float)EYE_H * 0.09f, crop_h = (float)EYE_H * 0.82f;
    float sx_step = crop_w / (float)THUMB_W;
    float sy_step = crop_h / (float)THUMB_H;
    for (int y = 0; y < THUMB_H; y++) {
        int y0 = (int)(crop_y0 + (float)y * sy_step);
        int y1 = (int)(crop_y0 + (float)(y + 1) * sy_step);
        if (y1 <= y0) y1 = y0 + 1;
        if (y1 > EYE_H) y1 = EYE_H;
        for (int x = 0; x < THUMB_W; x++) {
            int x0 = (int)(crop_x0 + (float)x * sx_step);
            int x1 = (int)(crop_x0 + (float)(x + 1) * sx_step);
            if (x1 <= x0) x1 = x0 + 1;
            if (x1 > EYE_W) x1 = EYE_W;
            uint32_t sr = 0, sg = 0, sb = 0, mr = 0, mg = 0, mb = 0, cnt = 0;
            for (int sy = y0; sy < y1; sy++) {
                const uint32_t *srow = app->thumb_eng.eye_buf + (size_t)sy * EYE_W;
                for (int sx = x0; sx < x1; sx++) {
                    uint32_t p = srow[sx];
                    uint32_t r = (p >> 16) & 255u, g = (p >> 8) & 255u, b = p & 255u;
                    sr += r; sg += g; sb += b; cnt++;
                    if (r > mr) mr = r;
                    if (g > mg) mg = g;
                    if (b > mb) mb = b;
                }
            }
            if (cnt == 0) cnt = 1;
            uint32_t ar = (sr / cnt * 55u + mr * 45u) / 100u;
            uint32_t ag = (sg / cnt * 55u + mg * 45u) / 100u;
            uint32_t ab = (sb / cnt * 55u + mb * 45u) / 100u;
            dst[(size_t)y * THUMB_W + (size_t)x] = (0xFFu << 24) | (ar << 16) | (ag << 8) | ab;
        }
    }
    app->thumbs_valid[slot] = true;
}

static void studio_bake_scene_thumbs(StudioApp *app) {
    Config saved = app->thumb_eng.cfg;
    for (int p = 0; p < 6; p++) {
        Config c;
        set_default_config(&c);
        c.bg_r = app->cfg.bg_r; c.bg_g = app->cfg.bg_g; c.bg_b = app->cfg.bg_b;
        c.bg_preset = p;
        app->thumb_eng.cfg = c;
        if (p == 0) {
            uint32_t px = (0xFFu << 24) | ((uint32_t)c.bg_r << 16) | ((uint32_t)c.bg_g << 8) | c.bg_b;
            for (int i = 0; i < 96 * 52; i++) app->scene_thumbs[p][i] = px;
        } else {
            engine_render_ambient_bg(&app->thumb_eng, 96, 52);
            if (app->thumb_eng.bg_scaled) {
                memcpy(app->scene_thumbs[p], app->thumb_eng.bg_scaled, 96u * 52u * sizeof(uint32_t));
            }
        }
    }
    app->thumb_eng.cfg = saved;
    app->scene_thumbs_ready = true;
}

static void studio_init(StudioApp *app) {
    memset(app, 0, sizeof(*app));
    studio_get_screen_size(&app->screen_w, &app->screen_h);

    char cfg_path[1024];
    size_t clen = 0;
    char *ensure = studio_ensure_config_text(&clen);
    free(ensure);
    studio_get_config_path(cfg_path, sizeof(cfg_path));

    set_default_config(&app->cfg);
    load_config_file(cfg_path, &app->cfg);
    app->cfg.cat_mode = true;

    engine_init(&app->live_eng);
    engine_set_cfg_dir_from_path(&app->live_eng, cfg_path);
    apply_config_to_engine(&app->live_eng, &app->cfg, now_ms());

    engine_init(&app->thumb_eng);
    engine_set_cfg_dir_from_path(&app->thumb_eng, cfg_path);

    engine_init(&app->forge_eng);
    engine_set_cfg_dir_from_path(&app->forge_eng, cfg_path);
    forge_init(&app->forge);

    app->adapt_photo_colors = false;
    app->auto_apply = true;
    app->thumbs_variant = app->cfg.variant;
    app->thumbs_custom_pal = app->cfg.custom_palette;
    studio_refresh_custom_list(app);

    app->wp_pid = studio_get_daemon_pid();
    app->wp_running = (app->wp_pid > 0);
    app->autostart = studio_get_autostart();
    app->last_status_poll_ms = now_ms();

    studio_start_update_check(app);
}

static void studio_free(StudioApp *app) {
    free(app->stage_fb);
    free(app->stage_xmap);
    forge_free(&app->forge);
    engine_free(&app->live_eng);
    engine_free(&app->thumb_eng);
    engine_free(&app->forge_eng);
}

/* ==================== TOP CHROME ==================== */

static void studio_draw_top_bar(UiCtx *u, StudioApp *app) {
    int bar_h = 60;
    ui_fill_rect(u, 0, 0, u->w, bar_h, UCOL_BG_CHROME, 255);
    ui_fill_rect(u, 0, bar_h, u->w, 1, ui_col_line(u), 255);

    /* Minimal crisp flat brand mark matching the new GlimDesk icon */
    ui_round_rect(u, 16, 14, 32, 32, 8.0f, 0x13161Du, 255, ui_col_line_strong(u), 255);
    ui_round_rect(u, 22, 21, 7, 11, 3.5f, UCOL_TEXT, 255, 0, 0);
    ui_round_rect(u, 34, 21, 7, 11, 3.5f, UCOL_TEXT, 255, 0, 0);
    ui_round_rect(u, 27, 36, 10, 3, 1.5f, ui_col_accent(u), 255, 0, 0);
    ui_text(u, UI_FONT_MD, 58, 20, "GlimDesk", UCOL_TEXT, 255);

    char ver[32];
    snprintf(ver, sizeof(ver), "v%s", GLIMDESK_VERSION);
    int gw_t = ui_text_w_ctx(u, UI_FONT_MD, "GlimDesk");
    ui_text(u, UI_FONT_MONO, 66 + gw_t, 24, ver, UCOL_TEXT_DIM, 255);

    const char *tabs[4] = { "Gallery", "Behavior", "Backdrop", "Settings" };
    int tw = (u->ui_size == 2 || u->font_large) ? 496 : 450;
    if (u->w < 1180) tw = 396;
    int tx = (u->w - tw) / 2;
    int min_tx = 72 + gw_t + ui_text_w_ctx(u, UI_FONT_MONO, ver) + 12;
    if (tx < min_tx) tx = min_tx;
    int old_tab = app->tab;
    ui_segmented(u, 100, tx, 10, tw, 40, tabs, 4, &app->tab);
    if (app->tab != old_tab && app->tab == 2 && !app->scene_thumbs_ready) {
        studio_bake_scene_thumbs(app);
    }

    int right_x = u->w - 16;

    /* Single Clean Wallpaper ON/OFF Toggle Pill (dynamically sized for Large / Mono text!) */
    const char *pill_lbl = app->wp_running ? "Wallpaper ON" : "Wallpaper OFF";
    int pill_w = ui_text_w_ctx(u, UI_FONT_SB, pill_lbl) + 46;
    if (pill_w < 160) pill_w = 160;
    int px = right_x - pill_w;
    bool hov = ui_in_rect(u, px, 12, pill_w, 36);
    if (hov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 120; }
    if (u->active_id == 120 && u->released && hov) {
        if (app->wp_running) {
            studio_stop_wallpaper();
            app->wp_running = false;
            app->wp_pid = 0;
            app->user_disabled_wp = true;
            studio_toast(app, "Desktop wallpaper paused", 1800.0);
        } else {
            studio_save_config(&app->cfg);
            long npid = studio_spawn_wallpaper();
            app->wp_pid = npid;
            app->wp_running = (npid > 0);
            app->user_disabled_wp = !app->wp_running;
            studio_toast(app, app->wp_running ? "Desktop wallpaper active" : "Could not start wallpaper", 2000.0);
        }
    }
    if (app->wp_running) {
        ui_round_rect(u, px, 12, pill_w, 36, 9.0f, hov ? 0x13301Eu : UCOL_LIVE_BG, 255, UCOL_LIVE_LINE, 255);
        ui_circle(u, (float)(px + 18), 30.0f, 4.5f, UCOL_LIVE, 255, 0, 0, 0);
        ui_text_center(u, UI_FONT_SB, px + 26, 12, pill_w - 30, 36, "Wallpaper ON", UCOL_LIVE, 255);
    } else {
        ui_round_rect(u, px, 12, pill_w, 36, 9.0f, hov ? UCOL_BG_SURF_ACT : UCOL_BG_SURF, 255, ui_col_line_strong(u), 255);
        ui_circle(u, (float)(px + 18), 30.0f, 4.2f, UCOL_TEXT_DIM, 255, 0, 0, 0);
        ui_text_center(u, UI_FONT_SB, px + 26, 12, pill_w - 30, 36, "Wallpaper OFF", UCOL_TEXT_SUB, 255);
    }
    right_x = px - 8;

    /* Manual Sync button only appears if user explicitly turned off Auto-Apply in Settings */
    if (!app->auto_apply && app->pending_manual_sync) {
        if (ui_btn(u, 118, right_x - 94, 12, 94, 36, "Sync Now", UI_BTN_PRIMARY, false)) {
            studio_commit_to_desktop(app);
            studio_toast(app, "Synced to desktop", 1600.0);
        }
        right_x -= 102;
    }

    if (app->upd_res.ok && app->upd_res.update_available && app->tab != 3 && right_x - 108 > tx + tw + 8) {
        if (ui_btn(u, 115, right_x - 104, 14, 104, 32, "Update Ready", UI_BTN_ACCENT_OUTLINE, true)) {
            app->tab = 3;
            app->upd_popup_dismissed = false;
        }
    }
}

/* ==================== LEFT 1:1 MONITOR PREVIEW STAGE ==================== */

static void studio_draw_stage(UiCtx *u, StudioApp *app, int sx, int sy, int sw, int sh, double t) {
    ui_fill_rect(u, sx, sy, sw, sh, UCOL_BG_APP, 255);

    int top_y = sy + 14;
    int pill_h = u->font_large ? 28 : 26;
    char res_lbl[48];
    snprintf(res_lbl, sizeof(res_lbl), "%d \xc3\x97 %d", app->screen_w, app->screen_h);
    int rw = ui_text_w_ctx(u, UI_FONT_MONO, res_lbl) + 22;
    ui_round_rect(u, sx + 22, top_y, rw, pill_h, 7.0f, UCOL_BG_CHROME, 255, UCOL_LINE, 255);
    ui_text_center(u, UI_FONT_MONO, sx + 22, top_y, rw, pill_h, res_lbl, UCOL_TEXT_SUB, 255);

    int ax = sx + 22 + rw + 8;
    const char *auto_lbl = app->auto_apply ? (app->wp_running ? "Auto-Sync Live" : "Auto-Sync Ready") : "Manual Sync";
    int aw = ui_text_w_ctx(u, UI_FONT_XS, auto_lbl) + 30;
    ui_round_rect(u, ax, top_y, aw, pill_h, 7.0f, UCOL_BG_CHROME, 255, UCOL_LINE_SOFT, 255);
    ui_circle(u, (float)(ax + 12), (float)(top_y + pill_h / 2), 3.2f,
              (app->auto_apply && app->wp_running) ? ui_col_accent(u) : UCOL_TEXT_DIM, 255, 0, 0, 0);
    ui_text(u, UI_FONT_XS, ax + 21, top_y + (pill_h - ui_get_font(u, UI_FONT_XS)->line_h) / 2, auto_lbl, app->wp_running ? UCOL_TEXT_SUB : UCOL_TEXT_DIM, 255);

    if (app->cfg.music_reactive && g_audio_vibe.bpm > 35.0f) {
        char bpm_s[32];
        snprintf(bpm_s, sizeof(bpm_s), "%d BPM", (int)lrintf(g_audio_vibe.bpm));
        int bw = ui_text_w_ctx(u, UI_FONT_MONO, bpm_s) + 32;
        int bx = sx + sw - bw - 22;
        ui_round_rect(u, bx, top_y, bw, pill_h, 7.0f, ui_col_accent_bg(u), 255, ui_col_accent_line(u), 255);
        ui_circle(u, (float)(bx + 12), (float)(top_y + pill_h / 2), 3.3f, ui_col_accent(u), 255, 0, 0, 0);
        ui_text(u, UI_FONT_MONO, bx + 22, top_y + (pill_h - ui_get_font(u, UI_FONT_MONO)->line_h) / 2, bpm_s, ui_col_accent(u), 255);
    }

    /* Compute EXACT 1:1 monitor aspect ratio frame */
    int pad_x = 22, top_area = 52, bot_area = 74;
    int avail_w = sw - pad_x * 2;
    int avail_h = sh - top_area - bot_area;
    if (avail_w < 280) avail_w = 280;
    if (avail_h < 180) avail_h = 180;

    float mon_ar = (float)app->screen_w / (float)(app->screen_h > 0 ? app->screen_h : 1080);
    int fw = avail_w;
    int fh = (int)lrintf((float)fw / mon_ar);
    if (fh > avail_h) { fh = avail_h; fw = (int)lrintf((float)fh * mon_ar); }
    if (fw < 220) fw = 220;
    if (fh < 130) fh = 130;
    int fx = sx + (sw - fw) / 2;
    int fy = sy + top_area + (avail_h - fh) / 2;

    if (app->stage_w != fw || app->stage_h != fh || !app->stage_fb) {
        free(app->stage_fb);
        free(app->stage_xmap);
        app->stage_fb = (uint32_t *)malloc((size_t)fw * (size_t)fh * sizeof(uint32_t));
        app->stage_xmap = (int *)malloc((size_t)fw * sizeof(int));
        app->stage_w = fw;
        app->stage_h = fh;
    }

    bool over_stage = !app->picker.open && ui_in_rect(u, fx, fy, fw, fh);
    if (!app->picker.open) {
        float cnx = clamp01((float)(u->mx - fx) / (float)fw);
        float cny = clamp01((float)(u->my - fy) / (float)fh);
        int click_btn = 0;
        if (over_stage && !app->move_mode && u->pressed) click_btn = 1;
        else if (over_stage && !app->move_mode && u->rmb_pressed) click_btn = 3;
        engine_set_cursor(&app->live_eng, cnx, cny, click_btn, t);
    }
    if (app->stage_fb && app->stage_xmap) {
        render_eye_frame(&app->live_eng, t);
        blit_to_screen(&app->live_eng, app->stage_fb, fw, fh, app->stage_xmap);
        ui_blit_rounded(u, fx, fy, fw, fh, 12.0f, app->stage_fb, fw, fh);
    }

    ui_round_rect(u, fx - 1, fy - 1, fw + 2, fh + 2, 13.0f, 0, 0,
                  app->move_mode ? UCOL_ACCENT : UCOL_LINE_STRONG, app->move_mode ? 210 : 255);

    /* Direct Drag & Scroll Move/Resize Overlay */
    if (app->move_mode && !app->picker.open) {
        float bs_x = (float)fw / (float)EYE_W;
        float bs_y = (float)fh / (float)EYE_H;
        float base_sc = (bs_x < bs_y ? bs_x : bs_y) * 1.05f * app->cfg.zoom;
        float box_w = (float)EYE_W * base_sc * 0.56f;
        float box_h = (float)EYE_H * base_sc * 0.68f;
        float cx = (float)fx + (float)fw * (0.5f + app->cfg.offset_x / 100.0f);
        float cy = (float)fy + (float)fh * (0.5f + app->cfg.offset_y / 100.0f);
        int bx = (int)lrintf(cx - box_w * 0.5f);
        int by = (int)lrintf(cy - box_h * 0.5f);
        int bw = (int)lrintf(box_w);
        int bh = (int)lrintf(box_h);

        bool out_of_bounds = (bx < fx + 4 || by < fy + 4 || bx + bw > fx + fw - 4 || by + bh > fy + fh - 4);
        uint32_t guide_col = out_of_bounds ? UCOL_WARN : UCOL_ACCENT;

        ui_clip_push(u, fx + 1, fy + 1, fw - 2, fh - 2);
        ui_fill_rect(u, fx + fw / 2, fy, 1, fh, UCOL_ACCENT, 55);
        ui_fill_rect(u, fx, fy + fh / 2, fw, 1, UCOL_ACCENT, 55);

        int tb_h = (int)lrintf((float)fh * 0.045f);
        if (tb_h < 18) tb_h = 18;
        ui_fill_rect(u, fx, fy + fh - tb_h, fw, tb_h, UCOL_BG_CHROME, 185);
        ui_fill_rect(u, fx, fy + fh - tb_h, fw, 1, UCOL_LINE_STRONG, 200);
        ui_text_center(u, UI_FONT_MONO, fx, fy + fh - tb_h, fw, tb_h, "TASKBAR AREA (SAFE ZONE)", UCOL_TEXT_DIM, 230);

        ui_round_rect(u, bx, by, bw, bh, 8.0f, 0, 0, guide_col, 230);
        int corners[4][2] = { {bx, by}, {bx + bw, by}, {bx, by + bh}, {bx + bw, by + bh} };
        bool over_corner = false;
        for (int c = 0; c < 4; c++) {
            ui_circle(u, (float)corners[c][0], (float)corners[c][1], 5.5f, guide_col, 255, UCOL_BG_WELL, 255, 1.5f);
            if (hypotf((float)(u->mx - corners[c][0]), (float)(u->my - corners[c][1])) <= 12.0f) over_corner = true;
        }
        ui_clip_pop(u);

        char pos_txt[64];
        if (out_of_bounds) snprintf(pos_txt, sizeof(pos_txt), "Outside frame! \xc2\xb7 %d%%", (int)lrintf(app->cfg.zoom * 100.0f));
        else if (fabsf(app->cfg.offset_x) < 1.2f && fabsf(app->cfg.offset_y) < 1.2f)
            snprintf(pos_txt, sizeof(pos_txt), "Center \xc2\xb7 %d%%", (int)lrintf(app->cfg.zoom * 100.0f));
        else snprintf(pos_txt, sizeof(pos_txt), "%+d%%, %+d%% \xc2\xb7 %d%%",
                      (int)lrintf(app->cfg.offset_x), (int)lrintf(app->cfg.offset_y), (int)lrintf(app->cfg.zoom * 100.0f));
        int plw = ui_text_w_ctx(u, UI_FONT_MONO, pos_txt) + 28;
        int plh = u->font_large ? 28 : 26;
        int plx = fx + (fw - plw) / 2, ply = fy + 12;
        ui_round_rect(u, plx, ply, plw, plh, 13.0f,
                      out_of_bounds ? UCOL_WARN_BG : UCOL_BG_CHROME, 238,
                      out_of_bounds ? UCOL_WARN : ui_col_accent_line(u), 255);
        ui_text_center(u, UI_FONT_MONO, plx, ply, plw, plh, pos_txt, out_of_bounds ? UCOL_WARN : UCOL_TEXT, 255);

        if (over_stage) {
            u->cursor = over_corner ? UI_CURSOR_NWSE : UI_CURSOR_MOVE;
            if (u->double_clicked) {
                app->cfg.offset_x = 0.0f; app->cfg.offset_y = 0.0f; app->cfg.zoom = 1.0f;
                studio_mark_dirty(app, true);
                studio_toast(app, "Centered at 100%", 1500.0);
            } else if (u->pressed) {
                app->stage_drag = over_corner ? 2 : 1;
                app->drag_start_mx = u->mx; app->drag_start_my = u->my;
                app->drag_orig_ox = app->cfg.offset_x; app->drag_orig_oy = app->cfg.offset_y;
                app->drag_orig_zoom = app->cfg.zoom;
                u->active_id = 190;
            }
            if (u->wheel != 0) {
                app->cfg.zoom = clampf(app->cfg.zoom + (float)u->wheel * 0.08f, 0.25f, 2.5f);
                studio_mark_dirty(app, false);
            }
        }
        if (app->stage_drag > 0) {
            if (u->down) {
                if (app->stage_drag == 1) {
                    u->cursor = UI_CURSOR_MOVE;
                    float nx = clampf(app->drag_orig_ox + (float)(u->mx - app->drag_start_mx) / (float)fw * 100.0f, -50.0f, 50.0f);
                    float ny = clampf(app->drag_orig_oy + (float)(u->my - app->drag_start_my) / (float)fh * 100.0f, -50.0f, 50.0f);
                    if (fabsf(nx) < 2.0f) nx = 0.0f;
                    if (fabsf(ny) < 2.0f) ny = 0.0f;
                    app->cfg.offset_x = nx; app->cfg.offset_y = ny;
                    studio_mark_dirty(app, false);
                } else {
                    u->cursor = UI_CURSOR_NWSE;
                    float d0 = hypotf((float)app->drag_start_mx - cx, (float)app->drag_start_my - cy);
                    float d1 = hypotf((float)u->mx - cx, (float)u->my - cy);
                    if (d0 > 8.0f) {
                        app->cfg.zoom = clampf(app->drag_orig_zoom * (d1 / d0), 0.25f, 2.5f);
                        studio_mark_dirty(app, false);
                    }
                }
            } else {
                app->stage_drag = 0;
                studio_mark_dirty(app, true);
            }
        }
    }

    /* Floating Update Ready Pop-up (bottom-right of stage) */
    if (!app->picker.open && app->upd_res.ok && app->upd_res.update_available && !app->upd_popup_dismissed) {
        int uw = 326, uh = 170;
        int ux = fx + fw - uw - 14, uy = fy + fh - uh - 14;
        ui_round_rect(u, ux, uy, uw, uh, 12.0f, UCOL_BG_PANEL, 246, UCOL_ACCENT_LINE, 255);

        char badge[80];
        snprintf(badge, sizeof(badge), "NEW v%s", app->upd_res.latest_version);
        int bw = ui_text_w_ctx(u, UI_FONT_MONO, badge) + 28;
        ui_round_rect(u, ux + 14, uy + 14, bw, 22, 11.0f, UCOL_ACCENT_BG, 255, UCOL_ACCENT_LINE, 255);
        ui_circle(u, (float)(ux + 23), (float)(uy + 25), 3.2f, UCOL_ACCENT, 255, 0, 0, 0);
        ui_text(u, UI_FONT_MONO, ux + 31, uy + 19, badge, UCOL_ACCENT, 255);

        if (ui_btn(u, 195, ux + uw - 34, uy + 10, 24, 24, NULL, UI_BTN_GHOST, false)) app->upd_popup_dismissed = true;
        ui_draw_icon(u, UI_ICON_CLOSE, (float)(ux + uw - 22), (float)(uy + 22), 11.0f, UCOL_TEXT_DIM, 255);

        ui_text(u, UI_FONT_MD, ux + 14, uy + 44, "Update ready to install", UCOL_TEXT, 255);
        const char *notes = app->upd_res.notes[0] ? app->upd_res.notes : "Bug fixes, performance upgrades & polish.";
        char line1[96] = {0}, line2[96] = {0};
        const char *nl = strchr(notes, '\n');
        if (nl) {
            size_t n1 = (size_t)(nl - notes); if (n1 > 90) n1 = 90;
            memcpy(line1, notes, n1); line1[n1] = '\0';
            while (*nl == '\n' || *nl == ' ') nl++;
            const char *nl2 = strchr(nl, '\n');
            size_t n2 = nl2 ? (size_t)(nl2 - nl) : strlen(nl); if (n2 > 90) n2 = 90;
            memcpy(line2, nl, n2); line2[n2] = '\0';
        } else snprintf(line1, sizeof(line1), "%.90s", notes);
        ui_text_ellip(u, UI_FONT_XS, ux + 14, uy + 70, uw - 28, line1, UCOL_TEXT_SUB, 255);
        if (line2[0]) ui_text_ellip(u, UI_FONT_XS, ux + 14, uy + 88, uw - 28, line2, UCOL_TEXT_SUB, 255);

        const char *ubtn = (app->upd_installing == 1) ? "Downloading..." :
                           (app->upd_installing == 2) ? "Restarting..." : "Update & Restart";
        if (ui_btn(u, 196, ux + 14, uy + uh - 46, 184, 32, ubtn, UI_BTN_PRIMARY, false)) studio_begin_update_install(app);
        if (ui_btn(u, 197, ux + 206, uy + uh - 46, 106, 32, "Later", UI_BTN_SECONDARY, false)) app->upd_popup_dismissed = true;
    }

    /* Bottom Floating Dock (strictly tailored to active character's supported actions & Large font!) */
    CharAnimCaps dock_caps = studio_get_char_caps(app);
    const char *d1_lbl = dock_caps.can_happy ? dock_caps.happy_trig : "Bounce";
    const char *d1_cmd = dock_caps.can_happy ? "purr" : "bounce";
    const char *d3_lbl = dock_caps.can_wink ? "Wink" : (dock_caps.can_blink ? "Blink" : "Ripple");
    const char *d3_cmd = dock_caps.can_wink ? "wink" : (dock_caps.can_blink ? "blink" : "ripple");
    const char *mv_lbl = app->move_mode ? "Done Moving (M)" : "Move & Size (M)";

    int w1 = ui_text_w_ctx(u, UI_FONT_SM, d1_lbl) + 28; if (w1 < 78) w1 = 78;
    int w2 = ui_text_w_ctx(u, UI_FONT_SM, "Beat") + 28; if (w2 < 72) w2 = 72;
    int w3 = ui_text_w_ctx(u, UI_FONT_SM, d3_lbl) + 28; if (w3 < 76) w3 = 76;
    int w4 = ui_text_w_ctx(u, UI_FONT_SB, mv_lbl) + 28; if (w4 < 152) w4 = 152;
    int dock_w = 6 + w1 + 4 + w2 + 4 + w3 + 16 + w4 + 6;
    int dock_h = u->font_large ? 46 : 44;
    int dx = sx + (sw - dock_w) / 2;
    int dy = sy + sh - dock_h - 14;
    ui_round_rect(u, dx, dy, dock_w, dock_h, 12.0f, UCOL_BG_CHROME, 255, ui_col_line(u), 255);

    int bx_d = dx + 6, bh_d = dock_h - 12;
    if (ui_btn(u, 200, bx_d, dy + 6, w1, bh_d, d1_lbl, UI_BTN_GHOST, false)) {
        trigger_action(&app->live_eng, d1_cmd, t);
        if (app->wp_running) studio_send_trigger(d1_cmd);
    }
    bx_d += w1 + 4;
    if (ui_btn(u, 201, bx_d, dy + 6, w2, bh_d, "Beat", UI_BTN_GHOST, false)) {
        trigger_action(&app->live_eng, "beat", t);
        if (app->wp_running) studio_send_trigger("beat");
    }
    bx_d += w2 + 4;
    if (ui_btn(u, 202, bx_d, dy + 6, w3, bh_d, d3_lbl, UI_BTN_GHOST, false)) {
        trigger_action(&app->live_eng, d3_cmd, t);
        if (app->wp_running) studio_send_trigger(d3_cmd);
    }
    bx_d += w3 + 7;
    ui_fill_rect(u, bx_d, dy + 12, 1, dock_h - 24, UCOL_LINE, 255);
    bx_d += 9;
    if (ui_btn(u, 203, bx_d, dy + 6, w4, bh_d, mv_lbl,
               UI_BTN_ACCENT_OUTLINE, app->move_mode)) {
        app->move_mode = !app->move_mode;
    }

    if (app->toast_msg[0] && t < app->toast_until_ms) {
        int tsw = ui_text_w_ctx(u, UI_FONT_SB, app->toast_msg) + 32;
        if (tsw > sw - 32) tsw = sw - 32;
        int tsh = u->font_large ? 34 : 30;
        int tsx = sx + (sw - tsw) / 2;
        int tsy = dy - tsh - 10;
        ui_round_rect(u, tsx, tsy, tsw, tsh, (float)tsh * 0.5f, UCOL_BG_SURF_HI, 245, ui_col_accent_line(u), 255);
        ui_text_center(u, UI_FONT_SB, tsx, tsy, tsw, tsh, app->toast_msg, UCOL_TEXT, 255);
    }
}

/* ==================== TAB 0: GALLERY (VISUAL ASCII LOOKS + CRISP EDIT!) ==================== */

static int studio_draw_tab_characters(UiCtx *u, StudioApp *app, int x, int y, int w, double t) {
    int cy = y;
    int btn_h = (u->ui_size == 0) ? 36 : ((u->ui_size == 2) ? 46 : 40);
    int bar_h_seg = (u->ui_size == 0) ? 34 : ((u->ui_size == 2) ? 44 : 40);

    ui_text(u, UI_FONT_LG, x, cy, "Gallery", UCOL_TEXT, 255);
    cy += ui_get_font(u, UI_FONT_LG)->line_h + 4;
    ui_text_ellip(u, UI_FONT_SM, x, cy, w, "45 companions across 3 collections \xe2\x80\x94 auto-sync live.", UCOL_TEXT_SUB, 255);
    cy += ui_get_font(u, UI_FONT_SM)->line_h + 10;

    /* Big, spacious full-width action row */
    int abw = (w - 10) / 2;
    if (ui_btn(u, 300, x, cy, abw, btn_h, "+ New", UI_BTN_PRIMARY, false)) {
        app->forge.edit_id[0] = '\0';
        app->forge.opened_builtin_style = -1;
        memset(app->forge.paint_cells, 0, sizeof(app->forge.paint_cells));
        app->forge.undo_count = 0;
        app->forge.redo_count = 0;
        app->forge.mode = 0;
        app->forge.build_tab = 0;
        app->forge.left_scroll = 0.0f;
        app->forge.right_scroll = 0.0f;
        app->forge.open = true;
        app->forge.dirty = true;
    }
    if (ui_btn(u, 301, x + abw + 10, cy, abw, btn_h, "Edit Selected", UI_BTN_SECONDARY, false)) {
        if (app->cfg.cat_style < 0 && app->cfg.custom_char_id[0]) {
            if (!forge_open_existing_vgch(&app->forge, app->cfg.custom_char_id)) {
                forge_open_builtin_style(&app->forge, 0, app->cfg.variant);
            }
        } else {
            forge_open_builtin_style(&app->forge, app->cfg.cat_style, app->cfg.variant);
        }
    }
    cy += btn_h + 12;

    /* BIGGER, CLEARER, MORE ACCESSIBLE COLLECTION BAR (5 spacious tabs) */
    const char *flts[5] = { "All", "Creatures", "Mecha", "Cosmic", "Custom" };
    if (ui_segmented(u, 310, x, cy, w, bar_h_seg, flts, 5, &app->char_filter)) {
        app->scroll_y[0] = 0.0f;
    }
    cy += bar_h_seg + 12;

    /* Character Color Swatch Rail (applies strictly to the character, never the backdrop) */
    ui_text(u, UI_FONT_XS, x, cy, "CHARACTER COLOR", UCOL_TEXT_DIM, 255);
    cy += ui_get_font(u, UI_FONT_XS)->line_h + 4;
    int pal_h = (u->ui_size == 2) ? 50 : 46;
    ui_round_rect(u, x, cy, w, pal_h, 11.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    for (int i = 0; i < NUM_EYES; i++) {
        int vi = STUDIO_THEME_ORDER[i];
        float sx = (float)x + 20.0f + (float)i * ((float)(w - 40) / (float)(NUM_EYES - 1));
        float sy = (float)cy + (float)pal_h * 0.5f;
        bool sel = (!app->cfg.custom_palette && app->cfg.variant == vi);
        bool hov = hypotf((float)u->mx - sx, (float)u->my - sy) <= 13.0f;
        if (hov) {
            u->cursor = UI_CURSOR_HAND;
            if (u->pressed) u->active_id = 530 + i;
            if (u->active_id == 530 + i && u->released) {
                app->cfg.variant = vi;
                app->cfg.custom_palette = false;
                studio_mark_dirty(app, true);
            }
        }
        ui_circle(u, sx, sy, sel ? 11.5f : (hov ? 10.5f : 9.2f), STUDIO_THEME_SWATCH[vi], 255,
                  UCOL_TEXT, sel ? 255 : 0, 2.2f);
    }
    cy += pal_h + 14;

    if (app->thumbs_variant != app->cfg.variant || app->thumbs_custom_pal != app->cfg.custom_palette) {
        app->thumbs_variant = app->cfg.variant;
        app->thumbs_custom_pal = app->cfg.custom_palette;
        studio_invalidate_thumbs(app);
    }
    int baked_this_frame = 0;

    /* Three 15-character collections: Creatures (0..14), Mecha (15..29), Cosmic (30..44) + Custom */
    typedef struct { const char *title; const char *sub; int start; int count; int filt_idx; } GalleryGroup;
    GalleryGroup groups[4] = {
        { "CREATURES", "Cats & Wild Beasts",      0,  15, 1 },
        { "MECHA",     "Robots, Drones & Tech",   15, 15, 2 },
        { "COSMIC",    "Celestial & Arcane",      30, 15, 3 },
        { "CUSTOM",    "Your Creations",          NUM_CAT_STYLES, app->custom_count, 4 }
    };

    if (app->char_filter == 4 && app->custom_count == 0) {
        ui_round_rect(u, x, cy, w, 132, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        ui_text_center(u, UI_FONT_MD, x, cy + 20, w, 24, "No custom characters yet", UCOL_TEXT, 255);
        ui_text_center(u, UI_FONT_SM, x, cy + 48, w, 20, "Build, turn any image alive, or paint.", UCOL_TEXT_SUB, 255);
        if (ui_btn(u, 319, x + (w - 170) / 2, cy + 80, 170, 38, "+ Open Forge", UI_BTN_PRIMARY, false)) {
            app->forge.edit_id[0] = '\0'; app->forge.open = true; app->forge.dirty = true;
        }
        cy += 146;
    } else {
        int gap = 10;
        int cw = (w - gap) / 2;
        int ch = (int)lrintf((float)cw * (float)THUMB_H / (float)THUMB_W);
        uint32_t acc = ui_col_accent(u);

        for (int g = 0; g < 4; g++) {
            if (app->char_filter != 0 && app->char_filter != groups[g].filt_idx) continue;
            if (groups[g].count <= 0) continue;

            /* BIG, CLEAR, UNMISTAKABLE SECTION CUT BAR between every collection! */
            int hdr_h = (u->ui_size == 2) ? 40 : 34;
            ui_round_rect(u, x, cy, w, hdr_h, 9.0f, UCOL_BG_SURF, 255, ui_col_line_strong(u), 255);
            ui_round_rect(u, x + 5, cy + 6, 4, hdr_h - 12, 2.0f, acc, 255, 0, 0);
            ui_text(u, UI_FONT_SB, x + 16, cy + (hdr_h - ui_get_font(u, UI_FONT_SB)->line_h) / 2, groups[g].title, UCOL_TEXT, 255);
            int tw_t = ui_text_w_ctx(u, UI_FONT_SB, groups[g].title);
            ui_text_ellip(u, UI_FONT_XS, x + 26 + tw_t, cy + (hdr_h - ui_get_font(u, UI_FONT_XS)->line_h) / 2,
                          w - tw_t - 78, groups[g].sub, UCOL_TEXT_SUB, 255);
            char cnt_s[16];
            snprintf(cnt_s, sizeof(cnt_s), "%d", groups[g].count);
            ui_round_rect(u, x + w - 42, cy + 5, 34, hdr_h - 10, 6.0f, ui_col_accent_bg(u), 255, ui_col_accent_line(u), 255);
            ui_text_center(u, UI_FONT_MONO, x + w - 42, cy + 5, 34, hdr_h - 10, cnt_s, acc, 255);
            cy += hdr_h + 10;

            for (int k = 0; k < groups[g].count; k++) {
                int slot = groups[g].start + k;
                int col = k % 2, row = k / 2;
                int tx = x + col * (cw + gap);
                int ty = cy + row * (ch + gap);

                bool visible = (ty + ch >= u->clip.y0 - 40 && ty <= u->clip.y1 + 80);
                if (!app->thumbs_valid[slot] && visible && baked_this_frame < 3) {
                    studio_bake_one_thumb(app, slot);
                    baked_this_frame++;
                }

                bool is_custom = (slot >= NUM_CAT_STYLES);
                bool selected = is_custom
                    ? (app->cfg.cat_style < 0 && strcmp(app->cfg.custom_char_id, app->custom_chars[slot - NUM_CAT_STYLES].id) == 0)
                    : (app->cfg.cat_style == slot);

                bool hov = visible && ui_in_rect(u, tx, ty, cw, ch);
                bool edit_hov = is_custom && hov && ui_in_rect(u, tx + 6, ty + 6, 48, 24);
                bool del_hov  = is_custom && hov && ui_in_rect(u, tx + cw - 30, ty + 6, 24, 24);
                int card_id = 400 + slot;

                if (hov && !del_hov && !edit_hov) {
                    u->cursor = UI_CURSOR_HAND;
                    if (u->pressed) u->active_id = card_id;
                }
                if (u->active_id == card_id && u->released && hov && !del_hov && !edit_hov) {
                    if (is_custom) {
                        app->cfg.cat_style = -1;
                        snprintf(app->cfg.custom_char_id, sizeof(app->cfg.custom_char_id), "%s", app->custom_chars[slot - NUM_CAT_STYLES].id);
                        apply_config_to_engine(&app->live_eng, &app->cfg, t);
                        engine_sync_custom_char(&app->live_eng);
                    } else {
                        app->cfg.cat_style = slot;
                        app->cfg.custom_char_id[0] = '\0';
                    }
                    studio_sanitize_char_anim(app);
                    studio_mark_dirty(app, true);
                }

                if (!visible) continue;

                ui_round_rect(u, tx, ty, cw, ch, 11.0f, 0x07090Eu, 255,
                              selected ? acc : (hov ? ui_col_line_strong(u) : ui_col_line(u)), 255);
                if (app->thumbs_valid[slot]) {
                    ui_blit_rounded(u, tx + 2, ty + 2, cw - 4, ch - 4, 9.0f, app->thumbs[slot], THUMB_W, THUMB_H);
                }
                if (selected) {
                    ui_round_rect(u, tx, ty, cw, ch, 11.0f, 0, 0, acc, 255);
                    ui_round_rect(u, tx + 1, ty + 1, cw - 2, ch - 2, 10.0f, 0, 0, acc, 150);
                    if (!hov || !is_custom) {
                        ui_circle(u, (float)(tx + cw - 12), (float)(ty + 12), 4.5f, acc, 255, UCOL_BG_WELL, 255, 1.5f);
                    }
                }

                if (is_custom && hov) {
                    ui_round_rect(u, tx + 6, ty + 6, 48, 24, 6.0f, edit_hov ? ui_col_accent_bg(u) : UCOL_BG_CHROME, 240,
                                  edit_hov ? acc : ui_col_line_strong(u), 255);
                    ui_text_center(u, UI_FONT_XS, tx + 6, ty + 6, 48, 24, "Edit", edit_hov ? acc : UCOL_TEXT, 255);
                    if (edit_hov) {
                        u->cursor = UI_CURSOR_HAND;
                        if (u->pressed) u->active_id = 1400 + slot;
                        if (u->active_id == 1400 + slot && u->released) {
                            forge_open_existing_vgch(&app->forge, app->custom_chars[slot - NUM_CAT_STYLES].id);
                            break;
                        }
                    }

                    ui_round_rect(u, tx + cw - 30, ty + 6, 24, 24, 6.0f, del_hov ? UCOL_DANGER_BG : UCOL_BG_CHROME, 240,
                                  del_hov ? UCOL_DANGER : ui_col_line_strong(u), 255);
                    ui_draw_icon(u, UI_ICON_CLOSE, (float)(tx + cw - 18), (float)(ty + 18), 10.0f,
                                 del_hov ? UCOL_DANGER : UCOL_TEXT_SUB, 255);
                    if (del_hov) {
                        u->cursor = UI_CURSOR_HAND;
                        if (u->pressed) u->active_id = 1700 + slot;
                        if (u->active_id == 1700 + slot && u->released) {
                            const char *del_id = app->custom_chars[slot - NUM_CAT_STYLES].id;
                            char dp[1150];
                            studio_get_char_data_path(del_id, dp, sizeof(dp));
                            ve_unlink(dp);
                            studio_remove_char_index(del_id);
                            if (app->cfg.cat_style < 0 && strcmp(app->cfg.custom_char_id, del_id) == 0) {
                                app->cfg.cat_style = 0; app->cfg.custom_char_id[0] = '\0';
                                studio_mark_dirty(app, true);
                            }
                            studio_refresh_custom_list(app);
                            studio_toast(app, "Custom character deleted", 1800.0);
                            break;
                        }
                    }
                }
            }
            int rows = (groups[g].count + 1) / 2;
            cy += rows * (ch + gap) + 18;
        }
    }

    /* Collapsible Look & Effects Drawer */
    bool dhov = ui_in_rect(u, x, cy, w, 38);
    if (dhov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 560; }
    if (u->active_id == 560 && u->released && dhov) app->look_open = !app->look_open;
    ui_round_rect(u, x, cy, w, 38, 10.0f, dhov ? UCOL_BG_SURF_HI : UCOL_BG_SURF, 255, UCOL_LINE, 255);
    ui_text(u, UI_FONT_SB, x + 14, cy + 11, "Look & Effects", UCOL_TEXT, 255);
    ui_draw_icon(u, app->look_open ? UI_ICON_CHEVRON_DOWN : UI_ICON_CHEVRON_RIGHT,
                 (float)(x + w - 20), (float)(cy + 19), 11.0f, UCOL_TEXT_SUB, 255);
    cy += 46;

    if (app->look_open) {
        int lg_g = u->font_large ? 1 : 0;
        int lrow_h = lg_g ? 54 : 46;
        int lbtn_h = lg_g ? 34 : 28;
        int look_h = 14 + lrow_h * 4 + 8 + lbtn_h + 14;
        ui_round_rect(u, x, cy, w, look_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int ix = x + 14, iw = w - 28, iy = cy + 14;
        int sl_off = lg_g ? 22 : 18;
        char vb[24];

        ui_text_ellip(u, UI_FONT_XS, ix, iy, iw - 60, "Brightness", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(app->cfg.brightness * 100.0f));
        ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, vb), iy, vb, UCOL_TEXT, 255);
        if (ui_slider(u, 570, ix, iy + sl_off, iw, &app->cfg.brightness, 0.4f, 1.8f)) studio_mark_dirty(app, false);
        iy += lrow_h;

        ui_text_ellip(u, UI_FONT_XS, ix, iy, iw - 60, "Contrast", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(app->cfg.contrast * 100.0f));
        ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, vb), iy, vb, UCOL_TEXT, 255);
        if (ui_slider(u, 571, ix, iy + sl_off, iw, &app->cfg.contrast, 0.5f, 2.0f)) studio_mark_dirty(app, false);
        iy += lrow_h;

        ui_text_ellip(u, UI_FONT_XS, ix, iy, iw - 60, "Opacity", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(app->cfg.opacity * 100.0f));
        ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, vb), iy, vb, UCOL_TEXT, 255);
        if (ui_slider(u, 572, ix, iy + sl_off, iw, &app->cfg.opacity, 0.2f, 1.0f)) studio_mark_dirty(app, false);
        iy += lrow_h;

        ui_text_ellip(u, UI_FONT_XS, ix, iy, iw - 60, "Hue Shift", UCOL_TEXT_SUB, 255);
        snprintf(vb, sizeof(vb), "%+d\xc2\xb0", (int)lrintf(app->cfg.hue_rotate));
        ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, vb), iy, vb, UCOL_TEXT, 255);
        if (ui_slider(u, 573, ix, iy + sl_off, iw, &app->cfg.hue_rotate, -180.0f, 180.0f)) studio_mark_dirty(app, false);
        iy += lrow_h + 6;

        CharAnimCaps lcaps = studio_get_char_caps(app);
        int chip_n = 1 + (lcaps.has_halo ? 1 : 0) + (lcaps.has_night_glow ? 1 : 0);
        int bw = (iw - (chip_n - 1) * 6) / chip_n;
        int cx_c = ix;
        if (ui_btn(u, 580, cx_c, iy, bw, lbtn_h, "Sparkles", UI_BTN_ACCENT_OUTLINE, app->cfg.sparkles)) { app->cfg.sparkles = !app->cfg.sparkles; studio_mark_dirty(app, true); }
        cx_c += bw + 6;
        if (lcaps.has_halo) {
            if (ui_btn(u, 581, cx_c, iy, bw, lbtn_h, "Halo", UI_BTN_ACCENT_OUTLINE, app->cfg.halo)) { app->cfg.halo = !app->cfg.halo; studio_mark_dirty(app, true); }
            cx_c += bw + 6;
        }
        if (lcaps.has_night_glow) {
            if (ui_btn(u, 582, cx_c, iy, bw, lbtn_h, "Night", UI_BTN_ACCENT_OUTLINE, app->cfg.night)) { app->cfg.night = !app->cfg.night; studio_mark_dirty(app, true); }
        }
        cy += look_h + 12;
    }

    (void)t;
    return cy - y + 16;
}

/* ==================== TAB 1: BEHAVIOR (SPLIT: MUSIC | ANIMATIONS) ==================== */

static int studio_draw_tab_music(UiCtx *u, StudioApp *app, int x, int y, int w, double t) {
    int cy = y;
    int lg = u->font_large ? 1 : 0;
    int lh_lg = ui_get_font(u, UI_FONT_LG)->line_h;
    int lh_sb = ui_get_font(u, UI_FONT_SB)->line_h;
    int lh_sm = ui_get_font(u, UI_FONT_SM)->line_h;
    int lh_xs = ui_get_font(u, UI_FONT_XS)->line_h;

    ui_text(u, UI_FONT_LG, x, cy, "Behavior", UCOL_TEXT, 255);
    cy += lh_lg + 4;
    ui_text_ellip(u, UI_FONT_XS, x, cy, w, "Music reactivity, standing animations & living habits.", UCOL_TEXT_SUB, 255);
    cy += lh_xs + 12;

    /* Clean 2-Section Switcher: Music | Animations */
    int sub_h = lg ? 40 : 34;
    const char *bsecs[2] = { "Music", "Animations" };
    if (ui_segmented(u, 595, x, cy, w, sub_h, bsecs, 2, &app->behavior_sub)) {
        app->scroll_y[1] = 0.0f;
    }
    cy += sub_h + 12;

    int ix = x + 14, iw = w - 28;
    char ib[24];

    if (app->behavior_sub == 0) {
        /* ==================== SECTION 1: MUSIC REACTIVITY ==================== */
        int mcard_h = lg ? 204 : 182;
        ui_round_rect(u, x, cy, w, mcard_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int mstate = g_audio_vibe.active ? g_audio_vibe.music_state : 0;
        bool live_audio = (mstate == 2 && g_audio_vibe.level > 0.015f);
        int tb_w = ui_text_w_ctx(u, UI_FONT_SB, "Test Beat") + 24;
        if (tb_w < 84) tb_w = 84;
        uint32_t dot_col = live_audio ? ui_col_accent(u) : ((mstate == 1) ? UCOL_WARN : UCOL_TEXT_DIM);
        const char *st_lbl = live_audio ? "Music locked \xc2\xb7 Vibing live"
                           : ((mstate == 1) ? "Non-music audio ignored" : "Waiting for music \xc2\xb7 Passive");
        ui_circle(u, (float)(ix + 5), (float)(cy + 14 + lh_sb / 2), 4.0f, dot_col, 255, 0, 0, 0);
        ui_text_ellip(u, UI_FONT_SB, ix + 16, cy + 14, iw - tb_w - 22, st_lbl, UCOL_TEXT, 255);

        if (ui_btn(u, 600, x + w - tb_w - 14, cy + 10, tb_w, lg ? 30 : 26, "Test Beat", UI_BTN_SECONDARY, false)) {
            trigger_action(&app->live_eng, "beat", t);
            if (app->wp_running) studio_send_trigger("beat");
        }

        int trk_y = cy + (lg ? 48 : 44), trk_h = lg ? 32 : 28;
        ui_round_rect(u, ix, trk_y, iw, trk_h, 7.0f, UCOL_BG_WELL, 255, UCOL_LINE_SOFT, 255);
        ui_fill_rect(u, ix + 10, trk_y + trk_h / 2 - 2, 2, 7, live_audio ? ui_col_accent(u) : UCOL_TEXT_DIM, 255);
        ui_fill_rect(u, ix + 14, trk_y + trk_h / 2 - 6, 2, 11, live_audio ? ui_col_accent(u) : UCOL_TEXT_DIM, 255);
        ui_fill_rect(u, ix + 18, trk_y + trk_h / 2 - 4, 2, 9, live_audio ? ui_col_accent(u) : UCOL_TEXT_DIM, 255);

        const char *trk = g_audio_vibe.track[0] ? g_audio_vibe.track
                        : (live_audio ? "Passive music lock \xc2\xb7 System audio"
                        : ((mstate == 1) ? "Filtering voice, hum & UI sounds..."
                                         : "Play music anywhere (ignores voice & alerts)"));
        ui_text_ellip(u, UI_FONT_XS, ix + 28, trk_y + (trk_h - lh_xs) / 2, iw - 140, trk,
                      (g_audio_vibe.track[0] || live_audio) ? UCOL_TEXT : UCOL_TEXT_DIM, 255);

        char mood_s[24];
        snprintf(mood_s, sizeof(mood_s), "%s", audio_mood_name(g_audio_vibe.mood));
        for (int k = 0; mood_s[k]; k++) mood_s[k] = (char)toupper((unsigned char)mood_s[k]);
        ui_round_rect(u, ix + iw - 104, trk_y + 4, 56, trk_h - 8, 5.0f, ui_col_accent_bg(u), 255, 0, 0);
        ui_text_center(u, UI_FONT_MONO, ix + iw - 104, trk_y + 4, 56, trk_h - 8, mood_s, ui_col_accent(u), 255);

        char bpm_s[20];
        if (g_audio_vibe.bpm > 35.0f) snprintf(bpm_s, sizeof(bpm_s), "%d", (int)lrintf(g_audio_vibe.bpm));
        else snprintf(bpm_s, sizeof(bpm_s), "--");
        ui_round_rect(u, ix + iw - 44, trk_y + 4, 40, trk_h - 8, 5.0f, UCOL_BG_SURF_HI, 255, 0, 0);
        ui_text_center(u, UI_FONT_MONO, ix + iw - 44, trk_y + 4, 40, trk_h - 8, bpm_s, UCOL_TEXT_SUB, 255);

        int eq_y = trk_y + trk_h + 8, eq_h = 44;
        ui_round_rect(u, ix, eq_y, iw, eq_h, 8.0f, UCOL_BG_WELL, 255, UCOL_LINE_SOFT, 255);
        /* Show live passive audio bars: vibrant accent/cyan when Music Locked, muted slate while filtering non-music */
        float b_val = clamp01((live_audio ? g_audio_vibe.bass   : g_audio_vibe.raw_bass   * 0.55f) * app->cfg.music_sensitivity);
        float m_val = clamp01((live_audio ? g_audio_vibe.mid    : g_audio_vibe.raw_mid    * 0.55f) * app->cfg.music_sensitivity);
        float t_val = clamp01((live_audio ? g_audio_vibe.treble : g_audio_vibe.raw_treble * 0.55f) * app->cfg.music_sensitivity);
        float bt_val = live_audio ? clamp01(g_audio_vibe.beat) : 0.0f;

        for (int i = 0; i < 24; i++) {
            float u_pos = (float)i / 23.0f;
            float target = (u_pos < 0.35f) ? b_val : (u_pos < 0.72f ? m_val : t_val);
            float wave = 0.65f + 0.35f * sinf((float)(t * 0.011) + (float)i * 0.72f);
            target = clamp01(target * wave + bt_val * (u_pos < 0.4f ? 0.35f : 0.15f));
            app->eq_bars[i] += (target - app->eq_bars[i]) * 0.32f;
            int bh = 4 + (int)(app->eq_bars[i] * (float)(eq_h - 12));
            int bx = ix + 10 + i * ((iw - 20) / 24);
            int by = eq_y + (eq_h - bh) / 2;
            uint32_t col = live_audio ? ((i < 8) ? ui_col_accent(u) : (i < 17 ? 0x5CE676u : UCOL_CYAN))
                                      : UCOL_TEXT_DIM;
            if (app->eq_bars[i] < 0.06f) col = UCOL_BG_SURF_ACT;
            ui_round_rect(u, bx, by, 5, bh, 2.5f, col, 255, 0, 0);
        }

        const char *tl[4] = { "BASS", "MID", "TREBLE", "BEAT" };
        float tv[4] = {
            live_audio ? g_audio_vibe.bass   : g_audio_vibe.raw_bass,
            live_audio ? g_audio_vibe.mid    : g_audio_vibe.raw_mid,
            live_audio ? g_audio_vibe.treble : g_audio_vibe.raw_treble,
            live_audio ? g_audio_vibe.beat   : 0.0f
        };
        int tw = (iw - 18) / 4;
        int tile_y = eq_y + eq_h + 8, tile_h = lg ? 44 : 38;
        for (int i = 0; i < 4; i++) {
            int tx = ix + i * (tw + 6);
            ui_round_rect(u, tx, tile_y, tw, tile_h, 7.0f, UCOL_BG_WELL, 255, UCOL_LINE_SOFT, 255);
            ui_text_ellip(u, UI_FONT_XS, tx + 8, tile_y + 4, tw - 12, tl[i], UCOL_TEXT_DIM, 255);
            char pv[16]; snprintf(pv, sizeof(pv), "%d%%", (int)lrintf(clamp01(tv[i]) * 100.0f));
            ui_text_ellip(u, UI_FONT_MONO, tx + 8, tile_y + lh_xs + 6, tw - 12, pv, (i == 3 && tv[3] > 0.35f) ? ui_col_accent(u) : UCOL_TEXT, 255);
        }
        cy += mcard_h + 14;

        /* Audio Controls Card */
        int arow_h = lg ? 36 : 30;
        int acard_h = 14 + lh_sb + 4 + lh_xs + 14 + lh_xs + 34 + 12 + arow_h * 3 + 8;
        ui_round_rect(u, x, cy, w, acard_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int ay = cy + 14;
        ui_text_ellip(u, UI_FONT_SB, ix, ay, iw - 56, "React to System Audio", UCOL_TEXT, 255);
        ui_text_ellip(u, UI_FONT_XS, ix, ay + lh_sb + 3, iw - 56, "3-band bass, melody & BPM sync", UCOL_TEXT_DIM, 255);
        if (ui_toggle(u, 610, x + w - 58, ay + 4, &app->cfg.music_reactive)) studio_mark_dirty(app, true);
        ay += lh_sb + lh_xs + 16;

        ui_text_ellip(u, UI_FONT_XS, ix, ay, iw - 64, "Beat Intensity", UCOL_TEXT_SUB, 255);
        snprintf(ib, sizeof(ib), "%.2fx", (double)app->cfg.music_sensitivity);
        ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, ib), ay, ib, UCOL_TEXT, 255);
        if (ui_slider(u, 611, ix, ay + lh_xs + 4, iw, &app->cfg.music_sensitivity, 0.2f, 2.5f)) studio_mark_dirty(app, false);
        ay += lh_xs + 34;

        ui_fill_rect(u, ix, ay, iw, 1, UCOL_LINE_SOFT, 255);
        ay += 10;
        ui_text_ellip(u, UI_FONT_SM, ix, ay + (24 - lh_sm) / 2, iw - 56, "Beat Rim Glow", UCOL_TEXT, 255);
        if (ui_toggle(u, 612, x + w - 58, ay, &app->cfg.music_glow)) studio_mark_dirty(app, true);
        ay += arow_h;

        ui_text_ellip(u, UI_FONT_SM, ix, ay + (24 - lh_sm) / 2, iw - 56, "Music Sparkle Burst", UCOL_TEXT, 255);
        if (ui_toggle(u, 613, x + w - 58, ay, &app->cfg.sparkles)) studio_mark_dirty(app, true);
        ay += arow_h;

        ui_text_ellip(u, UI_FONT_SM, ix, ay + (24 - lh_sm) / 2, iw - 56, "Heartbeat Pulse", UCOL_TEXT, 255);
        if (ui_toggle(u, 614, x + w - 58, ay, &app->cfg.heartbeat)) studio_mark_dirty(app, true);
        cy += acard_h + 14;

        /* Dance Style Cards */
        ui_text(u, UI_FONT_XS, x, cy, "DANCE STYLE", UCOL_TEXT_DIM, 255);
        cy += lh_xs + 6;
        const char *dnames[5] = { "Headbob", "Sway & Groove", "Hyper Rave", "Chill Lo-Fi", "Soundwave Aura" };
        const char *ddesc[5]  = { "Bass bounce & ears", "BPM sway & smile", "Max punch & sparks", "Soft float & drift", "Radiating beat rings around silhouette" };
        int dch = lg ? 58 : 50;
        for (int i = 0; i < 5; i++) {
            bool full = (i == 4);
            int bw = full ? w : (w - 8) / 2;
            int bx = full ? x : (x + (i % 2) * (bw + 8));
            int by = cy + (i / 2) * (dch + 8);
            bool act = (app->cfg.vibe_style == i);
            bool hov = ui_in_rect(u, bx, by, bw, dch);
            if (hov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 620 + i; }
            if (u->active_id == 620 + i && u->released && hov) { app->cfg.vibe_style = i; studio_mark_dirty(app, true); }
            ui_round_rect(u, bx, by, bw, dch, 10.0f,
                          act ? ui_col_accent_bg(u) : (hov ? UCOL_BG_SURF_HI : UCOL_BG_SURF), 255,
                          act ? ui_col_accent(u) : (hov ? ui_col_line_strong(u) : ui_col_line(u)), 255);
            ui_text_ellip(u, UI_FONT_SB, bx + 12, by + 9, bw - 22, dnames[i], act ? ui_col_accent(u) : UCOL_TEXT, 255);
            ui_text_ellip(u, UI_FONT_XS, bx + 12, by + 11 + lh_sb, bw - 22, ddesc[i], UCOL_TEXT_DIM, 255);
        }
        cy += 3 * (dch + 8) + 8;
    } else {
        /* ==================== SECTION 2: CHARACTER-FILTERED STANDING ANIMATIONS ==================== */
        CharAnimCaps caps = studio_get_char_caps(app);
        if (!studio_idle_anim_supported(&caps, app->cfg.idle_anim)) {
            app->cfg.idle_anim = 0;
            studio_mark_dirty(app, true);
        }

        /* Context badge showing which character's capabilities are active */
        int ctx_h = lg ? 40 : 34;
        ui_round_rect(u, x, cy, w, ctx_h, 9.0f, UCOL_BG_SURF, 255, ui_col_accent_line(u), 255);
        ui_circle(u, (float)(x + 14), (float)(cy + ctx_h / 2), 4.0f, ui_col_accent(u), 255, 0, 0, 0);
        const char *pre_s = "Options for:";
        ui_text(u, UI_FONT_XS, x + 25, cy + (ctx_h - lh_xs) / 2, pre_s, UCOL_TEXT_SUB, 255);
        int pre_w = ui_text_w_ctx(u, UI_FONT_XS, pre_s);
        ui_text_ellip(u, UI_FONT_SB, x + 31 + pre_w, cy + (ctx_h - lh_sb) / 2, w - pre_w - 40, caps.badge, ui_col_accent(u), 255);
        cy += ctx_h + 12;

        /* Build filtered standing animation cards strictly for this character */
        typedef struct { int id; const char *name; const char *desc; } AnimCard;
        AnimCard acards[6];
        int acnt = 0;
        acards[acnt++] = (AnimCard){ 0, "Breathing", "Natural calm breath" };
        acards[acnt++] = (AnimCard){ 1, "Floating",  "Weightless hover" };
        acards[acnt++] = (AnimCard){ 2, "Vibe Bounce", "Upbeat standing bob" };
        if (caps.can_sleep) acards[acnt++] = (AnimCard){ 3, caps.sleep_label, caps.sleep_desc };
        if (caps.can_scan)  acards[acnt++] = (AnimCard){ 4, "Alert Scan", "Curious look-around" };
        if (caps.can_happy) acards[acnt++] = (AnimCard){ 5, caps.happy_label, caps.happy_desc };

        ui_text(u, UI_FONT_XS, x, cy, "DEFAULT STANDING ANIMATION", UCOL_TEXT_DIM, 255);
        cy += lh_xs + 6;
        int card_h = lg ? 60 : ((u->ui_size == 2) ? 56 : 50);
        for (int k = 0; k < acnt; k++) {
            bool span_full = (k == acnt - 1 && (acnt % 2 == 1));
            int bw = span_full ? w : (w - 8) / 2;
            int bx = span_full ? x : (x + (k % 2) * (bw + 8));
            int by = cy + (k / 2) * (card_h + 8);
            bool act = (app->cfg.idle_anim == acards[k].id);
            bool hov = ui_in_rect(u, bx, by, bw, card_h);
            if (hov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 670 + acards[k].id; }
            if (u->active_id == 670 + acards[k].id && u->released && hov) {
                app->cfg.idle_anim = acards[k].id;
                studio_mark_dirty(app, true);
            }
            ui_round_rect(u, bx, by, bw, card_h, 10.0f,
                          act ? ui_col_accent_bg(u) : (hov ? UCOL_BG_SURF_HI : UCOL_BG_SURF), 255,
                          act ? ui_col_accent(u) : (hov ? ui_col_line_strong(u) : ui_col_line(u)), 255);
            ui_text_ellip(u, UI_FONT_SB, bx + 12, by + 9, bw - 22, acards[k].name, act ? ui_col_accent(u) : UCOL_TEXT, 255);
            ui_text_ellip(u, UI_FONT_XS, bx + 12, by + 11 + lh_sb, bw - 22, acards[k].desc, UCOL_TEXT_DIM, 255);
        }
        int arows = (acnt + 1) / 2;
        cy += arows * (card_h + 8) + 10;

        /* Personality & Mood (only for characters with eyes/temperament) */
        if (caps.has_personality) {
            ui_text(u, UI_FONT_XS, x, cy, "PERSONALITY & TEMPERAMENT", UCOL_TEXT_DIM, 255);
            cy += lh_xs + 6;
            const char *pers[5] = { "Cozy", "Playful", "Sleepy", "Hunter", "Zen" };
            int pseg_h = lg ? 38 : 34;
            if (ui_segmented(u, 640, x, cy, w, pseg_h, pers, 5, &app->cfg.personality)) studio_mark_dirty(app, true);
            cy += pseg_h + 14;
        }

        /* Living Habits & Character-Supported Auras (dynamically sized, zero unsupported toggles!) */
        ui_text(u, UI_FONT_XS, x, cy, "LIVING HABITS & AURAS", UCOL_TEXT_DIM, 255);
        cy += lh_xs + 6;
        int hrow_h = lg ? 38 : 32;
        int row_count = 1 + (caps.has_halo ? 1 : 0) + (caps.has_orbit ? 1 : 0) + (caps.has_night_glow ? 1 : 0);
        int hab_h = 16 + row_count * hrow_h + (caps.has_gaze_speed ? (lh_xs + 48) : 6);
        ui_round_rect(u, x, cy, w, hab_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int hy = cy + 12;

        ui_text_ellip(u, UI_FONT_SM, ix, hy + (24 - lh_sm) / 2, iw - 56, "Spontaneous Idle Quirks", UCOL_TEXT, 255);
        if (ui_toggle(u, 651, x + w - 58, hy, &app->cfg.idle_life)) studio_mark_dirty(app, true);
        hy += hrow_h;

        if (caps.has_halo) {
            ui_text_ellip(u, UI_FONT_SM, ix, hy + (24 - lh_sm) / 2, iw - 56, "Ambient Halo Ring", UCOL_TEXT, 255);
            if (ui_toggle(u, 653, x + w - 58, hy, &app->cfg.halo)) studio_mark_dirty(app, true);
            hy += hrow_h;
        }
        if (caps.has_orbit) {
            ui_text_ellip(u, UI_FONT_SM, ix, hy + (24 - lh_sm) / 2, iw - 56, "Orbiting Firefly Orb", UCOL_TEXT, 255);
            if (ui_toggle(u, 654, x + w - 58, hy, &app->cfg.orbit)) studio_mark_dirty(app, true);
            hy += hrow_h;
        }
        if (caps.has_night_glow) {
            ui_text_ellip(u, UI_FONT_SM, ix, hy + (24 - lh_sm) / 2, iw - 56, "Night Glow Eyes", UCOL_TEXT, 255);
            if (ui_toggle(u, 655, x + w - 58, hy, &app->cfg.night)) studio_mark_dirty(app, true);
            hy += hrow_h;
        }
        if (caps.has_gaze_speed) {
            ui_fill_rect(u, ix, hy + 2, iw, 1, UCOL_LINE_SOFT, 255);
            hy += 12;
            ui_text_ellip(u, UI_FONT_XS, ix, hy, iw - 64, "Gaze Follow Speed", UCOL_TEXT_SUB, 255);
            snprintf(ib, sizeof(ib), "%.2fx", (double)app->cfg.gaze_sensitivity);
            ui_text(u, UI_FONT_MONO, ix + iw - ui_text_w_ctx(u, UI_FONT_MONO, ib), hy, ib, UCOL_TEXT, 255);
            if (ui_slider(u, 652, ix, hy + lh_xs + 4, iw, &app->cfg.gaze_sensitivity, 0.2f, 2.2f)) studio_mark_dirty(app, false);
        }
        cy += hab_h + 14;

        /* Periodic Autonomous Animations (supported by all companions) */
        ui_text(u, UI_FONT_XS, x, cy, "PERIODIC AUTO-ANIMATIONS", UCOL_TEXT_DIM, 255);
        cy += lh_xs + 6;
        int pseg = lg ? 34 : 28;
        int per_h = 12 + (lh_xs + 6 + pseg + 10) * 2 + 4;
        ui_round_rect(u, x, cy, w, per_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
        int py_p = cy + 12;
        const char *rlbl[4] = { "Off", "10s", "25s", "60s" };
        const int rvals[4]  = { 0, 10, 25, 60 };
        int ri = 0; for (int i = 0; i < 4; i++) if (app->cfg.ripple_sec == rvals[i]) ri = i;
        ui_text_ellip(u, UI_FONT_XS, ix, py_p, iw, "Auto Ripple Pulse", UCOL_TEXT_SUB, 255);
        py_p += lh_xs + 6;
        if (ui_segmented(u, 680, ix, py_p, iw, pseg, rlbl, 4, &ri)) { app->cfg.ripple_sec = rvals[ri]; studio_mark_dirty(app, true); }
        py_p += pseg + 10;

        const char *blbl[4] = { "Off", "15s", "30s", "60s" };
        const int bvals[4]  = { 0, 15, 30, 60 };
        int bi = 0; for (int i = 0; i < 4; i++) if (app->cfg.beam_sec == bvals[i]) bi = i;
        ui_text_ellip(u, UI_FONT_XS, ix, py_p, iw, "Auto Light Sweep", UCOL_TEXT_SUB, 255);
        py_p += lh_xs + 6;
        if (ui_segmented(u, 685, ix, py_p, iw, pseg, blbl, 4, &bi)) { app->cfg.beam_sec = bvals[bi]; studio_mark_dirty(app, true); }
        cy += per_h + 14;

        /* Character-Filtered Instant Animation Triggers */
        ui_text(u, UI_FONT_XS, x, cy, "TRIGGER ANIMATION NOW", UCOL_TEXT_DIM, 255);
        cy += lh_xs + 6;
        typedef struct { const char *lbl; const char *cmd; int uid; } TrigItem;
        TrigItem trigs[6];
        int tcnt = 0;
        if (caps.can_happy) trigs[tcnt++] = (TrigItem){ caps.happy_trig, "purr", 0 };
        if (caps.can_wink)  trigs[tcnt++] = (TrigItem){ "Wink", "wink", 1 };
        trigs[tcnt++] = (TrigItem){ "Bounce", "bounce", 2 };
        trigs[tcnt++] = (TrigItem){ "Ripple", "ripple", 3 };
        trigs[tcnt++] = (TrigItem){ "Sweep",  "beam",   4 };
        if (caps.can_blink) trigs[tcnt++] = (TrigItem){ "Blink", "blink", 5 };

        int tcols = (tcnt <= 4) ? 2 : 3;
        int tbtn_h = lg ? 38 : ((u->ui_size == 2) ? 38 : 34);
        int tbw = (w - (tcols - 1) * 6) / tcols;
        for (int k = 0; k < tcnt; k++) {
            int gx = x + (k % tcols) * (tbw + 6);
            int gy = cy + (k / tcols) * (tbtn_h + 8);
            if (ui_btn(u, 690 + trigs[k].uid, gx, gy, tbw, tbtn_h, trigs[k].lbl, UI_BTN_SECONDARY, false)) {
                trigger_action(&app->live_eng, trigs[k].cmd, t);
                if (app->wp_running) studio_send_trigger(trigs[k].cmd);
            }
        }
        int trows = (tcnt + tcols - 1) / tcols;
        cy += trows * (tbtn_h + 8) + 8;
    }
    return cy - y + 12;
}

/* ==================== TAB 2: BACKDROP & 1:1 SCREEN POSITION ==================== */

static int studio_draw_tab_backdrop(UiCtx *u, StudioApp *app, int x, int y, int w) {
    if (!app->scene_thumbs_ready) studio_bake_scene_thumbs(app);

    int cy = y;
    int lg = u->font_large ? 1 : 0;
    ui_text(u, UI_FONT_LG, x, cy, "Backdrop", UCOL_TEXT, 255);
    cy += ui_get_font(u, UI_FONT_LG)->line_h + 4;
    ui_text_ellip(u, UI_FONT_XS, x, cy, w, "Ambient scenes, custom wallpaper photos & screen bounds.", UCOL_TEXT_SUB, 255);
    cy += ui_get_font(u, UI_FONT_XS)->line_h + 12;

    ui_text(u, UI_FONT_XS, x, cy, "AMBIENT SCENES", UCOL_TEXT_DIM, 255);
    cy += ui_get_font(u, UI_FONT_XS)->line_h + 6;
    const char *snames[6] = { "Solid", "Spotlight", "Aurora", "Grid", "Starfield", "Ember" };
    int gap = 8, cw = (w - gap * 2) / 3, ch = lg ? 82 : 76;
    for (int i = 0; i < 6; i++) {
        int bx = x + (i % 3) * (cw + gap), by = cy + (i / 3) * (ch + gap);
        bool act = (!app->cfg.bg_image_enabled && app->cfg.bg_preset == i);
        bool hov = ui_in_rect(u, bx, by, cw, ch);
        if (hov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 700 + i; }
        if (u->active_id == 700 + i && u->released && hov) {
            app->cfg.bg_image_enabled = false; app->cfg.bg_preset = i;
            studio_mark_dirty(app, true);
        }
        ui_round_rect(u, bx, by, cw, ch, 10.0f,
                      act ? ui_col_accent_bg(u) : (hov ? UCOL_BG_SURF_HI : UCOL_BG_SURF), 255,
                      act ? ui_col_accent(u) : (hov ? ui_col_line_strong(u) : ui_col_line(u)), 255);
        ui_blit_rounded(u, bx + 5, by + 5, cw - 10, 44, 6.0f, app->scene_thumbs[i], 96, 52);
        ui_text_center(u, act ? UI_FONT_SB : UI_FONT_XS, bx, by + 51, cw, ch - 53, snames[i], act ? ui_col_accent(u) : UCOL_TEXT_SUB, 255);
    }
    cy += ch * 2 + gap + 14;

    /* Clearly colored, easy-to-pick Base Tint swatches with active tint name */
    const char *tint_name = "Custom";
    for (int i = 0; i < STUDIO_BG_SWATCH_COUNT; i++) {
        uint32_t c = STUDIO_BG_SWATCHES[i];
        if (app->cfg.bg_r == ((c >> 16) & 255) && app->cfg.bg_g == ((c >> 8) & 255) && app->cfg.bg_b == (c & 255)) {
            tint_name = STUDIO_BG_SWATCH_NAMES[i];
            break;
        }
    }
    char tint_hdr[64];
    snprintf(tint_hdr, sizeof(tint_hdr), "BACKDROP TINT \xc2\xb7 %s", tint_name);
    ui_text(u, UI_FONT_XS, x, cy, tint_hdr, UCOL_TEXT_SUB, 255);
    cy += ui_get_font(u, UI_FONT_XS)->line_h + 6;

    int tint_h = (u->ui_size == 2) ? 50 : 44;
    ui_round_rect(u, x, cy, w, tint_h, 11.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    for (int i = 0; i < STUDIO_BG_SWATCH_COUNT; i++) {
        uint32_t c = STUDIO_BG_SWATCHES[i];
        uint32_t vis = STUDIO_BG_SWATCH_VIS[i];
        uint8_t cr = (uint8_t)((c >> 16) & 255), cg = (uint8_t)((c >> 8) & 255), cb = (uint8_t)(c & 255);
        bool sel = (app->cfg.bg_r == cr && app->cfg.bg_g == cg && app->cfg.bg_b == cb);
        float sx = (float)x + 24.0f + (float)i * ((float)(w - 48) / (float)(STUDIO_BG_SWATCH_COUNT - 1));
        float sy = (float)cy + (float)tint_h * 0.5f;
        bool hov = hypotf((float)u->mx - sx, (float)u->my - sy) <= 14.0f;
        if (hov) {
            u->cursor = UI_CURSOR_HAND;
            if (u->pressed) {
                app->cfg.bg_r = cr; app->cfg.bg_g = cg; app->cfg.bg_b = cb;
                app->scene_thumbs_ready = false; studio_mark_dirty(app, true);
            }
        }
        ui_circle(u, sx, sy, sel ? 12.5f : (hov ? 11.5f : 10.2f), vis, 255,
                  sel ? UCOL_TEXT : (hov ? ui_col_line_strong(u) : UCOL_BG_WELL), 255, sel ? 2.4f : 1.4f);
    }
    cy += tint_h + 16;

    /* Living Full-Screen Ambient Particles */
    /* Living Full-Screen Ambient Particles (with Density & Speed sliders!) */
    int lg_b = u->font_large ? 1 : 0;
    int pbtn_h = lg_b ? 36 : 32;
    ui_text(u, UI_FONT_XS, x, cy, "LIVING AMBIENT PARTICLES", UCOL_TEXT_DIM, 255);
    cy += lg_b ? 22 : 18;
    int pcard_h = (app->cfg.ambient_particles != 6)
                ? (12 + (pbtn_h + 6) * 2 + 6 + (lg_b ? 54 : 48) * 2 + (lg_b ? 28 : 24))
                : (12 + (pbtn_h + 6) * 2 + 10);
    ui_round_rect(u, x, cy, w, pcard_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    int pix = x + 12, piw = w - 24, piy = cy + 12;
    const char *pnames_r1[4] = { "Auto", "Fireflies", "Stardust", "Matrix" };
    const char *pnames_r2[3] = { "Embers", "Petals", "Off" };
    int pbw1 = (piw - 18) / 4;
    for (int i = 0; i < 4; i++) {
        bool act = (app->cfg.ambient_particles == i);
        if (ui_btn(u, 760 + i, pix + i * (pbw1 + 6), piy, pbw1, pbtn_h, pnames_r1[i],
                   UI_BTN_ACCENT_OUTLINE, act)) {
            app->cfg.ambient_particles = i;
            studio_mark_dirty(app, true);
        }
    }
    piy += pbtn_h + 6;
    int pbw2 = (piw - 12) / 3;
    for (int i = 0; i < 3; i++) {
        int m = 4 + i;
        bool act = (app->cfg.ambient_particles == m);
        if (ui_btn(u, 764 + i, pix + i * (pbw2 + 6), piy, pbw2, pbtn_h, pnames_r2[i],
                   UI_BTN_ACCENT_OUTLINE, act)) {
            app->cfg.ambient_particles = m;
            studio_mark_dirty(app, true);
        }
    }
    piy += pbtn_h + 12;
    if (app->cfg.ambient_particles != 6) {
        char pvb[24];
        ui_text_ellip(u, UI_FONT_XS, pix, piy, piw - 64, "Particle Density", UCOL_TEXT_SUB, 255);
        snprintf(pvb, sizeof(pvb), "%d%%", (int)lrintf(app->cfg.particle_density * 100.0f));
        ui_text(u, UI_FONT_MONO, pix + piw - ui_text_w_ctx(u, UI_FONT_MONO, pvb), piy, pvb, UCOL_TEXT, 255);
        if (ui_slider(u, 770, pix, piy + (lg_b ? 22 : 18), piw, &app->cfg.particle_density, 0.2f, 1.5f)) {
            studio_mark_dirty(app, false);
        }
        piy += lg_b ? 52 : 46;

        ui_text_ellip(u, UI_FONT_XS, pix, piy, piw - 64, "Particle Speed", UCOL_TEXT_SUB, 255);
        snprintf(pvb, sizeof(pvb), "%.2fx", (double)app->cfg.particle_speed);
        ui_text(u, UI_FONT_MONO, pix + piw - ui_text_w_ctx(u, UI_FONT_MONO, pvb), piy, pvb, UCOL_TEXT, 255);
        if (ui_slider(u, 771, pix, piy + (lg_b ? 22 : 18), piw, &app->cfg.particle_speed, 0.15f, 2.50f)) {
            studio_mark_dirty(app, false);
        }
        piy += lg_b ? 48 : 44;

        const char *auto_hint = (app->cfg.ambient_particles == 0)
            ? "Auto: Fireflies \xc2\xb7 Matrix \xc2\xb7 Stardust (follows mouse)"
            : "Steered live by mouse direction & music beats";
        ui_text_ellip(u, UI_FONT_XS, pix, piy, piw, auto_hint, UCOL_TEXT_DIM, 255);
    }
    cy += pcard_h + 16;

    ui_text(u, UI_FONT_XS, x, cy, "CUSTOM WALLPAPER PHOTO", UCOL_TEXT_DIM, 255);
    cy += lg_b ? 22 : 18;
    int pdrop_h = lg_b ? 104 : 92;
    bool phov = ui_in_rect(u, x, cy, w, pdrop_h);
    if (phov) { u->cursor = UI_CURSOR_HAND; if (u->pressed) u->active_id = 720; }
    if (u->active_id == 720 && u->released && phov) {
        studio_request_image_pick(app, 1);
    }
    ui_round_rect(u, x, cy, w, pdrop_h, 12.0f, phov ? UCOL_BG_SURF_HI : UCOL_BG_SURF, 255,
                  app->cfg.bg_image_enabled ? ui_col_accent_line(u) : (phov ? ui_col_line_strong(u) : ui_col_line(u)), 255);
    ui_circle(u, (float)(x + w / 2), (float)(cy + 28), 15.0f, UCOL_BG_SURF_ACT, 255, ui_col_line_strong(u), 255, 1.0f);
    ui_draw_icon(u, UI_ICON_UPLOAD, (float)(x + w / 2), (float)(cy + 28), 14.0f,
                 app->cfg.bg_image_enabled ? ui_col_accent(u) : UCOL_TEXT, 255);
    ui_text_center(u, UI_FONT_SB, x + 8, cy + 48, w - 16, lg_b ? 24 : 20,
                   app->cfg.bg_image_enabled ? "Photo active \xc2\xb7 Click to replace" : "Click to choose or drop a photo",
                   UCOL_TEXT, 255);
    ui_text_center(u, UI_FONT_XS, x + 8, cy + (lg_b ? 74 : 68), w - 16, lg_b ? 22 : 18, "PNG, JPG, BMP \xc2\xb7 Auto-palette & Bokeh Blur", UCOL_TEXT_DIM, 255);
    cy += pdrop_h + 12;

    int seg_bh = lg_b ? 34 : 28;
    int pset_h = lg_b ? 236 : 202;
    ui_round_rect(u, x, cy, w, pset_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    int ix = x + 14, iw = w - 28, iy = cy + 14;

    ui_text_ellip(u, UI_FONT_SB, ix, iy + 2, iw - 56, "Match Colors to Photo", UCOL_TEXT, 255);
    if (ui_toggle(u, 730, x + w - 58, iy, &app->adapt_photo_colors)) {
        if (!app->adapt_photo_colors && app->cfg.custom_palette) {
            app->cfg.custom_palette = false; studio_mark_dirty(app, true);
        }
    }
    iy += lg_b ? 42 : 36;

    int lbl_col = lg_b ? 72 : 58;
    ui_text(u, UI_FONT_XS, ix, iy + (seg_bh - ui_get_font(u, UI_FONT_XS)->line_h) / 2, "Fit", UCOL_TEXT_SUB, 255);
    const char *fits[3] = { "Fill", "Fit", "Center" };
    if (ui_segmented(u, 735, ix + lbl_col, iy, iw - lbl_col, seg_bh, fits, 3, &app->cfg.bg_image_fit)) studio_mark_dirty(app, true);
    iy += seg_bh + 12;

    ui_text(u, UI_FONT_XS, ix, iy + (seg_bh - ui_get_font(u, UI_FONT_XS)->line_h) / 2, "Blend", UCOL_TEXT_SUB, 255);
    const char *blends[2] = { "Float", "Hologram" };
    int bmode = app->cfg.bg_image_screen ? 1 : 0;
    if (ui_segmented(u, 740, ix + lbl_col, iy, iw - lbl_col, seg_bh, blends, 2, &bmode)) {
        app->cfg.bg_image_screen = (bmode == 1); studio_mark_dirty(app, true);
    }
    iy += seg_bh + 14;

    char vb[24];
    int s_lbl_w = lg_b ? 98 : 84;
    ui_text_ellip(u, UI_FONT_XS, ix, iy, s_lbl_w - 6, "Bokeh Blur", UCOL_TEXT_SUB, 255);
    snprintf(vb, sizeof(vb), "%d px", app->cfg.bg_image_blur);
    int vbw = ui_text_w_ctx(u, UI_FONT_MONO, vb);
    ui_text(u, UI_FONT_MONO, ix + iw - vbw, iy, vb, UCOL_TEXT, 255);
    float blurf = (float)app->cfg.bg_image_blur;
    if (ui_slider(u, 745, ix + s_lbl_w, iy - 2, iw - s_lbl_w - vbw - 12, &blurf, 0.0f, 12.0f)) {
        app->cfg.bg_image_blur = (int)lrintf(blurf); studio_mark_dirty(app, false);
    }
    iy += lg_b ? 38 : 32;

    ui_text_ellip(u, UI_FONT_XS, ix, iy, s_lbl_w - 6, "Darken", UCOL_TEXT_SUB, 255);
    snprintf(vb, sizeof(vb), "%d%%", (int)lrintf(app->cfg.bg_image_dim * 100.0f));
    vbw = ui_text_w_ctx(u, UI_FONT_MONO, vb);
    ui_text(u, UI_FONT_MONO, ix + iw - vbw, iy, vb, UCOL_TEXT, 255);
    if (ui_slider(u, 746, ix + s_lbl_w, iy - 2, iw - s_lbl_w - vbw - 12, &app->cfg.bg_image_dim, 0.0f, 0.85f)) studio_mark_dirty(app, false);
    cy += pset_h + 12;

    if (app->cfg.bg_image_enabled) {
        if (ui_btn(u, 750, x, cy, w, 32, "Remove Custom Photo", UI_BTN_DANGER, false)) {
            char rp[1024]; studio_get_bg_raw_path(rp, sizeof(rp)); ve_unlink(rp);
            app->cfg.bg_image_enabled = false; studio_mark_dirty(app, true);
            studio_toast(app, "Photo removed", 1800.0);
        }
        cy += 42;
    }

    int bw = (w - 8) / 2;
    if (ui_btn(u, 755, x, cy, bw, 34, app->move_mode ? "Finish Moving" : "Move & Resize (M)", UI_BTN_ACCENT_OUTLINE, app->move_mode)) {
        app->move_mode = !app->move_mode;
    }
    if (ui_btn(u, 756, x + bw + 8, cy, bw, 34, "Reset Center", UI_BTN_SECONDARY, false)) {
        app->cfg.offset_x = 0.0f; app->cfg.offset_y = 0.0f; app->cfg.zoom = 1.0f;
        studio_mark_dirty(app, true);
        studio_toast(app, "Reset to Center \xc2\xb7 100%", 1600.0);
    }
    cy += 48;
    return cy - y + 12;
}

/* ==================== TAB 3: SETTINGS (RICH APP-WIDE CONTROLS ONLY!) ==================== */

static int studio_draw_tab_settings(UiCtx *u, StudioApp *app, int x, int y, int w) {
    int cy = y;
    int lg = u->font_large ? 1 : 0;
    int seg_h = lg ? 40 : 36;
    int btn_h = lg ? 38 : 34;
    int lh_sm = ui_get_font(u, UI_FONT_SM)->line_h;
    int lh_xs = ui_get_font(u, UI_FONT_XS)->line_h;
    int lh_sb = ui_get_font(u, UI_FONT_SB)->line_h;
    int lh_mn = ui_get_font(u, UI_FONT_MONO)->line_h;

    ui_text(u, UI_FONT_LG, x, cy, "Settings", UCOL_TEXT, 255);
    cy += ui_get_font(u, UI_FONT_LG)->line_h + 6;
    ui_text_ellip(u, UI_FONT_SM, x, cy, w, "Engine, UI fonts, desktop input, updates & data.", UCOL_TEXT_SUB, 255);
    cy += lh_sm + 14;

    int ix = x + 14, iw = w - 28;
    int bw = (iw - 8) / 2;

    /* 1. Wallpaper Engine Status & Lifecycle (flow-measured for Normal & Large text!) */
    int c1_h = 14 + lh_sb + 6 + lh_xs + 6 + lh_mn + 14 + btn_h + 14;
    ui_round_rect(u, x, cy, w, c1_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    int iy = cy + 14;
    ui_circle(u, (float)(ix + 5), (float)(iy + lh_sb / 2), 4.2f, app->wp_running ? UCOL_LIVE : UCOL_TEXT_DIM, 255, 0, 0, 0);
    ui_text_ellip(u, UI_FONT_SB, ix + 16, iy, iw - 18, app->wp_running ? "Wallpaper Engine Running" : "Wallpaper Engine Stopped", UCOL_TEXT, 255);
    iy += lh_sb + 6;

#ifdef _WIN32
    const char *backend = "Direct3D 11 + DirectComposition (Win11)";
#else
    const char *backend = "Native X11 MIT-SHM Desktop Engine";
#endif
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, backend, UCOL_TEXT_SUB, 255);
    iy += lh_xs + 6;
    char meta[96];
    snprintf(meta, sizeof(meta), "Display: %d \xc3\x97 %d  \xc2\xb7  PID: %ld", app->screen_w, app->screen_h, app->wp_pid);
    ui_text_ellip(u, UI_FONT_MONO, ix, iy, iw, meta, UCOL_TEXT_DIM, 255);
    iy += lh_mn + 14;

    if (ui_btn(u, 900, ix, iy, bw, btn_h, app->wp_running ? "Turn Off" : "Turn On",
               app->wp_running ? UI_BTN_DANGER : UI_BTN_PRIMARY, false)) {
        if (app->wp_running) {
            studio_stop_wallpaper();
            app->wp_running = false; app->wp_pid = 0; app->user_disabled_wp = true;
            studio_toast(app, "Wallpaper stopped", 1800.0);
        } else {
            studio_save_config(&app->cfg);
            app->wp_pid = studio_spawn_wallpaper();
            app->wp_running = (app->wp_pid > 0);
            app->user_disabled_wp = !app->wp_running;
            studio_toast(app, app->wp_running ? "Wallpaper started" : "Start failed", 1800.0);
        }
    }
    if (ui_btn(u, 901, ix + bw + 8, iy, bw, btn_h, "Restart Engine", UI_BTN_SECONDARY, false)) {
        studio_save_config(&app->cfg);
        app->wp_pid = studio_spawn_wallpaper();
        app->wp_running = (app->wp_pid > 0);
        app->user_disabled_wp = false;
        studio_toast(app, "Wallpaper engine restarted", 1800.0);
    }
    cy += c1_h + 16;

    /* 2. Interface, Built-in Fonts & Accessibility */
    ui_text(u, UI_FONT_SB, x, cy, "INTERFACE & FONTS", UCOL_TEXT_SUB, 255);
    cy += lh_sb + 8;
    int c2_h = 14 + (lh_sm + 6 + seg_h + 12) * 3 + 38 + 14 + 34 + 10;
    ui_round_rect(u, x, cy, w, c2_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line_strong(u), 255);

    int uy = cy + 14;
    ui_text_ellip(u, UI_FONT_SM, ix, uy, iw, "Built-in UI Font", UCOL_TEXT, 255);
    uy += lh_sm + 6;
    const char *ufonts[3] = { "Sans", "Mono", "Serif" };
    if (ui_segmented(u, 960, ix, uy, iw, seg_h, ufonts, 3, &app->cfg.ui_font)) {
        studio_mark_dirty(app, true);
    }
    uy += seg_h + 12;

    ui_text_ellip(u, UI_FONT_SM, ix, uy, iw, "Text Size", UCOL_TEXT, 255);
    uy += lh_sm + 6;
    const char *utsz[2] = { "Normal", "Large" };
    if (ui_segmented(u, 965, ix, uy, iw, seg_h, utsz, 2, &app->cfg.ui_text_size)) {
        studio_mark_dirty(app, true);
    }
    uy += seg_h + 12;

    ui_text_ellip(u, UI_FONT_SM, ix, uy, iw, "Buttons, Bars & Panel Size", UCOL_TEXT, 255);
    uy += lh_sm + 6;
    const char *uscale[3] = { "Compact", "Normal", "Large" };
    if (ui_segmented(u, 970, ix, uy, iw, seg_h, uscale, 3, &app->cfg.ui_scale)) {
        studio_mark_dirty(app, true);
    }
    uy += seg_h + 14;

    ui_text_ellip(u, UI_FONT_SM, ix, uy + (26 - lh_sm) / 2, iw - 178, "UI Accent", UCOL_TEXT, 255);
    for (int i = 0; i < 6; i++) {
        float ax_c = (float)(ix + iw - 152 + i * 28);
        float ay_c = (float)(uy + 13);
        bool sel = (app->cfg.ui_accent == i);
        bool hov = hypotf((float)u->mx - ax_c, (float)u->my - ay_c) <= 12.5f;
        if (hov) {
            u->cursor = UI_CURSOR_HAND;
            if (u->pressed) { app->cfg.ui_accent = i; studio_mark_dirty(app, true); }
        }
        ui_circle(u, ax_c, ay_c, sel ? 11.0f : (hov ? 10.0f : 8.5f), UI_ACCENT_MAIN[i], 255, UCOL_TEXT, sel ? 255 : 0, 2.2f);
    }
    uy += 36;

    ui_fill_rect(u, ix, uy, iw, 1, UCOL_LINE_SOFT, 255);
    uy += 13;
    ui_text_ellip(u, UI_FONT_SM, ix, uy + (24 - lh_sm) / 2, iw - 56, "High Contrast Borders", UCOL_TEXT, 255);
    if (ui_toggle(u, 978, x + w - 58, uy, &app->cfg.ui_high_contrast)) studio_mark_dirty(app, true);
    cy += c2_h + 16;

    /* 3. Startup, Sync & Performance */
    ui_text(u, UI_FONT_SB, x, cy, "STARTUP & PERFORMANCE", UCOL_TEXT_SUB, 255);
    cy += lh_sb + 8;
    int row2_h = lh_sm + lh_xs + 22;
    int fps_seg_h = lg ? 38 : 34;
    int c3_h = 12 + row2_h * 3 + 10 + lh_xs + 8 + fps_seg_h + 14;
    ui_round_rect(u, x, cy, w, c3_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    iy = cy + 12;

    ui_text_ellip(u, UI_FONT_SM, ix, iy, iw - 56, "Launch on Login", UCOL_TEXT, 255);
    ui_text_ellip(u, UI_FONT_XS, ix, iy + lh_sm + 2, iw - 56, "Start wallpaper automatically on boot", UCOL_TEXT_DIM, 255);
    bool as = app->autostart;
    if (ui_toggle(u, 910, x + w - 58, iy + (lh_sm + lh_xs - 20) / 2, &as)) {
        app->autostart = studio_set_autostart(as);
        studio_toast(app, app->autostart ? "Autostart enabled" : "Autostart disabled", 1800.0);
    }
    iy += row2_h;

    ui_fill_rect(u, ix, iy - 6, iw, 1, UCOL_LINE_SOFT, 255);
    ui_text_ellip(u, UI_FONT_SM, ix, iy, iw - 56, "Auto-Pause in Games", UCOL_TEXT, 255);
    ui_text_ellip(u, UI_FONT_XS, ix, iy + lh_sm + 2, iw - 56, "0% CPU when fullscreen apps run", UCOL_TEXT_DIM, 255);
    if (ui_toggle(u, 911, x + w - 58, iy + (lh_sm + lh_xs - 20) / 2, &app->cfg.pause_when_fullscreen)) studio_mark_dirty(app, true);
    iy += row2_h;

    ui_fill_rect(u, ix, iy - 6, iw, 1, UCOL_LINE_SOFT, 255);
    ui_text_ellip(u, UI_FONT_SM, ix, iy, iw - 56, "Auto-Apply Edits Live", UCOL_TEXT, 255);
    ui_text_ellip(u, UI_FONT_XS, ix, iy + lh_sm + 2, iw - 56, "Sync edits live without clicking Apply", UCOL_TEXT_DIM, 255);
    if (ui_toggle(u, 912, x + w - 58, iy + (lh_sm + lh_xs - 20) / 2, &app->auto_apply)) {
        if (app->auto_apply && app->dirty_cfg) studio_commit_to_desktop(app);
    }
    iy += row2_h;

    ui_fill_rect(u, ix, iy - 6, iw, 1, UCOL_LINE_SOFT, 255);
    iy += 4;
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, "Target Wallpaper Frame Rate", UCOL_TEXT_SUB, 255);
    iy += lh_xs + 8;
    const char *fps_lbl[4] = { "20", "30", "45", "60 FPS" };
    const int fps_vals[4] = { 20, 30, 45, 60 };
    int fps_i = 3;
    if (app->cfg.fps <= 22) fps_i = 0;
    else if (app->cfg.fps <= 35) fps_i = 1;
    else if (app->cfg.fps <= 50) fps_i = 2;
    if (ui_segmented(u, 915, ix, iy, iw, fps_seg_h, fps_lbl, 4, &fps_i)) {
        app->cfg.fps = fps_vals[fps_i];
        studio_mark_dirty(app, true);
    }
    cy += c3_h + 16;

    /* 4. Desktop Input & Mouse Control */
    ui_text(u, UI_FONT_XS, x, cy, "DESKTOP INPUT & MOUSE", UCOL_TEXT_DIM, 255);
    cy += lh_xs + 6;
    int trow_h = lg ? 44 : 38;
    int click_seg_h = lg ? 34 : 28;
    int c4_h = 12 + trow_h * 3 + 10 + (lh_xs + 6 + click_seg_h + 10) * 2 + 6;
    ui_round_rect(u, x, cy, w, c4_h, 12.0f, UCOL_BG_SURF, 255, ui_col_line(u), 255);
    iy = cy + 12;

    ui_text_ellip(u, UI_FONT_SM, ix, iy + (24 - lh_sm) / 2, iw - 56, "Global Mouse Tracking", UCOL_TEXT, 255);
    if (ui_toggle(u, 940, x + w - 58, iy, &app->cfg.track_mouse)) studio_mark_dirty(app, true);
    iy += trow_h;

    ui_fill_rect(u, ix, iy - 8, iw, 1, UCOL_LINE_SOFT, 255);
    ui_text_ellip(u, UI_FONT_SM, ix, iy + (24 - lh_sm) / 2, iw - 56, "Invert Horizontal (X)", UCOL_TEXT, 255);
    if (ui_toggle(u, 941, x + w - 58, iy, &app->cfg.invert_x)) studio_mark_dirty(app, true);
    iy += trow_h;

    ui_fill_rect(u, ix, iy - 8, iw, 1, UCOL_LINE_SOFT, 255);
    ui_text_ellip(u, UI_FONT_SM, ix, iy + (24 - lh_sm) / 2, iw - 56, "Invert Vertical (Y)", UCOL_TEXT, 255);
    if (ui_toggle(u, 942, x + w - 58, iy, &app->cfg.invert_y)) studio_mark_dirty(app, true);
    iy += trow_h;

    ui_fill_rect(u, ix, iy - 8, iw, 1, UCOL_LINE_SOFT, 255);
    iy += 2;
    const char *acts[5] = { "purr", "wink", "beat", "blink", "none" };
    const char *albl[5] = { "Purr", "Wink", "Beat", "Blink", "Off" };
    int lc = 0;
    for (int i = 0; i < 5; i++) if (strcmp(app->cfg.click_action, acts[i]) == 0) lc = i;
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, "Desktop Left-Click", UCOL_TEXT_SUB, 255);
    iy += lh_xs + 6;
    if (ui_segmented(u, 945, ix, iy, iw, click_seg_h, albl, 5, &lc)) {
        snprintf(app->cfg.click_action, sizeof(app->cfg.click_action), "%s", acts[lc]);
        studio_mark_dirty(app, true);
    }
    iy += click_seg_h + 10;

    int rc = 4;
    for (int i = 0; i < 5; i++) if (strcmp(app->cfg.right_click_action, acts[i]) == 0) rc = i;
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, "Desktop Right-Click", UCOL_TEXT_SUB, 255);
    iy += lh_xs + 6;
    if (ui_segmented(u, 955, ix, iy, iw, click_seg_h, albl, 5, &rc)) {
        snprintf(app->cfg.right_click_action, sizeof(app->cfg.right_click_action), "%s", acts[rc]);
        studio_mark_dirty(app, true);
    }
    cy += c4_h + 16;

    /* 5. Updates & Releases */
    ui_text(u, UI_FONT_XS, x, cy, "UPDATES & RELEASES", UCOL_TEXT_DIM, 255);
    cy += lh_xs + 6;
    bool has_upd = app->upd_res.ok && app->upd_res.update_available;
    int c5_h = 14 + lh_sb + 6 + lh_xs + 6 + lh_xs + 14 + btn_h + 14;
    ui_round_rect(u, x, cy, w, c5_h, 12.0f, UCOL_BG_SURF, 255, has_upd ? ui_col_accent_line(u) : ui_col_line(u), 255);
    iy = cy + 14;

    char cv[48];
    snprintf(cv, sizeof(cv), "GlimDesk v%s", GLIMDESK_VERSION);
    ui_text_ellip(u, UI_FONT_SB, ix, iy, iw, cv, UCOL_TEXT, 255);
    iy += lh_sb + 6;

    const char *ust = "Up to date";
    uint32_t ust_col = UCOL_TEXT_SUB;
    char ubuf[96];
    if (app->upd_installing == 1) { ust = "Downloading update..."; ust_col = ui_col_accent(u); }
    else if (app->upd_installing == 2) { ust = "Installing & restarting..."; ust_col = ui_col_accent(u); }
    else if (app->upd_installing == -1) { ust = app->upd_install_err[0] ? app->upd_install_err : "Update failed"; ust_col = UCOL_DANGER; }
    else if (app->upd_checking == 1) { ust = "Checking GitHub Releases..."; ust_col = UCOL_TEXT_SUB; }
    else if (has_upd) { snprintf(ubuf, sizeof(ubuf), "v%s ready to install!", app->upd_res.latest_version); ust = ubuf; ust_col = ui_col_accent(u); }
    else if (app->upd_checking == 2 && !app->upd_res.ok) { ust = app->upd_res.error[0] ? app->upd_res.error : "Offline / check failed"; ust_col = UCOL_TEXT_DIM; }
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, ust, ust_col, 255);
    iy += lh_xs + 6;
    ui_text_ellip(u, UI_FONT_XS, ix, iy, iw, (has_upd && app->upd_res.notes[0]) ? app->upd_res.notes : "github.com/Tuxler2/GlimDesk", UCOL_TEXT_DIM, 255);
    iy += lh_xs + 14;

    if (has_upd) {
        if (ui_btn(u, 920, ix, iy, bw + 12, btn_h, "Update & Restart", UI_BTN_PRIMARY, false)) studio_begin_update_install(app);
        if (ui_btn(u, 921, ix + bw + 20, iy, bw - 12, btn_h, "Re-Check", UI_BTN_SECONDARY, false)) studio_start_update_check(app);
    } else {
        if (ui_btn(u, 921, ix, iy, iw, btn_h, app->upd_checking == 1 ? "Checking..." : "Check for Updates", UI_BTN_SECONDARY, false)) studio_start_update_check(app);
    }
    cy += c5_h + 16;

    /* 6. Data, Backup, Logs & Shortcuts */
    ui_text(u, UI_FONT_XS, x, cy, "DATA, BACKUP & DIAGNOSTICS", UCOL_TEXT_DIM, 255);
    cy += lh_xs + 6;
    int bw2 = (w - 8) / 2;
    if (ui_btn(u, 930, x, cy, bw2, btn_h, "Config Folder", UI_BTN_SECONDARY, false)) {
        char dir[1024]; studio_get_config_dir(dir, sizeof(dir));
        studio_open_path_in_os(dir);
    }
    if (ui_btn(u, 932, x + bw2 + 8, cy, bw2, btn_h, "Backup Config", UI_BTN_SECONDARY, false)) {
        char dir[960], bp[1100], jbuf[4096];
        studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
        snprintf(bp, sizeof(bp), "%s\\config.backup.json", dir);
#else
        snprintf(bp, sizeof(bp), "%s/config.backup.json", dir);
#endif
        int jn = serialize_config_json(&app->cfg, jbuf, sizeof(jbuf));
        if (jn > 0 && ve_write_file_atomic(bp, jbuf, (size_t)jn)) studio_toast(app, "Saved config.backup.json", 2000.0);
    }
    cy += btn_h + 8;
    if (ui_btn(u, 933, x, cy, bw2, btn_h, "Runtime / Logs", UI_BTN_SECONDARY, false)) {
        char rdir[1024]; studio_get_runtime_dir(rdir, sizeof(rdir));
        studio_open_path_in_os(rdir);
    }
    if (ui_btn(u, 931, x + bw2 + 8, cy, bw2, btn_h, "Reset Defaults", UI_BTN_DANGER, false)) {
        set_default_config(&app->cfg);
        app->scene_thumbs_ready = false;
        studio_invalidate_thumbs(app);
        studio_mark_dirty(app, true);
        studio_toast(app, "All settings reset to defaults", 2000.0);
    }
    cy += btn_h + 12;

    int foot_h = 12 + lh_xs + 8 + lh_xs + 12;
    ui_round_rect(u, x, cy, w, foot_h, 10.0f, UCOL_BG_CHROME, 255, UCOL_LINE_SOFT, 255);
    ui_text_ellip(u, UI_FONT_XS, x + 12, cy + 12, w - 24, "M = Move & Size  \xc2\xb7  1-4 = Tabs  \xc2\xb7  Esc = Close", UCOL_TEXT_SUB, 255);
    ui_text_ellip(u, UI_FONT_XS, x + 12, cy + 12 + lh_xs + 8, w - 24, "GlimDesk v" GLIMDESK_VERSION " \xc2\xb7 Native C11 \xc2\xb7 GPLv3 Open Source", UCOL_TEXT_DIM, 255);
    cy += foot_h + 14;
    return cy - y + 12;
}

/* ==================== FULL FRAME RENDERER ==================== */

static void studio_render_frame(UiCtx *u, StudioApp *app, double t) {
    /* Sync user's live UI Font, Text Size, Scale, Accent & High Contrast preferences */
    u->font_family   = app->cfg.ui_font;
    u->font_large    = app->cfg.ui_text_size;
    u->ui_size       = app->cfg.ui_scale;
    u->ui_accent_idx = app->cfg.ui_accent;
    u->high_contrast = app->cfg.ui_high_contrast;

    if (t - app->last_status_poll_ms >= 1200.0) {
        app->last_status_poll_ms = t;
        long dpid = studio_get_daemon_pid();
        if (dpid <= 0 && app->wp_pid > 0 && studio_pid_alive(app->wp_pid)) {
            dpid = app->wp_pid;
            studio_write_daemon_state(dpid);
        }
        app->wp_pid = dpid;
        app->wp_running = (dpid > 0);
    }
    studio_flush_auto_apply(app, t);

    /* When Character Forge is open, render ONLY Forge (zero double-engine waste, zero background flashing!) */
    if (app->forge.open) {
        char saved_id[64] = {0};
        if (forge_draw_modal(u, &app->forge, &app->forge_eng, app->cfg.variant, t, saved_id, sizeof(saved_id))) {
            app->cfg.cat_style = -1;
            snprintf(app->cfg.custom_char_id, sizeof(app->cfg.custom_char_id), "%s", saved_id);
            app->cfg.custom_char_rev++;
            studio_refresh_custom_list(app);
            app->tab = 0;
            app->char_filter = 0;
            studio_mark_dirty(app, true);
            studio_toast(app, "Character saved & synced live!", 2400.0);
        }
        if (app->forge.want_pick_image) {
            app->forge.want_pick_image = false;
            studio_request_image_pick(app, 2);
        }
    } else {
        int bar_h = 60;
        int panel_w = (u->ui_size == 0) ? 384 : ((u->ui_size == 2) ? 468 : 428);
        if (u->font_large) panel_w += 38;
        if (u->w < 1180) panel_w = u->font_large ? 410 : 372;
        if (panel_w > u->w - 520) panel_w = u->w - 520;
        int stage_w = u->w - panel_w;
        int body_h = u->h - bar_h;

        studio_draw_top_bar(u, app);
        studio_draw_stage(u, app, 0, bar_h, stage_w, body_h, t);

        int px = stage_w;
        ui_fill_rect(u, px, bar_h, panel_w, body_h, UCOL_BG_PANEL, 255);
        ui_fill_rect(u, px, bar_h, 1, body_h, UCOL_LINE_SOFT, 255);

        if (!app->picker.open && ui_in_rect(u, px, bar_h, panel_w, body_h) && u->wheel != 0) {
            app->scroll_y[app->tab] -= (float)u->wheel * 42.0f;
        }
        if (app->scroll_y[app->tab] < 0.0f) app->scroll_y[app->tab] = 0.0f;
        if (app->scroll_y[app->tab] > app->scroll_max[app->tab]) app->scroll_y[app->tab] = app->scroll_max[app->tab];

        ui_clip_push(u, px + 1, bar_h, panel_w - 1, body_h);
        int content_x = px + 18;
        int content_w = panel_w - 36;
        int content_y = bar_h + 18 - (int)lrintf(app->scroll_y[app->tab]);
        int content_h = 0;

        if (app->tab == 0)      content_h = studio_draw_tab_characters(u, app, content_x, content_y, content_w, t);
        else if (app->tab == 1) content_h = studio_draw_tab_music(u, app, content_x, content_y, content_w, t);
        else if (app->tab == 2) content_h = studio_draw_tab_backdrop(u, app, content_x, content_y, content_w);
        else                    content_h = studio_draw_tab_settings(u, app, content_x, content_y, content_w);

        float max_sc = (float)(content_h + 24 - body_h);
        app->scroll_max[app->tab] = max_sc > 0.0f ? max_sc : 0.0f;
        if (app->scroll_y[app->tab] > app->scroll_max[app->tab]) app->scroll_y[app->tab] = app->scroll_max[app->tab];

        if (app->scroll_max[app->tab] > 2.0f) {
            float ratio = (float)body_h / (float)(content_h + 24);
            int sb_h = (int)((float)(body_h - 16) * ratio); if (sb_h < 32) sb_h = 32;
            int sb_y = bar_h + 8 + (int)((app->scroll_y[app->tab] / app->scroll_max[app->tab]) * (float)(body_h - 16 - sb_h));
            ui_round_rect(u, px + panel_w - 7, sb_y, 4, sb_h, 2.0f, UCOL_LINE_STRONG, 180, 0, 0);
        }
        ui_clip_pop(u);
    }

    /* Built-in Native File Picker Modal (overlays cleanly over either Studio or Forge!) */
    if (app->picker.open) {
        char picked[1280] = {0};
        if (fp_draw_modal(u, &app->picker, picked, sizeof(picked))) {
            if (app->picker.target == 2) {
                forge_load_image_path(&app->forge, picked);
            } else {
                studio_handle_dropped_file(app, picked);
            }
        }
    }

    if (u->released) u->active_id = 0;
}

/* ==================== HEADLESS SCREENSHOT HELPER FOR VISUAL QA ==================== */

static int run_studio_screenshot_qa(const char *out_prefix) {
    StudioApp *app = (StudioApp *)calloc(1, sizeof(StudioApp));
    if (!app) return 1;
    studio_init(app);
    int w = 1360, h = 820;
    uint32_t *fb = (uint32_t *)malloc((size_t)w * (size_t)h * sizeof(uint32_t));
    UiCtx u;
    memset(&u, 0, sizeof(u));
    u.mx = 480; u.my = 410;

    /* Use clean reproducible default visual config for QA & README showcase shots */
    set_default_config(&app->cfg);
    app->cfg.bg_preset = 1;
    app->cfg.ambient_particles = 0;
    app->cfg.particle_density = 1.0f;
    app->cfg.ui_accent = 0;
    app->wp_running = true;

    for (int i = 0; i < NUM_CAT_STYLES; i++) studio_bake_one_thumb(app, i);
    studio_bake_scene_thumbs(app);

    const char *names[7] = { "iso_emerald_on_violet", "iso_crimson_on_violet", "iso_lime_on_obsidian", "iso_lime_on_crimson", "paint_pro_cat", "paint_pro_large", "behavior_music" };
    for (int k = 0; k < 7; k++) {
        app->forge.open = false;
        app->move_mode = false;
        app->scroll_y[0] = 0.0f;
        app->scroll_y[1] = 0.0f;
        app->scroll_y[2] = 0.0f;
        app->scroll_y[3] = 0.0f;
        app->cfg.bg_image_enabled = false;
        app->cfg.ambient_particles = 0;
        app->cfg.particle_density = 0.95f;
        app->cfg.particle_speed = 0.75f;
        app->cfg.ui_text_size = 0;
        app->cfg.idle_anim = 0;
        u.mx = 480; u.my = 410;
        if (k == 0) {
            app->tab = 0; app->char_filter = 1; app->cfg.cat_style = 0; app->cfg.variant = 4;
            app->cfg.bg_preset = 2; app->cfg.bg_r = 0x1F; app->cfg.bg_g = 0x12; app->cfg.bg_b = 0x38;
            studio_bake_scene_thumbs(app);
            apply_config_to_engine(&app->live_eng, &app->cfg, 5000.0);
        } else if (k == 1) {
            app->tab = 0; app->char_filter = 1; app->cfg.cat_style = 0; app->cfg.variant = 0;
            app->cfg.bg_preset = 2; app->cfg.bg_r = 0x1F; app->cfg.bg_g = 0x12; app->cfg.bg_b = 0x38;
            studio_bake_scene_thumbs(app);
            apply_config_to_engine(&app->live_eng, &app->cfg, 5000.0);
        } else if (k == 2) {
            app->tab = 2; app->cfg.cat_style = 0; app->cfg.variant = 10;
            app->cfg.bg_preset = 0; app->cfg.bg_r = 0x06; app->cfg.bg_g = 0x07; app->cfg.bg_b = 0x0B;
            studio_bake_scene_thumbs(app);
            apply_config_to_engine(&app->live_eng, &app->cfg, 5000.0);
        } else if (k == 3) {
            app->tab = 2; app->cfg.cat_style = 0; app->cfg.variant = 10;
            app->cfg.bg_preset = 0; app->cfg.bg_r = 0x2E; app->cfg.bg_g = 0x11; app->cfg.bg_b = 0x1A;
            studio_bake_scene_thumbs(app);
            apply_config_to_engine(&app->live_eng, &app->cfg, 5000.0);
        } else if (k == 4) {
            /* Pro Paint Studio with built-in Creature #1 loaded + artist highlights & crown sketch */
            forge_open_builtin_style(&app->forge, 0, 10);
            app->forge.mode = 2;
            app->forge.show_guide = false;
            forge_load_builtin_to_paint(&app->forge, &app->forge_eng, 0, 10);
            app->forge.sym_mode = 1;
            app->forge.brush_rad = 2.6f;
            app->forge.brush_opacity = 0.92f;
            forge_set_paint_rgb(&app->forge, 0xFACC15u);
            /* Sketch a crisp golden crown on top of Creature #1 using Line tool + H symmetry! */
            forge_commit_shape(&app->forge, 52, 16, 64, 10, FTOOL_LINE, false);
            forge_commit_shape(&app->forge, 48, 22, 52, 16, FTOOL_LINE, false);
            forge_commit_shape(&app->forge, 48, 22, 64, 22, FTOOL_LINE, false);
            forge_set_paint_rgb(&app->forge, 0x38BDF8u);
            app->forge.brush_tool = FTOOL_BRUSH;
            app->forge.brush_rad = 3.5f;
            u.mx = 620; u.my = 360;
        } else if (k == 5) {
            /* Pro Paint Studio in Text Size = Large with original hand-drawn character + Auto Outline + Shade */
            app->cfg.ui_text_size = 1;
            forge_open_builtin_style(&app->forge, 0, 10);
            app->forge.mode = 2;
            app->forge.color_mode = 1;
            app->forge.show_guide = false;
            app->forge.left_scroll = 140.0f;
            memset(app->forge.paint_cells, 0, sizeof(app->forge.paint_cells));
            app->forge.sym_mode = 1;
            app->forge.shape_filled = true;
            forge_set_paint_rgb(&app->forge, 0xA855F7u);
            forge_commit_shape(&app->forge, 36, 22, 92, 72, FTOOL_OVAL, false);
            forge_set_paint_rgb(&app->forge, 0x38BDF8u);
            app->forge.brush_rad = 4.0f;
            forge_stroke_segment(&app->forge, 44.0f, 34.0f, 32.0f, 12.0f, FTOOL_BRUSH);
            forge_stroke_segment(&app->forge, 32.0f, 12.0f, 54.0f, 26.0f, FTOOL_BRUSH);
            app->forge.paint_color_alt = 0xE2E8F0u;
            forge_canvas_auto_outline(&app->forge);
            app->forge.eye_count = 2;
            app->forge.eye_shape = 4;
            app->forge.paint_grid = true;
            app->forge.brush_tool = FTOOL_SHADE;
            u.mx = 650; u.my = 400;
        } else if (k == 6) {
            /* Fresh GlimDesk v0.5.0 Behavior -> Music showcase screenshot */
            app->tab = 1; app->behavior_sub = 0;
            app->cfg.cat_style = 0; app->cfg.variant = 6; /* Warm Ember cat */
            app->cfg.bg_preset = 4; /* Starfield */
            app->cfg.bg_r = 0x06; app->cfg.bg_g = 0x07; app->cfg.bg_b = 0x0B;
            app->cfg.vibe_style = 1; app->cfg.music_sensitivity = 1.65f;
            app->cfg.music_reactive = true; app->cfg.music_glow = true;
            g_audio_vibe.active = 1; g_audio_vibe.music_state = 2; g_audio_vibe.level = 0.74f;
            g_audio_vibe.bass = 0.78f; g_audio_vibe.mid = 0.56f; g_audio_vibe.treble = 0.45f;
            g_audio_vibe.beat = 0.82f; g_audio_vibe.bpm = 124.0f; g_audio_vibe.mood = 2;
            snprintf(g_audio_vibe.track, sizeof(g_audio_vibe.track), "Daft Punk - Instant Crush");
            for (int b = 0; b < 24; b++) {
                float f = (float)b / 23.0f;
                float env = (b < 8) ? 0.80f : ((b < 16) ? 0.62f : 0.48f);
                app->eq_bars[b] = clamp01(env * (0.68f + 0.32f * sinf(f * 13.0f + 1.2f)));
            }
            apply_config_to_engine(&app->live_eng, &app->cfg, 5000.0);
        }
        for (int f = 0; f < 6; f++) {
            ui_begin(&u, fb, w, h);
            u.now_ms = 5000.0 + f * 16.0;
            studio_render_frame(&u, app, u.now_ms);
        }
        char path[1024];
        snprintf(path, sizeof(path), "%s_%s.ppm", out_prefix, names[k]);
        FILE *fp = ve_fopen(path, "wb");
        if (fp) {
            fprintf(fp, "P6\n%d %d\n255\n", w, h);
            for (int i = 0; i < w * h; i++) {
                uint32_t px = fb[i];
                uint8_t rgb[3] = { (uint8_t)((px >> 16) & 255), (uint8_t)((px >> 8) & 255), (uint8_t)(px & 255) };
                fwrite(rgb, 1, 3, fp);
            }
            fclose(fp);
        }
    }
    /* Full 45-character contact sheet (9 rows x 5 cols: 15 Creatures + 15 Mecha + 15 Cosmic) */
    {
        int cols = 5, rows = 9, tw = THUMB_W, th = THUMB_H, pad = 6;
        int sw = cols * (tw + pad) + pad, sh = rows * (th + pad) + pad;
        uint32_t *sheet = (uint32_t *)calloc((size_t)sw * (size_t)sh, sizeof(uint32_t));
        if (sheet) {
            for (int i = 0; i < sw * sh; i++) sheet[i] = 0xFF0A0D14u;
            for (int s = 0; s < NUM_CAT_STYLES; s++) {
                app->cfg.variant = (s < 15) ? 10 : ((s < 30) ? 2 : 5);
                studio_bake_one_thumb(app, s);
                int ox = pad + (s % cols) * (tw + pad);
                int oy = pad + (s / cols) * (th + pad);
                for (int yy = 0; yy < th; yy++) {
                    memcpy(sheet + (size_t)(oy + yy) * (size_t)sw + (size_t)ox,
                           app->thumbs[s] + (size_t)yy * (size_t)tw, (size_t)tw * sizeof(uint32_t));
                }
            }
            char spath[1024];
            snprintf(spath, sizeof(spath), "%s_all45.ppm", out_prefix);
            FILE *fp = ve_fopen(spath, "wb");
            if (fp) {
                fprintf(fp, "P6\n%d %d\n255\n", sw, sh);
                for (int i = 0; i < sw * sh; i++) {
                    uint32_t px = sheet[i];
                    uint8_t rgb[3] = { (uint8_t)((px >> 16) & 255), (uint8_t)((px >> 8) & 255), (uint8_t)(px & 255) };
                    fwrite(rgb, 1, 3, fp);
                }
                fclose(fp);
            }
            free(sheet);
        }
    }
    free(fb);
    studio_free(app);
    free(app);
    return 0;
}

/* ==================== NATIVE OS WINDOW BACKENDS (WIN32 & LINUX X11) ==================== */

#ifdef _WIN32

typedef struct {
    StudioApp *app;
    UiCtx ui;
    HWND hwnd;
    HDC memdc;
    HBITMAP hbmp;
    HGDIOBJ old_bmp;
    uint32_t *fb;
    int w, h;
    double last_click_ms;
    int last_click_x, last_click_y;
    bool running;
} WinStudioHost;

static void win_studio_resize_dib(WinStudioHost *host, int nw, int nh) {
    if (nw < 640) nw = 640;
    if (nh < 480) nh = 480;
    if (host->fb && host->w == nw && host->h == nh) return;
    if (host->old_bmp && host->memdc) SelectObject(host->memdc, host->old_bmp);
    if (host->hbmp) DeleteObject(host->hbmp);
    if (!host->memdc) {
        HDC sdc = GetDC(host->hwnd);
        host->memdc = CreateCompatibleDC(sdc);
        ReleaseDC(host->hwnd, sdc);
    }
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nw;
    bmi.bmiHeader.biHeight = -nh;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    host->hbmp = CreateDIBSection(host->memdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    host->old_bmp = host->hbmp ? SelectObject(host->memdc, host->hbmp) : NULL;
    host->fb = (uint32_t *)bits;
    host->w = nw;
    host->h = nh;
}

static LRESULT CALLBACK win_studio_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WinStudioHost *h = (WinStudioHost *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_GETMINMAXINFO) {
        MINMAXINFO *mmi = (MINMAXINFO *)lp;
        mmi->ptMinTrackSize.x = 1000;
        mmi->ptMinTrackSize.y = 660;
        return 0;
    }
    if (!h) return DefWindowProcW(hwnd, msg, wp, lp);

    switch (msg) {
        case WM_SIZE: {
            int nw = LOWORD(lp), nh = HIWORD(lp);
            if (nw > 100 && nh > 100) win_studio_resize_dib(h, nw, nh);
            return 0;
        }
        case WM_MOUSEMOVE:
            h->ui.mx = (int)(short)LOWORD(lp);
            h->ui.my = (int)(short)HIWORD(lp);
            return 0;
        case WM_LBUTTONDOWN: {
            SetCapture(hwnd);
            h->ui.mx = (int)(short)LOWORD(lp);
            h->ui.my = (int)(short)HIWORD(lp);
            h->ui.down = true;
            h->ui.pressed = true;
            double now = now_ms();
            if (now - h->last_click_ms < 360.0 &&
                abs(h->ui.mx - h->last_click_x) < 8 && abs(h->ui.my - h->last_click_y) < 8) {
                h->ui.double_clicked = true;
            }
            h->last_click_ms = now; h->last_click_x = h->ui.mx; h->last_click_y = h->ui.my;
            return 0;
        }
        case WM_LBUTTONUP:
            ReleaseCapture();
            h->ui.mx = (int)(short)LOWORD(lp);
            h->ui.my = (int)(short)HIWORD(lp);
            h->ui.down = false;
            h->ui.released = true;
            return 0;
        case WM_RBUTTONDOWN:
            h->ui.mx = (int)(short)LOWORD(lp);
            h->ui.my = (int)(short)HIWORD(lp);
            h->ui.rmb_pressed = true;
            h->ui.rmb_down = true;
            return 0;
        case WM_RBUTTONUP:
            h->ui.rmb_down = false;
            return 0;
        case WM_MBUTTONDOWN:
            SetCapture(hwnd);
            h->ui.mx = (int)(short)LOWORD(lp);
            h->ui.my = (int)(short)HIWORD(lp);
            h->ui.mmb_down = true;
            return 0;
        case WM_MBUTTONUP:
            ReleaseCapture();
            h->ui.mmb_down = false;
            return 0;
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wp);
            h->ui.wheel += (delta > 0 ? 1 : (delta < 0 ? -1 : 0));
            return 0;
        }
        case WM_KEYDOWN: {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            if (ctrl && wp == 'Z') {
                if (shift) h->ui.key_redo = true;
                else h->ui.key_undo = true;
            } else if (ctrl && wp == 'Y') {
                h->ui.key_redo = true;
            } else if (wp == VK_ESCAPE) {
                h->app->picker.open = false; h->app->move_mode = false; h->app->forge.open = false;
            } else if (h->app->forge.open && !ctrl) {
                if (wp == VK_OEM_4) h->ui.key_char = '[';
                else if (wp == VK_OEM_6) h->ui.key_char = ']';
                else if (wp >= 'A' && wp <= 'Z') h->ui.key_char = (int)wp;
                else if (wp >= '0' && wp <= '9') h->ui.key_char = (int)wp;
            } else if (!h->app->forge.open && !ctrl) {
                if (wp == 'M') h->app->move_mode = !h->app->move_mode;
                else if (wp >= '1' && wp <= '4') h->app->tab = (int)(wp - '1');
            }
            return 0;
        }
        case WM_DROPFILES: {
            HDROP hdrop = (HDROP)wp;
            wchar_t wpath[1024] = {0};
            if (DragQueryFileW(hdrop, 0, wpath, 1024) > 0) {
                char u8[1024];
                ve_wide_to_utf8(wpath, u8, sizeof(u8));
                studio_handle_dropped_file(h->app, u8);
            }
            DragFinish(hdrop);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT) {
                LPCSTR cid = IDC_ARROW;
                if (h->ui.cursor == UI_CURSOR_HAND) cid = IDC_HAND;
                else if (h->ui.cursor == UI_CURSOR_MOVE) cid = IDC_SIZEALL;
                else if (h->ui.cursor == UI_CURSOR_CROSS) cid = IDC_CROSS;
                else if (h->ui.cursor == UI_CURSOR_NWSE) cid = IDC_SIZENWSE;
                SetCursor(LoadCursorA(NULL, cid));
                return TRUE;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (h->memdc && h->fb) BitBlt(dc, 0, 0, h->w, h->h, h->memdc, 0, 0, SRCCOPY);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CLOSE:
        case WM_DESTROY:
            h->running = false;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int run_studio_gui_native(void) {
    enable_win_dpi_awareness();
    StudioApp *app = (StudioApp *)calloc(1, sizeof(StudioApp));
    if (!app) return 1;
    studio_init(app);

    WinStudioHost host;
    memset(&host, 0, sizeof(host));
    host.app = app;
    host.running = true;

    HINSTANCE hInst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = 0; /* zero flicker on resize */
    wc.lpfnWndProc = win_studio_wndproc;
    wc.hInstance = hInst;
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                 GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = L"GlimDeskNativeStudio";
    RegisterClassExW(&wc);

    int init_w = 1360, init_h = 820;
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    if (init_w > sw - 40) init_w = sw - 40;
    if (init_h > sh - 60) init_h = sh - 60;
    RECT rc = { 0, 0, init_w, init_h };
    AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
    int win_w = rc.right - rc.left, win_h = rc.bottom - rc.top;
    int wx = (sw - win_w) / 2; if (wx < 10) wx = 10;
    int wy = (sh - win_h) / 2; if (wy < 10) wy = 10;

    host.hwnd = CreateWindowExW(
        WS_EX_ACCEPTFILES, wc.lpszClassName, L"GlimDesk",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        wx, wy, win_w, win_h, NULL, NULL, hInst, NULL);
    if (!host.hwnd) { studio_free(app); free(app); return 1; }

    HMODULE hdwm = LoadLibraryW(L"dwmapi.dll");
    if (hdwm) {
        typedef HRESULT (WINAPI *DwmSetAttrFn)(HWND, DWORD, LPCVOID, DWORD);
        DwmSetAttrFn fn = (DwmSetAttrFn)GetProcAddress(hdwm, "DwmSetWindowAttribute");
        if (fn) {
            BOOL dark = TRUE;
            fn(host.hwnd, 20, &dark, sizeof(dark));
            COLORREF cap_col = RGB(12, 14, 20);
            fn(host.hwnd, 35, &cap_col, sizeof(cap_col));
        }
        FreeLibrary(hdwm);
    }

    SetWindowLongPtrW(host.hwnd, GWLP_USERDATA, (LONG_PTR)&host);
    RECT crc; GetClientRect(host.hwnd, &crc);
    win_studio_resize_dib(&host, crc.right - crc.left, crc.bottom - crc.top);
    ShowWindow(host.hwnd, SW_SHOW);
    UpdateWindow(host.hwnd);

    MSG msg;
    while (host.running && !app->quit_requested) {
        double t0 = now_ms();
        host.ui.pressed = false;
        host.ui.released = false;
        host.ui.rmb_pressed = false;
        host.ui.double_clicked = false;
        host.ui.key_undo = false;
        host.ui.key_redo = false;
        host.ui.key_char = 0;
        host.ui.wheel = 0;
        host.ui.shift_down = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        host.ui.ctrl_down  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) host.running = false;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!host.running) break;

        if (!IsIconic(host.hwnd) && host.fb && host.w > 0 && host.h > 0) {
            ui_begin(&host.ui, host.fb, host.w, host.h);
            host.ui.now_ms = t0;
            studio_render_frame(&host.ui, app, t0);
            HDC dc = GetDC(host.hwnd);
            if (dc) {
                BitBlt(dc, 0, 0, host.w, host.h, host.memdc, 0, 0, SRCCOPY);
                ReleaseDC(host.hwnd, dc);
                GdiFlush();
            }
        }
        double el = now_ms() - t0;
        if (el < 16.0) sleep_ms(16.0 - el);
    }

    if (app->dirty_cfg && app->auto_apply) studio_commit_to_desktop(app);
    if (host.old_bmp && host.memdc) SelectObject(host.memdc, host.old_bmp);
    if (host.hbmp) DeleteObject(host.hbmp);
    if (host.memdc) DeleteDC(host.memdc);
    DestroyWindow(host.hwnd);
    studio_free(app);
    free(app);
    return 0;
}

#else /* ==================== LINUX TRUE DOUBLE-BUFFERED X11 MIT-SHM STUDIO ==================== */

typedef struct {
    Display *dpy;
    int screen;
    Window win;
    GC gc;
    XImage *ximg;
    XShmSegmentInfo shminfo;
    bool use_shm;
    uint32_t *back_fb; /* private double buffer — X server NEVER sees half-drawn frames! */
    int w, h;
    Cursor cursors[5];
    int cur_cursor;
} LinuxStudioX11;

static void x11_studio_alloc_fb(LinuxStudioX11 *x, int nw, int nh) {
    if (nw < 320) nw = 320;
    if (nh < 240) nh = 240;
    if (x->ximg && x->back_fb && x->w == nw && x->h == nh) return;
    XSync(x->dpy, False);
    if (x->use_shm && x->ximg) {
        XShmDetach(x->dpy, &x->shminfo);
        XDestroyImage(x->ximg);
        shmdt(x->shminfo.shmaddr);
        x->ximg = NULL; x->use_shm = false;
    } else if (x->ximg) {
        XDestroyImage(x->ximg);
        x->ximg = NULL;
    }
    free(x->back_fb);
    x->back_fb = (uint32_t *)calloc((size_t)nw * (size_t)nh, sizeof(uint32_t));
    x->w = nw; x->h = nh;

    if (XShmQueryExtension(x->dpy)) {
        x->ximg = XShmCreateImage(x->dpy, DefaultVisual(x->dpy, x->screen),
                                  (unsigned int)DefaultDepth(x->dpy, x->screen),
                                  ZPixmap, NULL, &x->shminfo, (unsigned int)nw, (unsigned int)nh);
        if (x->ximg) {
            x->shminfo.shmid = shmget(IPC_PRIVATE, (size_t)x->ximg->bytes_per_line * (size_t)nh, IPC_CREAT | 0600);
            if (x->shminfo.shmid >= 0) {
                x->shminfo.shmaddr = x->ximg->data = (char *)shmat(x->shminfo.shmid, NULL, 0);
                x->shminfo.readOnly = False;
                if (x->shminfo.shmaddr != (char *)-1 && XShmAttach(x->dpy, &x->shminfo)) {
                    XSync(x->dpy, False);
                    shmctl(x->shminfo.shmid, IPC_RMID, NULL);
                    x->use_shm = true;
                    return;
                }
            }
            XDestroyImage(x->ximg);
            x->ximg = NULL;
        }
    }
    uint32_t *front = (uint32_t *)calloc((size_t)nw * (size_t)nh, sizeof(uint32_t));
    x->ximg = XCreateImage(x->dpy, DefaultVisual(x->dpy, x->screen),
                           (unsigned int)DefaultDepth(x->dpy, x->screen),
                           ZPixmap, 0, (char *)front, (unsigned int)nw, (unsigned int)nh, 32, 0);
}

static void x11_studio_present(LinuxStudioX11 *x) {
    if (!x->ximg || !x->back_fb) return;
    /* Wait for X server to finish reading previous SHM frame BEFORE copying new completed frame -> ZERO BLACK FLASH! */
    XSync(x->dpy, False);
    memcpy(x->ximg->data, x->back_fb, (size_t)x->w * (size_t)x->h * sizeof(uint32_t));
    if (x->use_shm) {
        XShmPutImage(x->dpy, x->win, x->gc, x->ximg, 0, 0, 0, 0, (unsigned int)x->w, (unsigned int)x->h, False);
    } else {
        XPutImage(x->dpy, x->win, x->gc, x->ximg, 0, 0, 0, 0, (unsigned int)x->w, (unsigned int)x->h);
    }
    XFlush(x->dpy);
}

static int run_studio_gui_native(void) {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "GlimDesk: cannot open X11 display\n"); return 1; }
    StudioApp *app = (StudioApp *)calloc(1, sizeof(StudioApp));
    if (!app) { XCloseDisplay(dpy); return 1; }
    studio_init(app);

    LinuxStudioX11 x;
    memset(&x, 0, sizeof(x));
    x.dpy = dpy;
    x.screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, x.screen);
    int sw = DisplayWidth(dpy, x.screen), sh = DisplayHeight(dpy, x.screen);
    int init_w = 1360, init_h = 820;
    if (init_w > sw - 40) init_w = sw - 40;
    if (init_h > sh - 60) init_h = sh - 60;

    /* background_pixmap = None + NorthWestGravity prevents X11 from EVER flashing black on expose/resize! */
    XSetWindowAttributes swa;
    memset(&swa, 0, sizeof(swa));
    swa.background_pixmap = None;
    swa.bit_gravity = NorthWestGravity;
    swa.event_mask = ExposureMask | StructureNotifyMask | KeyPressMask | KeyReleaseMask |
                     ButtonPressMask | ButtonReleaseMask | PointerMotionMask;

    x.win = XCreateWindow(dpy, root, (sw - init_w) / 2, (sh - init_h) / 2,
                          (unsigned int)init_w, (unsigned int)init_h, 0,
                          DefaultDepth(dpy, x.screen), InputOutput, DefaultVisual(dpy, x.screen),
                          CWBackPixmap | CWBitGravity | CWEventMask, &swa);

    XStoreName(dpy, x.win, "GlimDesk");
    XClassHint ch = { (char *)"GlimDesk", (char *)"GlimDesk" };
    XSetClassHint(dpy, x.win, &ch);

    XSizeHints *shints = XAllocSizeHints();
    if (shints) {
        shints->flags = PMinSize;
        shints->min_width = 960;
        shints->min_height = 620;
        XSetWMNormalHints(dpy, x.win, shints);
        XFree(shints);
    }

    Atom a_icon = XInternAtom(dpy, "_NET_WM_ICON", False);
    unsigned long icon_prop[2 + 1024];
    icon_prop[0] = 32; icon_prop[1] = 32;
    for (int i = 0; i < 1024; i++) icon_prop[2 + i] = (unsigned long)VE_ICON_32[i];
    XChangeProperty(dpy, x.win, a_icon, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)icon_prop, 2 + 1024);

    Atom a_del = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, x.win, &a_del, 1);

    x.cursors[UI_CURSOR_DEFAULT] = XCreateFontCursor(dpy, XC_left_ptr);
    x.cursors[UI_CURSOR_HAND]    = XCreateFontCursor(dpy, XC_hand2);
    x.cursors[UI_CURSOR_MOVE]    = XCreateFontCursor(dpy, XC_fleur);
    x.cursors[UI_CURSOR_CROSS]   = XCreateFontCursor(dpy, XC_crosshair);
    x.cursors[UI_CURSOR_NWSE]    = XCreateFontCursor(dpy, XC_bottom_right_corner);
    x.cur_cursor = -1;

    x.gc = XCreateGC(dpy, x.win, 0, NULL);
    x11_studio_alloc_fb(&x, init_w, init_h);

    /* Render first complete frame BEFORE mapping window so initial open never flashes black! */
    UiCtx u;
    memset(&u, 0, sizeof(u));
    u.mx = init_w / 3; u.my = init_h / 2;
    ui_begin(&u, x.back_fb, x.w, x.h);
    u.now_ms = now_ms();
    studio_render_frame(&u, app, u.now_ms);
    memcpy(x.ximg->data, x.back_fb, (size_t)x.w * (size_t)x.h * sizeof(uint32_t));

    XMapWindow(dpy, x.win);
    x11_studio_present(&x);

    bool running = true;
    double last_click_ms = 0.0;
    int last_cx = 0, last_cy = 0;

    while (running && !app->quit_requested) {
        double t0 = now_ms();
        u.pressed = false;
        u.released = false;
        u.rmb_pressed = false;
        u.double_clicked = false;
        u.key_undo = false;
        u.key_redo = false;
        u.key_char = 0;
        u.wheel = 0;

        while (XPending(dpy) > 0) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == a_del) {
                running = false;
            } else if (ev.type == ConfigureNotify) {
                if (ev.xconfigure.width != x.w || ev.xconfigure.height != x.h) {
                    x11_studio_alloc_fb(&x, ev.xconfigure.width, ev.xconfigure.height);
                }
            } else if (ev.type == Expose && ev.xexpose.count == 0) {
                if (x.use_shm) XShmPutImage(dpy, x.win, x.gc, x.ximg, 0, 0, 0, 0, (unsigned int)x.w, (unsigned int)x.h, False);
                else XPutImage(dpy, x.win, x.gc, x.ximg, 0, 0, 0, 0, (unsigned int)x.w, (unsigned int)x.h);
                XFlush(dpy);
            } else if (ev.type == MotionNotify) {
                u.mx = ev.xmotion.x; u.my = ev.xmotion.y;
                u.shift_down = (ev.xmotion.state & ShiftMask) != 0;
                u.ctrl_down  = (ev.xmotion.state & ControlMask) != 0;
            } else if (ev.type == ButtonPress) {
                u.mx = ev.xbutton.x; u.my = ev.xbutton.y;
                u.shift_down = (ev.xbutton.state & ShiftMask) != 0;
                u.ctrl_down  = (ev.xbutton.state & ControlMask) != 0;
                if (ev.xbutton.button == Button1) {
                    u.down = true; u.pressed = true;
                    if (t0 - last_click_ms < 360.0 && abs(u.mx - last_cx) < 8 && abs(u.my - last_cy) < 8) u.double_clicked = true;
                    last_click_ms = t0; last_cx = u.mx; last_cy = u.my;
                } else if (ev.xbutton.button == Button2) u.mmb_down = true;
                else if (ev.xbutton.button == Button3) { u.rmb_pressed = true; u.rmb_down = true; }
                else if (ev.xbutton.button == Button4) u.wheel += 1;
                else if (ev.xbutton.button == Button5) u.wheel -= 1;
            } else if (ev.type == ButtonRelease) {
                u.mx = ev.xbutton.x; u.my = ev.xbutton.y;
                if (ev.xbutton.button == Button1) { u.down = false; u.released = true; }
                else if (ev.xbutton.button == Button2) u.mmb_down = false;
                else if (ev.xbutton.button == Button3) u.rmb_down = false;
            } else if (ev.type == KeyRelease) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_Shift_L || ks == XK_Shift_R) u.shift_down = false;
                else if (ks == XK_Control_L || ks == XK_Control_R) u.ctrl_down = false;
            } else if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                bool ctrl  = (ev.xkey.state & ControlMask) != 0;
                bool shift = (ev.xkey.state & ShiftMask) != 0;
                if (ks == XK_Shift_L || ks == XK_Shift_R) u.shift_down = true;
                else if (ks == XK_Control_L || ks == XK_Control_R) u.ctrl_down = true;
                else if (ctrl && (ks == XK_z || ks == XK_Z)) {
                    if (shift) u.key_redo = true;
                    else u.key_undo = true;
                } else if (ctrl && (ks == XK_y || ks == XK_Y)) {
                    u.key_redo = true;
                } else if (ks == XK_Escape) {
                    if (app->picker.open) app->picker.open = false;
                    else if (app->forge.open) app->forge.open = false;
                    else app->move_mode = false;
                } else if (app->forge.open && !app->picker.open && !ctrl) {
                    if (ks == XK_bracketleft) u.key_char = '[';
                    else if (ks == XK_bracketright) u.key_char = ']';
                    else if (ks >= XK_a && ks <= XK_z) u.key_char = (int)('A' + (ks - XK_a));
                    else if (ks >= XK_A && ks <= XK_Z) u.key_char = (int)ks;
                    else if (ks >= XK_0 && ks <= XK_9) u.key_char = (int)ks;
                } else if (!app->forge.open && !app->picker.open && !ctrl) {
                    if (ks == XK_m || ks == XK_M) app->move_mode = !app->move_mode;
                    else if (ks >= XK_1 && ks <= XK_4) app->tab = (int)(ks - XK_1);
                }
            }
        }
        if (!running) break;

        if (x.back_fb && x.w > 0 && x.h > 0) {
            ui_begin(&u, x.back_fb, x.w, x.h);
            u.now_ms = t0;
            studio_render_frame(&u, app, t0);
            if (u.cursor != x.cur_cursor && u.cursor >= 0 && u.cursor < 5) {
                XDefineCursor(dpy, x.win, x.cursors[u.cursor]);
                x.cur_cursor = u.cursor;
            }
            x11_studio_present(&x);
        }

        double el = now_ms() - t0;
        double budget = 22.0; /* ~45 FPS smooth UI, keeps CPU ultra-low on laptops */
        if (el < budget) sleep_ms(budget - el);
    }

    if (app->dirty_cfg && app->auto_apply) studio_commit_to_desktop(app);
    XSync(dpy, False);
    if (x.use_shm && x.ximg) {
        XShmDetach(dpy, &x.shminfo);
        XDestroyImage(x.ximg);
        shmdt(x.shminfo.shmaddr);
    } else if (x.ximg) {
        XDestroyImage(x.ximg);
    }
    free(x.back_fb);
    for (int i = 0; i < 5; i++) XFreeCursor(dpy, x.cursors[i]);
    XFreeGC(dpy, x.gc);
    XDestroyWindow(dpy, x.win);
    XCloseDisplay(dpy);
    studio_free(app);
    free(app);
    return 0;
}
#endif

#endif /* GLIMDESK_STUDIO_H */
