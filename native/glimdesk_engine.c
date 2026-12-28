/*
 * GlimDesk — Native C11 Rendering Engine (Linux X11 + Windows WorkerW)
 * Zero browser overhead: ~1-4% CPU, ~12 MB RAM, buttery 60 FPS cursor tracking.
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define CINTERFACE
#include <windows.h>
#include <share.h>
#include <shellapi.h>
#include <commdlg.h>
#include <winhttp.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#else
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/keysym.h>
#include <X11/extensions/XShm.h>
#include <X11/extensions/shape.h>
#endif

#include "glimdesk_assets.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_GIF
#define STBI_ONLY_TGA
#include "stb_image.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define COLS 192
#define ROWS 100
#define EYE_W (COLS * VE_GW) /* 1152 */
#define EYE_H (ROWS * VE_GH) /* 700  */
#define ATLAS_SIZE 640
#define LEVELS 24
#define HUES 9
#define MAX_REGIONS 3
#define TILE_STRIDE (VE_GW * VE_GH)
#define MAX_TILES (MAX_REGIONS * VE_NUM_CHARS * HUES * LEVELS)

#define NUM_EYES 11
#define NUM_CAT_STYLES 45
#define GLIMDESK_VERSION "0.5.0"
#define GLIMDESK_GITHUB_REPO "Tuxler2/GlimDesk"

static const char *EYE_NAMES[NUM_EYES] = {
    "carmine", "tawny", "prism", "hazel", "verdigris",
    "vesper", "cinder", "nacre", "glacier", "solstice", "cat"
};

static const char *CAT_STYLE_NAMES[NUM_CAT_STYLES] = {
    /* 0..14: Creatures (15 — 5 Felines + 10 Diverse Beasts) */
    "tabby", "lynx", "siamese", "kawaii", "panther",
    "creature_kitsune", "creature_owl", "creature_dragon", "creature_wolf", "creature_bunny",
    "creature_bat", "creature_panda", "creature_moth", "creature_frog", "creature_axolotl",
    /* 15..29: Mecha (15 — Genuinely Unique Robots, Helmets, Drones & Machines) */
    "mecha_crt", "mecha_pulse", "mecha_nova", "mecha_aegis", "mecha_kitsune",
    "mecha_sentinel", "mecha_byte", "mecha_valkyrie", "mecha_visor", "mecha_arcade",
    "mecha_trioptic", "mecha_boombox", "mecha_turret", "mecha_diver", "mecha_prism",
    /* 30..44: Cosmic (15 — Celestial, Elemental & Supernatural Entities) */
    "cosmic_ghost", "cosmic_oni", "cosmic_saturn", "cosmic_moon", "cosmic_eclipse",
    "cosmic_seraph", "cosmic_flame", "cosmic_cloud", "cosmic_crystal", "cosmic_void",
    "cosmic_mask", "cosmic_lantern", "cosmic_wizard", "cosmic_slime", "cosmic_skull"
};

/* Official GlimDesk RGB inks: [variant][region][pale/deep][r/g/b] */
static const float INKS[NUM_EYES][3][2][3] = {
    {{{0}}}, /* 0: carmine uses procedural red/ivory ink */
    {{{242,208,156},{168,90,35}},   {{255,237,146},{194,112,22}},  {{222,196,131},{139,76,45}}},
    {{{203,216,229},{88,104,144}},  {{223,249,255},{45,146,194}},  {{194,208,220},{114,103,148}}},
    {{{248,198,161},{178,100,79}},  {{246,225,172},{149,111,55}},  {{246,230,217},{185,117,112}}},
    {{{199,195,148},{84,109,81}},   {{226,245,175},{56,141,118}},  {{185,209,172},{88,121,102}}},
    {{{187,163,203},{80,67,104}},   {{240,199,251},{141,71,175}},  {{189,178,223},{102,81,111}}},
    {{{232,170,128},{99,55,64}},    {{255,240,157},{237,84,30}},   {{189,139,129},{105,69,74}}},
    {{{232,205,223},{156,115,142}}, {{255,245,224},{214,142,164}}, {{197,225,221},{113,151,146}}},
    {{{183,215,232},{84,111,155}},  {{236,252,255},{86,175,216}},  {{211,226,243},{116,132,168}}},
    {{{227,193,141},{133,96,81}},   {{255,245,170},{213,148,36}},  {{219,196,171},{140,105,87}}},
    {{{228,198,152},{94,62,34}},    {{222,255,134},{52,168,72}},   {{195,225,175},{68,86,56}}},
};

static const float KNOTS[15][3] = {
    {-5,285,285},{65,220,352},{135,176,410},{240,132,475},{340,115,524},
    {460,110,563},{575,119,590},{690,138,611},{810,166,624},{920,205,628},
    {1030,251,621},{1130,308,610},{1210,373,588},{1270,444,559},{1320,513,513}
};

typedef struct {
    bool cat_mode;
    int cat_style; /* 0..11 built-in cats, -1 = custom VGCH character */
    char custom_char_id[64];
    int custom_char_rev;
    int variant;
    uint8_t bg_r, bg_g, bg_b;
    int bg_preset;        /* 0=solid, 1=vignette, 2=aurora, 3=grid, 4=stars, 5=ember */
    int ambient_particles;/* 0=auto, 1=fireflies, 2=stardust, 3=matrix, 4=embers, 5=petals, 6=off */
    float particle_density;/* 0.2..1.5 (default 0.90) */
    float particle_speed;  /* 0.15..2.50 (default 0.75) */
    bool bg_image_enabled;
    bool bg_image_screen; /* false=overlay ("Float on Top"), true=screen ("Hologram Glow") */
    int bg_image_fit;     /* 0=cover, 1=contain, 2=center */
    int bg_image_blur;    /* 0..12 px soft bokeh blur */
    float bg_image_dim;
    int bg_image_rev;
    float zoom;
    float offset_x;
    float offset_y;
    float opacity;
    float brightness;
    float contrast;
    float saturate;
    float hue_rotate;
    bool track_mouse;
    float gaze_sensitivity;
    bool invert_x;
    bool invert_y;
    char click_action[24];
    char right_click_action[24];
    int fps;
    bool pause_when_fullscreen;

    /* Studio UI & font customization */
    int ui_font;          /* 0=sans, 1=mono, 2=serif */
    int ui_text_size;     /* 0=normal (bigger default), 1=large */
    int ui_scale;         /* 0=compact, 1=normal (bigger default), 2=large */
    int ui_accent;        /* 0=lime, 1=sky, 2=violet, 3=amber, 4=rose, 5=white */
    bool ui_high_contrast;

    /* music vibe & living companion */
    bool music_reactive;
    float music_sensitivity;
    bool music_glow;
    bool idle_life;
    int vibe_style;       /* 0=headbob, 1=groove, 2=rave, 3=lofi, 4=aura */
    int personality;      /* 0=cozy, 1=playful, 2=sleepy, 3=hunter, 4=zen */
    int idle_anim;        /* 0=breathing, 1=floating, 2=bounce, 3=sleep, 4=scan, 5=purr */

    /* effects */
    bool lamp, night, heartbeat, orbit, etch, squint, halo, cloudy, sleep_mode, sparkles;

    /* auto events (seconds, 0=off) */
    int tear_sec, ripple_sec, comet_sec, beam_sec, twist_sec;

    /* custom palette */
    bool custom_palette;
    float cp[3][2][3];
} Config;

typedef struct {
    float nx, ny, nz, Y, grain;
} GridCell;

typedef struct {
    double start_ms;
    int index;
    float origin_y;
    bool has_origin;
} TearDrop;

#define MAX_AMBIENT_PARTICLES 84
#define MAX_AMBIENT_STREAKS 2

typedef struct {
    float x, y;      /* normalized 0..1 across full viewport */
    float vx, vy;    /* base drift velocity per second */
    float depth;     /* 0.25..1.0 parallax & scale layer */
    float size;      /* base radius scale */
    float phase;     /* twinkle / sway phase */
    float freq;      /* angular twinkle / flutter rate */
    uint8_t glyph;   /* particle glyph / style index */
} AmbientParticle;

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
    bool active;
} AmbientStreak;

typedef struct {
    bool valid;
    int w, h;
    uint8_t color_mode; /* 0=theme palettes, 1=original RGB */
    uint8_t eye_count;  /* 0, 1, 2 */
    uint8_t eye_shape;  /* 0=round, 1=slit, 2=fierce, 3=cyber, 4=starry */
    uint8_t flags;      /* bit0=whiskers, bit1=beat rim glow */
    float eye_x[2], eye_y[2];
    float eye_w, eye_h, eye_tilt;
    uint8_t *cells;     /* w * h * 6 bytes: r,g,b,alpha,region,lum */
    char loaded_id[64];
    int loaded_rev;
} CustomChar;

typedef struct {
    Config cfg;
    int prev_variant;
    CustomChar cchar;

    uint32_t *tiles; /* MAX_TILES * TILE_STRIDE */
    uint8_t *albedo; /* ATLAS_SIZE * ATLAS_SIZE */
    uint8_t *pigment;
    float upper_margin[COLS];
    float bottom_margin[COLS];
    GridCell grid[COLS * ROWS];
    uint32_t eye_buf[EYE_W * EYE_H];
    uint8_t cell_alpha[COLS * ROWS];

    /* Optional background image (loaded from bg_image.raw beside config.json) */
    char cfg_dir[1024];
    uint8_t *bg_raw_rgb;
    int bg_raw_w, bg_raw_h;
    int bg_loaded_rev;
    uint32_t *bg_scaled;
    int bg_scaled_w, bg_scaled_h;
    float bg_scaled_dim;
    int bg_scaled_preset, bg_scaled_fit, bg_scaled_blur;
    uint8_t bg_scaled_r, bg_scaled_g, bg_scaled_b;
    bool bg_scaled_is_photo;

    /* dynamic animation state */
    float yaw, pitch, vy, vp;
    float target_x, target_y;
    float pupil, pupil_speed;
    double end_dilation, blink_start, next_blink, last_t, last_input, shock;
    float blink_from, release_ms, close_ms, blink_depth;
    float lid_pitch, light_x, light_y, fix_x, fix_y;
    double next_fix;
    float fog, lid;
    float studio_light, studio_dark;
    double ring_t, water_t, comet_t, sweep_t, twist_t;
    double next_auto_tear, next_auto_ripple, next_auto_comet, next_auto_beam, next_auto_twist;

    /* Music vibe & living cat animation state */
    float vibe_lvl, vibe_bass, vibe_mid, vibe_treble, vibe_beat, vibe_phase;
    float bob_y, bob_vy;
    float purr_amt, idle_tilt, idle_tilt_goal;
    double purr_until, beat_test_until, next_idle_life;
    double wink_until, bounce_until, alert_until;
    int wink_side;

    TearDrop tears[5];
    int tear_count;
    int tear_seq;

    /* Full-screen living ambient particles framing the companion */
    AmbientParticle particles[MAX_AMBIENT_PARTICLES];
    AmbientStreak streaks[MAX_AMBIENT_STREAKS];
    bool particles_init;
    float particle_clock;
    float next_streak_sec;
    float cursor_dx, cursor_dy;      /* -1..+1 mouse direction from screen center */
    float part_wind_x, part_wind_y;  /* smoothed directional flow velocity */

    uint32_t rng_state;
} Engine;

static inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline float clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}
static inline float mixf(float a, float b, float t) {
    return a + (b - a) * t;
}
static inline float smoothf(float v) {
    v = clamp01(v);
    return v * v * (3.0f - 2.0f * v);
}

static float frand(Engine *e) {
    uint32_t x = e->rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    e->rng_state = x;
    return (float)(x & 0xFFFFFF) / 16777216.0f;
}

static float hash2(int a, int b) {
    uint32_t v = ((uint32_t)(a + 173) * 1597334677u) ^ ((uint32_t)(b + 79) * 3812015801u);
    v = (v ^ (v >> 16)) * 2246822519u;
    return (float)(v ^ (v >> 13)) / 4294967296.0f;
}

static float noise2(float x, float y) {
    int a = (int)floorf(x);
    int b = (int)floorf(y);
    float u = smoothf(x - (float)a);
    float v = smoothf(y - (float)b);
    return mixf(mixf(hash2(a, b), hash2(a + 1, b), u),
                mixf(hash2(a, b + 1), hash2(a + 1, b + 1), u), v);
}

static double now_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER cnt;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
}

static void sleep_ms(double ms) {
    if (ms <= 0.0) return;
#ifdef _WIN32
    Sleep((DWORD)(ms + 0.5));
#else
    struct timespec ts;
    ts.tv_sec = (time_t)(ms / 1000.0);
    ts.tv_nsec = (long)((ms - (double)ts.tv_sec * 1000.0) * 1e6);
    if (ts.tv_nsec < 0) ts.tv_nsec = 0;
    nanosleep(&ts, NULL);
#endif
}

#include "glimdesk_audio.h"

static float curve_at(float X, int side) {
    int i = 0;
    while (i < 13 && X > KNOTS[i + 1][0]) i++;
    const float *a = KNOTS[i];
    const float *b = KNOTS[i + 1];
    const float *p = KNOTS[i > 0 ? i - 1 : 0];
    const float *q = KNOTS[i + 2 < 15 ? i + 2 : 14];
    float dx = b[0] - a[0];
    float t = clamp01((X - a[0]) / dx);
    float s = t * t;
    return (2*s*t - 3*s + 1) * a[side]
         + (s*t - 2*s + t) * dx * (b[side] - p[side]) / (b[0] - p[0])
         + (-2*s*t + 3*s) * b[side]
         + (s*t - s) * dx * (q[side] - a[side]) / (q[0] - a[0]);
}

/* Pre-bake brightness, contrast, saturation, hue-rotate, and opacity into tile colors,
 * seamlessly anchored to cfg->bg so ink==0 matches the surround bit-for-bit (zero gray seams). */
static void apply_color_filters(const Config *cfg, float ink, float *r, float *g, float *b) {
    float fr = *r / 255.0f;
    float fg = *g / 255.0f;
    float fb = *b / 255.0f;

    /* brightness */
    fr *= cfg->brightness;
    fg *= cfg->brightness;
    fb *= cfg->brightness;

    /* contrast */
    fr = (fr - 0.5f) * cfg->contrast + 0.5f;
    fg = (fg - 0.5f) * cfg->contrast + 0.5f;
    fb = (fb - 0.5f) * cfg->contrast + 0.5f;

    /* saturation */
    if (fabsf(cfg->saturate - 1.0f) > 0.001f) {
        float lum = 0.2126f * fr + 0.7152f * fg + 0.0722f * fb;
        fr = lum + (fr - lum) * cfg->saturate;
        fg = lum + (fg - lum) * cfg->saturate;
        fb = lum + (fb - lum) * cfg->saturate;
    }

    /* hue rotation */
    if (fabsf(cfg->hue_rotate) > 0.5f) {
        float rad = cfg->hue_rotate * (float)(M_PI / 180.0);
        float c = cosf(rad), s = sinf(rad);
        float m00 = 0.213f + c*0.787f - s*0.213f;
        float m01 = 0.715f - c*0.715f - s*0.715f;
        float m02 = 0.072f - c*0.072f + s*0.928f;
        float m10 = 0.213f - c*0.213f + s*0.143f;
        float m11 = 0.715f + c*0.285f + s*0.140f;
        float m12 = 0.072f - c*0.072f - s*0.283f;
        float m20 = 0.213f - c*0.213f - s*0.787f;
        float m21 = 0.715f - c*0.715f + s*0.715f;
        float m22 = 0.072f + c*0.928f + s*0.072f;
        float nr = m00*fr + m01*fg + m02*fb;
        float ng = m10*fr + m11*fg + m12*fb;
        float nb = m20*fr + m21*fg + m22*fb;
        fr = nr; fg = ng; fb = nb;
    }

    fr = clamp01(fr); fg = clamp01(fg); fb = clamp01(fb);

    /* Blend cleanly onto fixed neutral dark ink base (6,7,11) so Backdrop Base Tint NEVER bleeds into the character! */
    float cov = smoothf(ink * 7.5f);
    const float br = 6.0f / 255.0f;
    const float bg = 7.0f / 255.0f;
    const float bb = 11.0f / 255.0f;
    fr = mixf(br, fr, cov);
    fg = mixf(bg, fg, cov);
    fb = mixf(bb, fb, cov);

    *r = clampf(fr * 255.0f, 0.0f, 255.0f);
    *g = clampf(fg * 255.0f, 0.0f, 255.0f);
    *b = clampf(fb * 255.0f, 0.0f, 255.0f);
}

static void rebuild_tiles(Engine *e) {
    const Config *cfg = &e->cfg;
    bool use_pal = (cfg->variant > 0) || cfg->custom_palette;
    int regions = use_pal ? 3 : 1;

    for (int region = 0; region < regions; region++) {
        const float *pale = cfg->custom_palette ? cfg->cp[region][0] : INKS[cfg->variant][region][0];
        const float *deep = cfg->custom_palette ? cfg->cp[region][1] : INKS[cfg->variant][region][1];

        for (int k = 0; k < VE_NUM_CHARS; k++) {
            const uint8_t *mask = VE_CHAR_MASKS[k];
            for (int h = 0; h < HUES; h++) {
                float red = (float)h / (float)(HUES - 1);
                for (int l = 0; l < LEVELS; l++) {
                    float lum = (float)l / (float)(LEVELS - 1);
                    size_t tidx = (size_t)(((region * VE_NUM_CHARS + k) * HUES + h) * LEVELS + l);
                    uint32_t *block = e->tiles + tidx * TILE_STRIDE;

                    for (int p = 0; p < TILE_STRIDE; p++) {
                        float ink = lum * (0.16f + 0.84f * ((float)mask[p] / 255.0f));
                        float r, g, b;
                        if (use_pal) {
                            r = 6.0f + ink * mixf(pale[0], deep[0], red);
                            g = 7.0f + ink * mixf(pale[1], deep[1], red);
                            b = 11.0f + ink * mixf(pale[2], deep[2], red);
                        } else {
                            r = 6.0f + 247.0f * ink;
                            g = 7.0f + (235.0f - 201.0f * red) * ink;
                            b = 11.0f + (225.0f - 187.0f * red) * ink;
                        }
                        apply_color_filters(cfg, ink, &r, &g, &b);
                        /* BGRX little-endian (matches X11 TrueColor & Windows DIB) */
                        block[p] = (0xFFu << 24) | ((uint32_t)(uint8_t)r << 16)
                                 | ((uint32_t)(uint8_t)g << 8) | (uint32_t)(uint8_t)b;
                    }
                }
            }
        }
    }
}

static void rebuild_atlas(Engine *e) {
    int variant = e->cfg.variant;
    bool mechanical = (variant == 2);
    bool human = (variant == 3);
    bool is_cat = (variant == 10);
    float iris_max = is_cat ? 0.555f : 0.452f;

    for (int j = 0; j < ATLAS_SIZE; j++) {
        float v = ((float)j + 0.5f) / (float)ATLAS_SIZE * 2.0f - 1.0f;
        for (int i = 0; i < ATLAS_SIZE; i++) {
            float u = ((float)i + 0.5f) / (float)ATLAS_SIZE * 2.0f - 1.0f;
            float r = hypotf(u, v);
            float a = atan2f(v, u);
            float f = noise2(u * 78.0f, v * 78.0f);
            float m = noise2(u * 10.0f, v * 10.0f);
            float l, h;

            if (r < 0.495f) {
                float rr = r / 0.475f;
                float warp = a + 0.026f * sinf(rr * 8.0f + 3.0f * a) + 0.013f * sinf(13.0f * a + rr * 3.0f);
                float cw = cosf(warp), sw = sinf(warp);
                float sector = noise2(cw * 24.0f, sw * 24.0f);
                float thread = noise2(cw * 91.0f + rr * 2.0f, sw * 91.0f);
                float reach = 0.53f + 0.36f * sector + 0.07f * sinf(a * 11.0f);
                float streak = clamp01((reach - rr) * 10.0f) * clamp01(0.19f + sector * 0.87f + thread * 0.25f);
                l = 0.83f + 0.12f * f - 0.12f * m - 0.29f * streak + 0.09f * thread;
                h = clamp01(streak * 1.24f + 0.07f * f);
                if (rr > 0.953f) { l = 0.07f + 0.06f * f; h = 0.19f; }
            } else {
                float a1 = v + 0.036f * sinf(u * 19.0f + v * 6.0f) + 0.012f * sinf(u * 69.0f + v * 25.0f);
                float stain = clamp01((noise2(u * 8.0f, a1 * 19.0f) - 0.53f) * 3.1f);
                float vessel = clamp01((0.078f - fabsf(sinf(a1 * 34.0f + 2.7f * m))) * 9.0f);
                l = 0.75f + 0.18f * f - 0.26f * stain - 0.31f * vessel;
                h = 0.12f + 0.75f * stain + 0.65f * vessel;
            }

            if (variant && r < iris_max) {
                float wa = a + 0.024f * sinf(r * 22.0f);
                float strand = noise2(92.0f * cosf(wa), 92.0f * sinf(wa));
                float crypt = 0.5f + 0.5f * sinf(47.0f * a + 3.0f * sinf(a * 9.0f) + r * 31.0f);
                l = clamp01(0.24f + 0.43f * strand + 0.20f * crypt + 0.21f * f);
                h = clamp01(0.24f + 0.70f * (1.0f - strand) + 0.12f * m);
                if (mechanical) {
                    bool tick = cosf(a * 72.0f) > 0.52f;
                    if (fabsf(r - 0.327f) < 0.006f || fabsf(r - 0.418f) < 0.006f) l = 0.93f;
                    if (r > 0.37f && r < 0.405f && tick) l *= 0.32f;
                }
                if (is_cat) {
                    float cwa = a + 0.018f * sinf(r * 18.0f);
                    float fine = noise2(135.0f * cosf(cwa), 135.0f * sinf(cwa));
                    float spokes = 0.5f + 0.5f * sinf(62.0f * a + 2.2f * sinf(a * 11.0f) + r * 12.0f);
                    float dr = (r - 0.19f) / 0.11f;
                    float inner_ring = expf(-(dr * dr));
                    float outer_limb = smoothf((r - 0.480f) / 0.062f);
                    l = clamp01((0.24f + 0.48f * fine + 0.28f * spokes + 0.26f * inner_ring + 0.08f * f) * (1.0f - 0.88f * outer_limb));
                    h = clamp01(0.14f + 0.50f * (1.0f - fine) + 0.38f * outer_limb - 0.40f * inner_ring);
                } else if (variant >= 4) {
                    float detail = 0.0f;
                    switch (variant - 4) {
                        case 0: detail = sinf(13*a + 5*sinf(29*r) + 2*sinf(8*a)); break;
                        case 1: detail = cosf(5*a + 19*r) * cosf(10*a - 16*r); break;
                        case 2: detail = cosf(9*a + 8*noise2(u*12, v*12) + r*9); break;
                        case 3: detail = sinf(70*r + 4*sinf(3*a + 9*r)); break;
                        case 4: detail = cosf(6*a) * cosf(54*(r + 0.07f*cosf(6*a))); break;
                        default: detail = cosf(18*a + 5*r) * sinf(38*r); break;
                    }
                    l = clamp01(0.17f + 0.49f * strand + 0.24f * (detail + 1.0f) + 0.10f * f);
                    h = clamp01(0.60f - 0.38f * detail + 0.24f * (1.0f - strand));
                }
                if (human) {
                    l *= 0.75f + 0.25f * smoothf((r - 0.19f) / 0.10f);
                    h = clamp01(h + 0.12f * sinf(r * 19.0f));
                }
            }
            size_t idx = (size_t)i + (size_t)j * ATLAS_SIZE;
            e->albedo[idx] = (uint8_t)(clamp01(l) * 255.0f);
            e->pigment[idx] = (uint8_t)(clamp01(h) * 255.0f);
        }
    }
}

static float blink_amount(const Engine *e, double t) {
    double age = t - e->blink_start;
    if (age < 0.0) return 0.0f;
    if (age < e->close_ms) return mixf(e->blink_from, e->blink_depth, smoothf((float)(age / e->close_ms)));
    double elapsed = age - e->close_ms - 23.0;
    if (elapsed <= 0.0) return e->blink_depth;
    if (elapsed >= e->release_ms) return 0.0f;
    float u = (float)(elapsed / e->release_ms);
    float om = 1.0f - smoothf(u);
    float s = sinf((float)M_PI * u);
    return e->blink_depth * (om * om - 0.085f * s * s);
}

static void trigger_blink(Engine *e, double t, bool natural) {
    e->blink_from = blink_amount(e, t);
    e->blink_start = t;
    e->close_ms = natural ? 76.0f + frand(e) * 12.0f : 82.0f;
    e->release_ms = natural ? 218.0f + frand(e) * 46.0f : 285.0f;
    e->blink_depth = natural ? 0.94f + frand(e) * 0.06f : 1.0f;
    e->next_blink = t + 3350.0 + (double)frand(e) * 4350.0;
}

static void add_tear(Engine *e, double t) {
    if (e->tear_count >= 5) {
        memmove(&e->tears[0], &e->tears[1], sizeof(TearDrop) * 4);
        e->tear_count = 4;
    }
    TearDrop *td = &e->tears[e->tear_count++];
    td->start_ms = t;
    td->index = (e->tear_seq++) % 5;
    td->origin_y = 0.0f;
    td->has_origin = false;
}

static void trigger_action(Engine *e, const char *action, double t) {
    if (!action || !action[0] || strcmp(action, "none") == 0) return;
    if (strcmp(action, "purr") == 0) {
        e->purr_until = t + 2400.0;
        e->ring_t = t;
    } else if (strcmp(action, "vibe") == 0 || strcmp(action, "beat") == 0) {
        e->beat_test_until = (e->beat_test_until > t) ? 0.0 : (t + 7500.0);
    } else if (strcmp(action, "blink") == 0) {
        trigger_blink(e, t, false);
    } else if (strcmp(action, "dilate") == 0) {
        trigger_blink(e, t, false);
        e->end_dilation = t + 1020.0;
        e->shock = t;
    } else if (strcmp(action, "tear") == 0) {
        e->water_t = t;
        add_tear(e, t);
    } else if (strcmp(action, "ripple") == 0) {
        e->ring_t = t;
    } else if (strcmp(action, "comet") == 0) {
        e->comet_t = t;
    } else if (strcmp(action, "beam") == 0) {
        e->sweep_t = t;
    } else if (strcmp(action, "twist") == 0) {
        e->twist_t = t;
    } else if (strcmp(action, "cloudy") == 0) {
        e->cfg.cloudy = !e->cfg.cloudy;
    } else if (strcmp(action, "wink") == 0) {
        int cs = e->cfg.cat_style;
        bool single_or_none = (cs < 0 && e->cchar.valid && e->cchar.eye_count < 2)
                           || (cs == 17 || cs == 20 || cs == 23 || cs == 25 || cs == 26 || cs == 27 || cs == 29)
                           || (cs == 33 || cs == 35);
        if (single_or_none) {
            if (cs < 0 && e->cchar.valid && e->cchar.eye_count == 0) e->ring_t = t;
            else trigger_blink(e, t, false);
        } else {
            e->wink_until = t + 680.0;
            e->wink_side = (e->wink_side == 0) ? 1 : 0;
            e->idle_tilt_goal = (e->wink_side ? 0.11f : -0.11f);
        }
    } else if (strcmp(action, "bounce") == 0) {
        e->bounce_until = t + 950.0;
        e->bob_vy = -0.92f;
        e->purr_until = t + 1400.0;
        e->ring_t = t;
    } else if (strcmp(action, "alert") == 0) {
        e->alert_until = t + 1850.0;
        e->end_dilation = t + 1850.0;
        e->shock = t;
    } else if (strcmp(action, "sleepy") == 0) {
        e->cfg.sleep_mode = !e->cfg.sleep_mode;
    }
}

static inline float lens_density(float u, float v) {
    float fib = 0.5f + 0.5f * sinf(13.0f * u + 5.0f * v + 2.0f * sinf(6.0f * v + 2.0f * u));
    float mist = 0.5f + 0.5f * sinf(4.3f * u - 3.0f * v + 0.7f * cosf(8.0f * u + v));
    float radius = sqrtf((u + 0.12f)*(u + 0.12f) + (v + 0.14f)*(v + 0.14f));
    float val = 0.84f - 0.51f * radius + 0.09f * fib + 0.11f * mist;
    return val > 0.11f ? val : 0.11f;
}

static inline float pupil_metric(int variant, float pupil, float x, float y, float r, double t) {
    switch (variant) {
        case 1: return hypotf(x / (0.23f + 0.6f * clamp01((pupil - 0.185f) / 0.14f)), y / 1.49f);
        case 4: {
            float ax = fabsf(x) / 1.52f, ay = fabsf(y) * 3.25f;
            return (ax > ay ? ax : ay) + 0.10f * r;
        }
        case 5: return r / (0.78f + 0.22f * cosf(5.0f * atan2f(y, x) - (float)(t * 0.00024)));
        case 6: return fabsf(x) * 1.75f + fabsf(y) * 0.78f;
        case 7: return hypotf(x / 1.55f, (y - 0.058f * cosf(x * 16.0f)) * 3.5f);
        case 8: {
            float a = fabsf(x);
            float b = fabsf(0.5f * x + 0.866f * y);
            float c = fabsf(0.5f * x - 0.866f * y);
            float m = a > b ? a : b;
            return m > c ? m : c;
        }
        case 9: {
            float d1 = hypotf(x - 0.277f, y - 0.043f) * 3.8f;
            float d2 = hypotf(x + 0.277f, y - 0.043f) * 3.8f;
            float m = r < d1 ? r : d1;
            return m < d2 ? m : d2;
        }
        case 10: {
            float open = clamp01((pupil - 0.19f) / 0.145f);
            float hh = mixf(0.415f, 0.435f, open);
            float hw = mixf(0.068f, 0.385f, open);
            float pw = mixf(0.68f, 1.85f, open);
            float nx_p = fabsf(x) / hw;
            float ny_p = fabsf(y) / hh;
            return sqrtf(powf(nx_p, pw) + ny_p * ny_p) * pupil;
        }
        default: return r;
    }
}

static inline void spring_step(float *pos, float *vel, float dest, float k, float dt) {
    float diff = *pos - dest;
    float b = *vel + k * diff;
    float z = expf(-k * dt);
    *pos = dest + (diff + b * dt) * z;
    *vel = (*vel - k * b * dt) * z;
}

static inline float sample_atlas(const uint8_t *map, int tex, float fx, float fy) {
    float top = mixf((float)map[tex], (float)map[tex + 1], fx);
    float bot = mixf((float)map[tex + ATLAS_SIZE], (float)map[tex + ATLAS_SIZE + 1], fx);
    return mixf(top, bot, fy) * (1.0f / 255.0f);
}

static void render_tears(Engine *e, double t, const float B[COLS]) {
    int keep = 0;
    for (int i = 0; i < e->tear_count; i++) {
        if (t - e->tears[i].start_ms <= 9100.0) {
            if (keep != i) e->tears[keep] = e->tears[i];
            keep++;
        }
    }
    e->tear_count = keep;
    if (keep == 0) return;

    float sx_scale = (float)EYE_W / 505.0f;
    float sy_scale = (float)EYE_H / 306.0f;

    for (int s = 0; s < e->tear_count; s++) {
        TearDrop *td = &e->tears[s];
        float age = (float)(t - td->start_ms) / 1000.0f;
        int col = (int)((float)COLS * (0.54f + (float)td->index * 0.029f));
        if (col < 0) col = 0;
        if (col >= COLS) col = COLS - 1;
        float ax = ((float)col + 0.5f) * 505.0f / (float)COLS;
        float ay = B[col] * 306.0f / 795.0f;
        if (!td->has_origin && age > 0.72f) {
            td->origin_y = ay;
            td->has_origin = true;
        }
        float src_y = td->has_origin ? td->origin_y : ay;
        float run = age > 0.72f ? age - 0.72f : 0.0f;
        float dry = 1.0f - smoothf((age - 4.1f) / 4.7f);
        if (dry <= 0.01f) continue;

        float front = run * 13.0f + run * run * 7.8f;
        float max_len = 310.0f - ay;
        if (front > max_len) front = max_len;

        /* Draw tear head + trail directly into eye_buf with glossy specular highlight */
        int steps = (int)(front * 1.4f) + 1;
        if (steps > 240) steps = 240;
        for (int k = 0; k <= steps; k++) {
            float d = (steps > 0) ? (front * (float)k / (float)steps) : 0.0f;
            float idx_f = (float)td->index;
            float bend = (2.5f + 0.6f * idx_f) * sinf(d * 0.049f + idx_f)
                       - (2.5f + 0.6f * idx_f) * sinf(idx_f) - d * 0.04f + 0.85f * sinf(d * 0.12f);
            float cx = (ax + bend) * sx_scale;
            float cy = (src_y + d) * sy_scale;
            bool is_head = (k >= steps - 6);
            float rad = is_head ? (6.5f * (0.6f + 0.4f * smoothf(run / 0.5f))) : 2.8f;
            int ir = (int)ceilf(rad);
            int icx = (int)cx, icy = (int)cy;
            for (int dy = -ir; dy <= ir; dy++) {
                int py = icy + dy;
                if (py < 0 || py >= EYE_H) continue;
                for (int dx = -ir; dx <= ir; dx++) {
                    int px = icx + dx;
                    if (px < 0 || px >= EYE_W) continue;
                    float dist = sqrtf((float)(dx*dx + dy*dy)) / rad;
                    if (dist >= 1.0f) continue;
                    float alpha = (1.0f - dist * dist) * dry * (is_head ? 0.65f : 0.25f);
                    float spec = expf(-((dx + rad*0.32f)*(dx + rad*0.32f) + (dy + rad*0.32f)*(dy + rad*0.32f)) / (rad*rad*0.18f));
                    uint32_t orig = e->eye_buf[py * EYE_W + px];
                    float r = (float)((orig >> 16) & 255);
                    float g = (float)((orig >> 8) & 255);
                    float b = (float)(orig & 255);
                    float boost = (is_head ? 55.0f : 25.0f) * alpha + 180.0f * spec * dry;
                    r = clampf(r * (1.0f + 0.25f * alpha) + boost * 0.85f, 0.0f, 255.0f);
                    g = clampf(g * (1.0f + 0.30f * alpha) + boost * 0.95f, 0.0f, 255.0f);
                    b = clampf(b * (1.0f + 0.35f * alpha) + boost, 0.0f, 255.0f);
                    e->eye_buf[py * EYE_W + px] = (0xFFu << 24) | ((uint32_t)(uint8_t)r << 16)
                                                | ((uint32_t)(uint8_t)g << 8) | (uint32_t)(uint8_t)b;
                }
            }
        }
    }
}

static float cat_smin(float a, float b, float k) {
    float h = clamp01(0.5f + 0.5f * (b - a) / k);
    return mixf(b, a, h) - k * h * (1.0f - h);
}

static float cat_sd_triangle(float px, float py, float ax, float ay, float bx, float by, float cx, float cy) {
    float e0x = bx - ax, e0y = by - ay, v0x = px - ax, v0y = py - ay;
    float e1x = cx - bx, e1y = cy - by, v1x = px - bx, v1y = py - by;
    float e2x = ax - cx, e2y = ay - cy, v2x = px - cx, v2y = py - cy;
    float t0 = clamp01((v0x*e0x + v0y*e0y) / (e0x*e0x + e0y*e0y));
    float t1 = clamp01((v1x*e1x + v1y*e1y) / (e1x*e1x + e1y*e1y));
    float t2 = clamp01((v2x*e2x + v2y*e2y) / (e2x*e2x + e2y*e2y));
    float pq0x = v0x - e0x*t0, pq0y = v0y - e0y*t0;
    float pq1x = v1x - e1x*t1, pq1y = v1y - e1y*t1;
    float pq2x = v2x - e2x*t2, pq2y = v2y - e2y*t2;
    float s = (e0x*e2y - e0y*e2x) >= 0.0f ? 1.0f : -1.0f;
    float d0 = pq0x*pq0x + pq0y*pq0y, s0 = s*(v0x*e0y - v0y*e0x);
    float d1 = pq1x*pq1x + pq1y*pq1y, s1 = s*(v1x*e1y - v1y*e1x);
    float d2 = pq2x*pq2x + pq2y*pq2y, s2 = s*(v2x*e2y - v2y*e2x);
    float md = d0 < d1 ? d0 : d1; if (d2 < md) md = d2;
    float ms = s0 < s1 ? s0 : s1; if (s2 < ms) ms = s2;
    return -sqrtf(md) * (ms >= 0.0f ? 1.0f : -1.0f);
}

static void render_cat_face_classic(Engine *e, double t, int style) {
    const Config *cfg = &e->cfg;
    bool use_regions = (cfg->variant > 0) || cfg->custom_palette;

    float shut = clamp01(1.0f - (1.0f - blink_amount(e, t)) * (1.0f - e->lid));
    float sens = cfg->music_sensitivity;
    int vs = cfg->vibe_style;
    float v_lvl = e->vibe_lvl, v_bass = e->vibe_bass, v_mid = e->vibe_mid, v_treb = e->vibe_treble, v_beat = e->vibe_beat, v_ph = e->vibe_phase;
    float purr = e->purr_amt;
    float alert_k = (t < e->alert_until) ? clamp01((float)((e->alert_until - t) / 400.0)) : 0.0f;
    float happy = clamp01(purr + (v_lvl > 0.58f && vs != 3 ? (v_lvl - 0.58f) * 1.4f * fmaxf(0.0f, sinf(v_ph * 0.5f)) : 0.0f) + v_mid * (vs == 1 ? 0.25f : 0.0f));
    float drowsy = (cfg->personality == 2 ? 0.28f : 0.0f) + (vs == 3 ? 0.22f * v_lvl : 0.0f);
    float squint = clamp01((cfg->squint ? 0.38f : 0.0f) + happy * 0.36f + drowsy - alert_k * 0.35f);
    float breath_rate = (cfg->personality == 2 || cfg->personality == 4) ? 0.00105f : 0.0014f;
    float breath = 0.006f * sinf((float)(t * breath_rate)) + (vs == 2 ? 0.022f : 0.009f) * v_bass * sens;

    float tw_phase = fmodf((float)(t * 0.00032), 1.0f);
    float ear_twitch = (tw_phase < 0.06f) ? sinf((float)M_PI * (tw_phase / 0.06f)) * 0.022f : 0.0f;
    float ear_beat = (v_beat * (vs == 2 ? 0.068f : (vs == 3 ? 0.016f : 0.044f)) + v_bass * 0.018f + alert_k * 0.032f) * sens;

    float sway_mul = (vs == 1) ? 1.65f : ((vs == 2) ? 1.35f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float groove_roll = sinf(v_ph) * (0.105f * v_lvl + 0.085f * v_beat) * sens * sway_mul + e->idle_tilt + purr * 0.055f * sinf((float)(t * 0.0045));
    float rcos = cosf(groove_roll), rsin = sinf(groove_roll);
    float groove_x = cosf(v_ph) * 0.032f * v_lvl * sens * sway_mul;
    float purr_vib = purr * 0.005f * sinf((float)(t * 0.048));
    float hx_off = e->yaw * 0.145f + groove_x + purr_vib;
    float hy_off = e->pitch * 0.115f + e->bob_y + (vs == 3 ? 0.018f * sinf(v_ph * 0.6f) * v_lvl : 0.0f);
    float gaze_x = e->yaw * 0.060f;
    float gaze_y = e->pitch * 0.044f - e->bob_y * 0.18f;
    float beat_glow = cfg->music_glow ? clamp01((v_beat * (vs == 2 ? 0.65f : 0.44f) + v_bass * 0.22f + v_treb * (vs == 2 || vs == 4 ? 0.30f : 0.12f)) * sens + purr * 0.18f) : (purr * 0.15f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;
    float aura_wave = (vs == 4 && v_lvl > 0.04f) ? fmodf(v_ph * 0.28f, 1.0f) : -1.0f;

    float pupil_open = clamp01((e->pupil - 0.19f) / 0.145f + v_beat * 0.25f * sens + purr * 0.18f);
    float slit_w = mixf(style == 3 ? 0.048f : (style == 4 ? 0.014f : 0.015f),
                        style == 3 ? 0.072f : 0.056f, pupil_open);
    float slit_h = mixf(style == 3 ? 0.066f : 0.058f,
                        style == 3 ? 0.078f : 0.064f, pupil_open);
    float slit_pw = mixf(style == 3 ? 1.85f : (style == 4 ? 0.55f : 0.68f), 1.90f, pupil_open);

    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.50f : 0.0f;
    float halo_pulse = cfg->halo ? (0.16f + 0.08f * sinf((float)(t * 0.0022))) : 0.0f;
    float orbit_a = (float)(t * 0.0020);
    float orb_x = cfg->orbit ? 0.042f * cosf(orbit_a) : 0.0f;
    float orb_y = cfg->orbit ? 0.032f * sinf(orbit_a) : 0.0f;
    float lamp_x = e->studio_light * e->target_x * 0.35f;
    float lamp_y = e->studio_light * e->target_y * 0.25f;

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float py = (v - 0.50f) * 1.26f; /* extra headroom prevents clipping on float/bounce */
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f * 1.26f;
            float px = raw_px * rcos + py * rsin;
            float rpy = -raw_px * rsin + py * rcos;
            float grain = e->grid[row_off + i].grain;

            float ex_p = px - hx_off * 0.62f;
            float ey_p = rpy - hy_off * 0.62f;
            float hx_p = px - hx_off * 1.00f;
            float hy_p = rpy - hy_off * 1.00f;
            float ix_p = px - hx_off * 1.32f;
            float iy_p = rpy - hy_off * 1.32f;
            float sx_p = px - hx_off * 1.72f;
            float sy_p = rpy - hy_off * 1.65f;

            float ax_e = fabsf(ex_p);
            float ax_h = fabsf(hx_p);
            float ax_s = fabsf(sx_p);

            float tw = ((ex_p > 0.0f) ? ear_twitch : 0.0f) + ear_beat;
            float d_ear, d_inner_ear, d_head, d_tuft = 1.0f;

            if (style == 1) {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.130f, -0.230f, 0.365f, -0.115f, 0.345f + tw, -0.445f + tw * 0.7f);
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.175f, -0.228f, 0.325f, -0.145f, 0.322f + tw, -0.382f + tw * 0.7f);
                d_tuft = cat_sd_triangle(ax_e, ey_p, 0.312f + tw, -0.415f + tw * 0.7f, 0.372f + tw, -0.415f + tw * 0.7f, 0.362f + tw * 1.3f, -0.505f + tw * 0.8f);
                float d_cran = (hypotf(hx_p / 0.340f, (hy_p + 0.040f) / 0.255f) - 1.0f) * 0.27f;
                float d_ruff = cat_sd_triangle(ax_h, hy_p, 0.16f, -0.04f, 0.18f, 0.25f, 0.485f, 0.135f) - 0.025f;
                float d_chin = (hypotf(sx_p / 0.195f, (sy_p - 0.185f) / 0.185f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_ruff, 0.065f), d_chin, 0.065f);
                d_head = cat_smin(d_face, cat_smin(d_ear - 0.012f, d_tuft - 0.005f, 0.016f), 0.028f);
            } else if (style == 2) {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.115f, -0.215f, 0.395f, -0.065f, 0.445f + tw, -0.435f + tw * 0.7f);
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.160f, -0.210f, 0.355f, -0.105f, 0.405f + tw, -0.378f + tw * 0.7f);
                float d_cran = (hypotf(hx_p / 0.300f, (hy_p + 0.050f) / 0.245f) - 1.0f) * 0.25f;
                float d_wedge = cat_sd_triangle(ax_h, hy_p, 0.0f, -0.25f, 0.325f, -0.02f, 0.0f, 0.345f) - 0.032f;
                float d_face = cat_smin(d_cran, d_wedge, 0.065f);
                d_head = cat_smin(d_face, d_ear - 0.012f, 0.026f);
            } else if (style == 3) {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.145f, -0.225f, 0.355f, -0.105f, 0.305f + tw, -0.345f + tw * 0.6f) - 0.034f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.185f, -0.220f, 0.315f, -0.138f, 0.290f + tw, -0.305f + tw * 0.6f) - 0.016f;
                float d_cran = (hypotf(hx_p / 0.385f, (hy_p + 0.015f) / 0.285f) - 1.0f) * 0.30f;
                float d_cheek = (hypotf((ax_h - 0.165f) / 0.290f, (hy_p - 0.075f) / 0.215f) - 1.0f) * 0.24f;
                float d_chin = (hypotf(sx_p / 0.210f, (sy_p - 0.145f) / 0.175f) - 1.0f) * 0.19f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.095f), d_chin, 0.080f);
                d_head = cat_smin(d_face, d_ear, 0.042f);
            } else if (style == 4) {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.130f, -0.225f, 0.380f, -0.095f, 0.375f + tw, -0.435f + tw * 0.5f);
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.180f, -0.220f, 0.335f, -0.130f, 0.348f + tw, -0.365f + tw * 0.5f);
                float d_hex = cat_sd_triangle(ax_h, hy_p, 0.0f, -0.29f, 0.405f, -0.01f, 0.25f, 0.275f) - 0.018f;
                float d_jaw = cat_sd_triangle(ax_s, sy_p, 0.0f, 0.02f, 0.265f, 0.15f, 0.0f, 0.325f) - 0.014f;
                float d_face = cat_smin(d_hex, d_jaw, 0.025f);
                d_head = cat_smin(d_face, d_ear - 0.008f, 0.014f);
            } else if (style == 5) {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.165f, -0.225f, 0.385f, -0.105f, 0.325f + tw, -0.315f + tw * 0.5f) - 0.046f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.205f, -0.215f, 0.340f, -0.140f, 0.305f + tw, -0.280f + tw * 0.5f) - 0.020f;
                float d_cran = (hypotf(hx_p / 0.385f, (hy_p + 0.045f) / 0.260f) - 1.0f) * 0.29f;
                float d_cheek = (hypotf((ax_h - 0.175f) / 0.275f, (hy_p - 0.065f) / 0.210f) - 1.0f) * 0.24f;
                float d_jaw = (hypotf(sx_p / 0.230f, (sy_p - 0.175f) / 0.190f) - 1.0f) * 0.20f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.080f), d_jaw, 0.060f);
                d_head = cat_smin(d_face, d_ear, 0.036f);
            } else {
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.135f, -0.235f, 0.365f, -0.115f, 0.340f + tw, -0.405f + tw * 0.7f);
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.175f, -0.232f, 0.328f, -0.148f, 0.320f + tw, -0.352f + tw * 0.7f);
                float d_cran = (hypotf(hx_p / 0.345f, (hy_p + 0.035f) / 0.255f) - 1.0f) * 0.28f;
                float d_cheek = (hypotf((ax_h - 0.145f) / 0.275f, (hy_p - 0.075f) / 0.195f) - 1.0f) * 0.22f;
                float d_chin = (hypotf(sx_p / 0.185f, (sy_p - 0.165f) / 0.185f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.075f), d_chin, 0.065f);
                d_head = cat_smin(d_face, d_ear - 0.014f, 0.032f);
            }

            float ang = atan2f(hy_p, hx_p);
            float fur_n = noise2(cosf(ang) * 32.0f + hx_p * 14.0f, sinf(ang) * 32.0f + hy_p * 14.0f);
            float tuft_amp = (style == 4) ? 0.004f : ((style == 1 || style == 3) ? 0.034f : 0.024f);
            float head_cov = smoothf((-(d_head + (fur_n - 0.5f) * tuft_amp)) / (style == 4 ? 0.014f : 0.030f));

            float l = 0.0f, h = 0.25f;
            float alpha_cov = head_cov;
            int region = 0;

            if (head_cov > 0.005f) {
                float nz_h = sqrtf(clamp01(1.0f - (hx_p * hx_p * 2.4f + hy_p * hy_p * 3.2f)));
                float fur_str = 0.5f + 0.5f * sinf(ang * 56.0f + fur_n * 6.5f + hypotf(hx_p, hy_p) * 36.0f);
                float light_d = expf(-((hx_p - lamp_x) * (hx_p - lamp_x) + (hy_p + 0.10f - lamp_y) * (hy_p + 0.10f - lamp_y)) * 3.8f);
                float stripe = 0.0f, base_l = 0.0f;

                if (style == 1) {
                    float sp_n = noise2(hx_p * 19.0f + 3.1f, hy_p * 19.0f - 1.7f);
                    float spots = smoothf((sp_n - 0.62f) / 0.14f) * 0.68f;
                    float cb = (ax_h > 0.22f && hy_p > 0.02f && hy_p < 0.22f)
                        ? expf(-powf((hy_p - 0.11f - (ax_h - 0.22f) * 0.15f) / 0.022f, 2.0f)) * 0.72f : 0.0f;
                    stripe = clamp01(spots + cb);
                    if (d_tuft < 0.008f && ey_p < -0.39f) stripe = 0.92f;
                    base_l = (0.24f + 0.36f * nz_h + 0.24f * fur_str + 0.14f * fur_n + 0.12f * grain) * (0.78f + 0.28f * light_d) * (1.0f - 0.68f * stripe);
                } else if (style == 2) {
                    float m_d = hypotf(sx_p / 0.215f, (sy_p - 0.055f) / 0.175f);
                    float f_m = 1.0f - smoothf((m_d - 0.72f) / 0.42f);
                    float e_m = (d_ear < 0.025f && ey_p < -0.15f) ? smoothf((-ey_p - 0.15f) / 0.14f) : 0.0f;
                    stripe = clamp01(f_m * 0.86f + e_m * 0.84f);
                    base_l = (0.42f + 0.34f * nz_h + 0.14f * fur_str + 0.08f * fur_n + 0.10f * grain) * (0.82f + 0.24f * light_d) * (1.0f - 0.74f * stripe);
                } else if (style == 3) {
                    stripe = (hy_p < -0.14f && ax_h < 0.12f) ? expf(-powf((ax_h - 0.045f) / 0.025f, 2.0f)) * smoothf((-hy_p - 0.14f) / 0.06f) * 0.35f : 0.0f;
                    float blush = expf(-(powf((ax_s - 0.225f) / 0.070f, 2.0f) + powf((sy_p - 0.085f) / 0.042f, 2.0f)));
                    base_l = clamp01((0.30f + 0.40f * nz_h + 0.18f * fur_str + 0.10f * fur_n + 0.10f * grain) * (0.82f + 0.24f * light_d) * (1.0f - 0.35f * stripe) + 0.24f * blush);
                } else if (style == 4) {
                    float scan = 0.92f + 0.08f * sinf((float)j * 2.1f + (float)(t * 0.004));
                    float seam1 = expf(-powf(fabsf(ax_h - (0.11f + (hy_p + 0.20f) * 0.22f)) / 0.008f, 2.0f)) * smoothf((0.22f - hy_p) / 0.12f);
                    float chev = (ax_h > 0.18f && ax_h < 0.36f) ? expf(-powf((hy_p - (0.08f + (ax_h - 0.18f) * 0.35f)) / 0.009f, 2.0f)) : 0.0f;
                    float core_v = (hy_p < -0.12f && hy_p > -0.25f) ? expf(-powf((ax_h - (-hy_p - 0.12f) * 0.72f) / 0.011f, 2.0f)) : 0.0f;
                    float gl_l = clamp01(chev + core_v * 1.15f);
                    base_l = (0.16f + 0.34f * nz_h + 0.08f * grain) * scan * (0.80f + 0.28f * light_d) * (1.0f - 0.65f * seam1);
                    if (gl_l > 0.12f) { base_l = clamp01(base_l + gl_l * 0.78f); if (gl_l > 0.45f && use_regions) region = 1; }
                    stripe = seam1;
                } else if (style == 5) {
                    float r_n = noise2(hx_p * 16.0f + 1.5f, hy_p * 16.0f + 2.3f);
                    float ros = smoothf((r_n - 0.56f) / 0.10f) * (1.0f - smoothf((r_n - 0.70f) / 0.08f));
                    float rim_l = powf(1.0f - nz_h, 2.2f) * 0.44f;
                    stripe = clamp01(0.45f + 0.40f * ros);
                    base_l = (0.10f + 0.24f * nz_h + 0.14f * fur_str + rim_l + 0.08f * grain) * (0.76f + 0.34f * light_d) * (1.0f - 0.42f * ros);
                } else {
                    if (hy_p < -0.08f && ax_h < 0.23f) {
                        float m1 = expf(-powf(ax_h / 0.020f, 2.0f));
                        float m2 = expf(-powf((ax_h - (0.072f + (-hy_p - 0.09f) * 0.14f)) / 0.022f, 2.0f));
                        float m3 = expf(-powf((ax_h - (0.148f + (-hy_p - 0.09f) * 0.22f)) / 0.024f, 2.0f));
                        stripe = clamp01((m1 * 0.85f + m2 * 0.90f + m3 * 0.78f) * smoothf((-hy_p - 0.085f) / 0.045f) * smoothf((0.26f + hy_p) / 0.06f));
                    }
                    if (ax_h > 0.20f && hy_p > -0.06f && hy_p < 0.22f) {
                        float cs1 = expf(-powf((hy_p - (0.015f + (ax_h - 0.20f) * 0.14f)) / 0.020f, 2.0f));
                        float cs2 = expf(-powf((hy_p - (0.095f + (ax_h - 0.20f) * 0.18f)) / 0.020f, 2.0f));
                        float cs3 = expf(-powf((hy_p - (0.170f + (ax_h - 0.20f) * 0.12f)) / 0.019f, 2.0f));
                        float cs = clamp01((cs1 * 0.85f + cs2 * 0.80f + cs3 * 0.65f) * smoothf((ax_h - 0.20f) / 0.055f));
                        if (cs > stripe) stripe = cs;
                    }
                    base_l = (0.20f + 0.38f * nz_h + 0.22f * fur_str + 0.12f * fur_n + 0.12f * grain) * (0.78f + 0.28f * light_d) * (1.0f - 0.68f * stripe);
                }

                float pad_g = (style == 2 || style == 4) ? 0.06f : (style == 5 ? 0.12f : 0.26f);
                float m_pad = expf(-(powf((ax_s - 0.058f) / 0.072f, 2.0f) + powf((sy_p - 0.165f) / 0.058f, 2.0f)));
                float chin_hl = expf(-(powf(sx_p / 0.085f, 2.0f) + powf((sy_p - 0.245f) / 0.052f, 2.0f)));
                base_l = clamp01(base_l + pad_g * m_pad + (pad_g * 0.6f) * chin_hl);
                h = clamp01(0.24f + 0.62f * stripe + 0.18f * (1.0f - fur_str) - 0.20f * m_pad);

                if (d_ear < 0.018f && ey_p < -0.12f) {
                    base_l = clamp01(base_l + expf(-powf(d_ear / 0.022f, 2.0f)) * (style == 4 ? 0.42f : 0.30f));
                    if (d_inner_ear < 0.0f) {
                        float in_cov = smoothf((-d_inner_ear) / 0.018f);
                        float tuft = 0.5f + 0.5f * sinf(ax_e * 95.0f + ey_p * 45.0f + fur_n * 4.0f);
                        float in_l = (style == 4)
                            ? (0.48f + 0.32f * expf(-powf((ax_e - 0.27f) / 0.05f, 2.0f)))
                            : (0.16f + 0.32f * tuft + 0.18f * expf(-powf((ax_e - 0.24f) / 0.07f, 2.0f)));
                        base_l = mixf(base_l, in_l, in_cov * 0.85f);
                        h = mixf(h, style == 4 ? 0.10f : 0.35f, in_cov);
                        if (in_cov > 0.35f && use_regions) region = (style == 4) ? 1 : 2;
                    }
                }
                l = base_l * head_cov;

                float nw = (style == 3) ? 0.032f : ((style == 5) ? 0.056f : 0.044f);
                float ny0 = (style == 3) ? 0.112f : 0.104f;
                float ny1 = (style == 3) ? 0.138f : ((style == 5) ? 0.154f : 0.144f);
                float d_nose = cat_sd_triangle(sx_p, sy_p, -nw, ny0, nw, ny0, 0.0f, ny1) - 0.006f;
                if (d_nose < 0.012f) {
                    float n_cov = smoothf((0.004f - d_nose) / 0.010f);
                    float n_ridge = expf(-powf((sy_p - ny0 - 0.003f) / 0.011f, 2.0f)) * expf(-powf(sx_p / (nw * 0.75f), 2.0f));
                    l = mixf(l, (style == 4 ? 0.35f : 0.10f) + 0.42f * n_ridge, n_cov);
                    h = mixf(h, 0.72f - 0.45f * n_ridge, n_cov);
                    if (n_cov > 0.4f && use_regions) region = (style == 4) ? 1 : 2;
                }
                if (sy_p > 0.135f && sy_p < 0.238f && ax_s < 0.130f) {
                    float mw = (style == 3) ? 0.110f : ((style == 5) ? 0.115f : 0.095f);
                    float phil = (sy_p < 0.184f) ? expf(-powf(ax_s / 0.008f, 2.0f)) : 0.0f;
                    float mouth_y = 0.194f - (style == 3 ? 0.030f : 0.024f) * cosf(clamp01(ax_s / mw) * (float)M_PI * 1.25f) + 0.010f * (ax_s / mw);
                    float mouth_curve = expf(-powf((sy_p - mouth_y) / 0.0085f, 2.0f)) * smoothf((mw + 0.012f - ax_s) / 0.020f);
                    float m_dark = clamp01(phil + mouth_curve);
                    l *= (1.0f - 0.86f * m_dark);
                    h = clamp01(h + 0.40f * m_dark);
                }
                if (style != 4) {
                    for (int fd = 0; fd < 3; fd++) {
                        float fdx = 0.052f + (float)fd * 0.024f;
                        float fdy = 0.156f + (float)(fd % 2) * 0.016f;
                        if (hypotf(ax_s - fdx, sy_p - fdy) < 0.007f) l *= 0.30f;
                    }
                }

                float eye_side = (ix_p >= 0.0f) ? 1.0f : -1.0f;
                float eye_sep = (style == 3) ? 0.165f : ((style == 5) ? 0.186f : 0.172f);
                float eye_y0 = (style == 3) ? -0.010f : -0.028f;
                float ex_loc = ix_p - eye_side * eye_sep;
                float ey_loc = iy_p - eye_y0;
                float tilt_k = (style == 1) ? 0.27f : ((style == 2) ? 0.25f : ((style == 3) ? 0.06f : ((style == 4) ? 0.24f : ((style == 5) ? 0.21f : 0.19f))));
                float tilt_s = tilt_k * eye_side, tilt_c = sqrtf(1.0f - tilt_k * tilt_k);
                float rx = ex_loc * tilt_c + ey_loc * tilt_s;
                float ry = -ex_loc * tilt_s + ey_loc * tilt_c;

                float ew = (style == 3) ? 0.130f : ((style == 4) ? 0.126f : 0.118f);
                float eh_base = (style == 3) ? 0.104f : ((style == 1 || style == 4) ? 0.058f : ((style == 5) ? 0.064f : 0.070f));
                float eh = eh_base * (1.0f - 0.35f * squint) * (1.0f + breath * 1.5f);
                float nx_e = rx / ew;
                if (fabsf(nx_e) < 1.22f && fabsf(ry) < 0.145f) {
                    float arch_x = clamp01(1.0f - nx_e * nx_e);
                    float eye_shut = ((eye_side > 0.0f && e->wink_side == 1) || (eye_side < 0.0f && e->wink_side == 0))
                                   ? fmaxf(shut, wink_amt) : shut;
                    float open_h = eh * powf(arch_x, style == 3 ? 0.56f : (style == 4 ? 0.45f : 0.72f)) * (1.0f - eye_shut);
                    float lid_top = -open_h;
                    float smile_lift = happy * 0.046f * powf(arch_x, 0.8f);
                    float lid_bot = open_h * (style == 3 ? 0.98f : 0.94f) - smile_lift;
                    if (fabsf(nx_e) < 1.0f && ry >= lid_top && ry <= lid_bot && open_h > 0.002f) {
                        if (use_regions) region = 1;
                        float gx = rx - gaze_x, gy = ry - gaze_y;
                        float ir = hypotf(gx, gy), ia = atan2f(gy, gx);
                        float i_fine = noise2(cosf(ia) * 42.0f + ir * 18.0f, sinf(ia) * 42.0f + ir * 18.0f);
                        float spokes = 0.5f + 0.5f * sinf(42.0f * ia + 2.0f * sinf(ia * 9.0f) + ir * 28.0f);
                        float glow_boost = (style == 5 || style == 4) ? 0.42f : 0.28f;
                        float tap_glow = expf(-powf((ir - 0.036f) / 0.030f, 2.0f)) * (glow_boost + 0.24f * e->studio_dark + beat_glow * 0.55f);
                        float limbal = smoothf((ir - (style == 3 ? 0.088f : 0.068f)) / 0.020f);
                        float mdist = (ry - lid_top) < (lid_bot - ry) ? (ry - lid_top) : (lid_bot - ry);
                        float rim_sh = 0.30f + 0.70f * smoothf(mdist / 0.016f);
                        l = clamp01((0.36f + 0.34f * i_fine + 0.26f * spokes + tap_glow + 0.08f * grain) * (1.0f - 0.65f * limbal) * rim_sh);
                        h = clamp01(0.14f + 0.52f * (1.0f - i_fine) + 0.32f * limbal - 0.30f * tap_glow);
                        if (style == 4) l = clamp01(l + expf(-fabsf(ir - 0.050f) * 140.0f) * 0.55f);
                        if (halo_pulse > 0.0f) l = clamp01(l + halo_pulse * expf(-fabsf(ir - 0.064f) * 85.0f));
                        if (ring_sin > 0.0f) {
                            float rc = 1.0f - fabsf(ir - ring_age * 0.11f - 0.008f) / 0.010f;
                            if (rc > 0.0f) l = clamp01(l + 0.45f * rc * ring_sin);
                        }
                        if (cfg->orbit) {
                            float od = hypotf(gx - orb_x, gy - orb_y);
                            l = clamp01(l + 0.80f * expf(-od * od * 4500.0f));
                        }
                        float p_d = sqrtf(powf(fabsf(gx) / slit_w, slit_pw) + powf(fabsf(gy) / slit_h, 2.0f));
                        if (p_d < 1.08f) {
                            float p_cov = smoothf((p_d - 0.92f) / 0.16f);
                            l = mixf(0.010f + (e->fog > 0.001f ? e->fog * 0.65f : 0.0f), l, p_cov);
                            h = mixf(0.12f, h, p_cov);
                        }
                        float clx = gx + 0.026f, cly = gy + 0.024f;
                        float glint = expf(-(clx * clx + cly * cly) * (style == 3 ? 1600.0f : 4200.0f));
                        float glint2 = (style == 3 ? 0.85f : 0.55f) * expf(-((gx - 0.030f) * (gx - 0.030f) + (gy - 0.022f) * (gy - 0.022f)) * (style == 3 ? 3800.0f : 7500.0f));
                        float glint3 = (style == 3) ? 0.65f * expf(-((gx + 0.008f) * (gx + 0.008f) + (gy - 0.036f) * (gy - 0.036f)) * 5500.0f) : 0.0f;
                        l = clamp01(l + 0.98f * glint + glint2 + glint3);
                        if (glint > 0.25f || glint3 > 0.25f) h *= 0.12f;
                    } else {
                        float edge_y = (ry < lid_top) ? (lid_top - ry) : (ry - lid_bot);
                        float edge_x = (fabsf(nx_e) > 1.0f) ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                        float liner = 1.0f - smoothf(hypotf(edge_x, edge_y) / 0.018f);
                        if (nx_e * eye_side > 0.85f && fabsf(ry + 0.004f) < 0.016f) {
                            float wing = expf(-powf((ry + 0.005f) / 0.010f, 2.0f)) * smoothf((1.22f - fabsf(nx_e)) / 0.22f);
                            if (wing > liner) liner = wing;
                        }
                        l *= (1.0f - 0.88f * liner);
                        h = clamp01(h + 0.45f * liner);
                    }
                }
            }

            if (ax_s > 0.095f && ax_s < 0.74f && sy_p > 0.06f && sy_p < 0.36f) {
                float wt = (ax_s - 0.095f) / 0.62f;
                for (int w = 0; w < 4; w++) {
                    float wf = (float)w;
                    float wy = 0.146f + wf * 0.017f + (-0.025f + wf * 0.038f) * wt
                             + ((style == 4 ? 0.004f : 0.028f) + wf * (style == 4 ? 0.005f : 0.016f)) * wt * wt
                             + 0.003f * sinf((float)(t * 0.0018) + wf * 1.4f + (sx_p > 0.0f ? 0.0f : 2.0f)) * wt;
                    float wd = fabsf(sy_p - wy);
                    float max_len = (style == 3 ? 0.72f : 0.92f) - 0.07f * fabsf(wf - 1.5f);
                    if (wt < max_len && wd < 0.0072f) {
                        float wh = (1.0f - wd / 0.0072f) * (1.0f - wt / max_len) * smoothf(wt / 0.07f);
                        float wl = 0.45f + 0.55f * wh;
                        if (wl > l) { l = wl; h = 0.06f; if (use_regions) region = (style == 4) ? 1 : 2; }
                        if (wh > alpha_cov) alpha_cov = wh;
                    }
                }
            }
            if (ax_h > 0.10f && ax_h < 0.34f && hy_p > -0.34f && hy_p < -0.10f) {
                for (int bw = 0; bw < 3; bw++) {
                    float bt = (ax_h - (0.12f + (float)bw * 0.035f)) / 0.17f;
                    if (bt > 0.0f && bt < 1.0f) {
                        float bd = fabsf(hy_p - (-0.135f - (float)bw * 0.010f - 0.11f * powf(bt, 1.25f)));
                        if (bd < 0.0062f) {
                            float bh = (1.0f - bd / 0.0062f) * (1.0f - bt * 0.7f);
                            float bl = 0.45f + 0.50f * bh;
                            if (bl > l) { l = bl; h = 0.05f; if (use_regions) region = (style == 4) ? 1 : 2; }
                            if (bh > alpha_cov) alpha_cov = bh;
                        }
                    }
                }
            }

            if (sweep_sin > 0.0f && head_cov > 0.1f) {
                l = clamp01(l + sweep_sin * expf(-fabsf(hx_p + 0.34f * hy_p - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            }
            if (beat_glow > 0.04f && d_head > -0.02f && d_head < 0.085f) {
                float aura = expf(-powf((d_head - 0.015f) / 0.035f, 2.0f)) * beat_glow * 0.65f;
                if (aura > l) { l = aura; h = 0.15f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_head > 0.0f && d_head < 0.34f) {
                float r1 = aura_wave * 0.30f;
                float r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
                float ring_a = expf(-powf((d_head - r1) / 0.018f, 2.0f)) * (1.0f - aura_wave)
                             + expf(-powf((d_head - r2) / 0.018f, 2.0f)) * (1.0f - fmodf(aura_wave + 0.5f, 1.0f));
                float a_val = ring_a * clamp01((v_bass * 0.7f + v_beat * 0.6f + v_treb * 0.4f) * sens) * 0.72f;
                if (a_val > l) { l = a_val; h = 0.22f; if (use_regions) region = 1; }
                if (a_val > alpha_cov) alpha_cov = a_val;
            }
            if ((cfg->sparkles || (vs == 2 && v_treb > 0.28f)) && d_head > 0.02f && d_head < 0.26f) {
                float sp_h = hash2((float)i * 0.73f + floorf((float)(t * 0.0045)), (float)j * 0.91f);
                float sp_gate = (vs == 2 ? (0.988f - 0.022f * v_treb * sens) : (0.991f - 0.014f * v_treb * sens));
                if (sp_h > sp_gate) {
                    float sp_l = clamp01(0.55f + 0.45f * sinf((float)(t * 0.012) + sp_h * 90.0f)) * (0.45f + 0.55f * v_treb);
                    if (sp_l > l) { l = sp_l; h = 0.08f; if (use_regions) region = 1; }
                    if (sp_l > alpha_cov) alpha_cov = sp_l;
                }
            }
            if (cfg->etch) l = clamp01((l - 0.23f) * 1.85f + grain * 0.08f);
            l *= 1.0f - 0.25f * e->studio_dark * (region == 1 ? 0.0f : 1.0f);
            l = clamp01(l);
            e->cell_alpha[row_off + i] = (uint8_t)lrintf(clamp01(alpha_cov * 1.12f) * 255.0f);

            int ch = (int)lrintf(l * 13.0f + grain * 3.0f + (l > 0.55f ? 2.0f : 0.0f));
            if (ch < 0) ch = 0;
            if (ch >= VE_NUM_CHARS) ch = VE_NUM_CHARS - 1;
            int hi = (int)lrintf(clamp01(h) * (HUES - 1));
            int li = (int)lrintf(l * (LEVELS - 1));
            int eff_reg = use_regions ? region : 0;
            size_t tidx = (size_t)(((eff_reg * VE_NUM_CHARS + ch) * HUES + hi) * LEVELS + li);
            const uint32_t *tile = e->tiles + tidx * TILE_STRIDE;
            uint32_t *dst = row_dst_base + i * VE_GW;
            for (int y = 0; y < VE_GH; y++, dst += EYE_W) memcpy(dst, tile + y * VE_GW, VE_GW * sizeof(uint32_t));
        }
    }
}

#include "glimdesk_collections.h"

static void render_cat_face_frame(Engine *e, double t) {
    const Config *cfg = &e->cfg;
    int style = cfg->cat_style;
    if (style >= 30 && style < 45) {
        render_cosmic_frame(e, t, style - 30);
        return;
    }
    if (style >= 15 && style < 30) {
        render_mecha_frame(e, t, style - 15);
        return;
    }
    if (style >= 5 && style < 15) {
        render_creatures_frame(e, t, style - 5);
        return;
    }
    if (style == 4) {
        render_cat_face_classic(e, t, 5); /* Shadow Panther */
        return;
    }
    bool use_regions = (cfg->variant > 0) || cfg->custom_palette;

    float shut = clamp01(1.0f - (1.0f - blink_amount(e, t)) * (1.0f - e->lid));
    float sens = cfg->music_sensitivity;
    int vs = cfg->vibe_style;
    float v_lvl = e->vibe_lvl, v_bass = e->vibe_bass, v_mid = e->vibe_mid, v_treb = e->vibe_treble, v_beat = e->vibe_beat, v_ph = e->vibe_phase;
    float purr = e->purr_amt;
    float alert_k = (t < e->alert_until) ? clamp01((float)((e->alert_until - t) / 400.0)) : 0.0f;
    float happy = clamp01(purr + (v_lvl > 0.58f && vs != 3 ? (v_lvl - 0.58f) * 1.4f * fmaxf(0.0f, sinf(v_ph * 0.5f)) : 0.0f) + v_mid * (vs == 1 ? 0.25f : 0.0f));
    float drowsy = (cfg->personality == 2 ? 0.30f : 0.0f) + (vs == 3 ? 0.22f * v_lvl : 0.0f);
    float squint = clamp01((cfg->squint ? 0.36f : 0.0f) + happy * 0.34f + drowsy - alert_k * 0.35f);
    float breath_rate = (cfg->personality == 2 || cfg->personality == 4) ? 0.0012f : 0.0017f;
    float breath = 0.008f * sinf((float)(t * breath_rate)) + (vs == 2 ? 0.026f : 0.011f) * v_bass * sens;

    /* Independent lively ear perks + beat-synced ear bounce */
    float tw_r_phase = fmodf((float)(t * 0.00029), 1.0f);
    float tw_l_phase = fmodf((float)(t * 0.00021 + 0.47), 1.0f);
    float ear_beat = (v_beat * (vs == 2 ? 0.072f : (vs == 3 ? 0.016f : 0.046f)) + v_bass * 0.018f + alert_k * 0.036f) * sens;
    float ear_tw_r = ((tw_r_phase < 0.065f) ? sinf((float)M_PI * (tw_r_phase / 0.065f)) * 0.024f : 0.0f) + ear_beat;
    float ear_tw_l = ((tw_l_phase < 0.055f) ? sinf((float)M_PI * (tw_l_phase / 0.055f)) * 0.018f : 0.0f) + ear_beat;

    /* Alive curious head-tilt + rhythmic music groove sway & bass head-bob! */
    float sway_mul = (vs == 1) ? 1.65f : ((vs == 2) ? 1.35f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float groove_roll = sinf(v_ph) * (0.115f * v_lvl + 0.095f * v_beat) * sens * sway_mul;
    float purr_roll = purr * 0.065f * sinf((float)(t * 0.0046));
    float roll = e->yaw * 0.135f + 0.014f * sinf((float)(t * 0.00095)) + groove_roll + purr_roll + e->idle_tilt;
    float rcos = cosf(roll), rsin = sinf(roll);
    float groove_x = cosf(v_ph) * 0.035f * v_lvl * sens * sway_mul;
    float purr_vib = purr * 0.005f * sinf((float)(t * 0.048));
    float hx_off = e->yaw * 0.125f + groove_x + purr_vib;
    float hy_off = e->pitch * 0.095f + breath * 0.65f + e->bob_y + (vs == 3 ? 0.020f * sinf(v_ph * 0.6f) * v_lvl : 0.0f);
    float gaze_x = e->yaw * 0.052f;
    float gaze_y = e->pitch * 0.038f - e->bob_y * 0.16f;
    float beat_glow = cfg->music_glow ? clamp01((v_beat * (vs == 2 ? 0.68f : 0.45f) + v_bass * 0.22f + v_treb * (vs == 2 || vs == 4 ? 0.34f : 0.12f)) * sens + purr * 0.22f) : (purr * 0.16f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;
    float aura_wave = (vs == 4 && v_lvl > 0.04f) ? fmodf(v_ph * 0.28f, 1.0f) : -1.0f;

    /* Friendly, expressive cat pupils (pulse slightly on bass hits & happy purrs!) */
    float pupil_open = clamp01((e->pupil - 0.175f) / 0.145f + v_beat * 0.24f * sens + purr * 0.16f);
    float slit_w, slit_h, slit_pw;
    if (style == 3 || style == 5) {
        /* Mocha Kitten & Midnight Cat: big adorable glossy round-oval pupils */
        slit_w = mixf(0.050f, 0.072f, pupil_open);
        slit_h = mixf(0.062f, 0.076f, pupil_open);
        slit_pw = 1.92f;
    } else if (style == 4) {
        /* Holo-Cat: sleek glowing almond tech pupil */
        slit_w = mixf(0.026f, 0.054f, pupil_open);
        slit_h = mixf(0.054f, 0.064f, pupil_open);
        slit_pw = mixf(1.25f, 1.85f, pupil_open);
    } else {
        /* Tabby, Lynx, Siamese: warm expressive vertical almond pupil */
        slit_w = mixf(0.028f, 0.058f, pupil_open);
        slit_h = mixf(0.056f, 0.066f, pupil_open);
        slit_pw = mixf(1.15f, 1.85f, pupil_open);
    }

    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.45f : 0.0f;
    float halo_pulse = cfg->halo ? (0.16f + 0.08f * sinf((float)(t * 0.0022))) : 0.0f;
    float orbit_a = (float)(t * 0.0020);
    float orb_x = cfg->orbit ? 0.040f * cosf(orbit_a) : 0.0f;
    float orb_y = cfg->orbit ? 0.030f * sinf(orbit_a) : 0.0f;
    float lamp_x = e->studio_light * e->target_x * 0.35f;
    float lamp_y = e->studio_light * e->target_y * 0.25f;

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float raw_py = (v - 0.50f) * 1.26f; /* extra headroom prevents invisible ceiling/floor clip */
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f * 1.26f;
            float grain = e->grid[row_off + i].grain;

            /* Soft chest/neck bust (stays anchored below the bobbing head so the groove reads super clearly!) */
            float bx = raw_px - hx_off * 0.28f;
            float by = raw_py - 0.34f - breath * 0.9f - e->bob_y * 0.25f;
            float bust_w = (style == 1) ? 0.44f : ((style == 2) ? 0.31f : ((style == 3) ? 0.38f : 0.36f));
            float d_bust = (hypotf(bx / bust_w, (by - 0.14f) / 0.30f) - 1.0f) * 0.28f;
            float bust_fade = 1.0f - smoothf((by + 0.03f) / 0.16f);

            /* Apply gentle curious head-tilt rotation around head center (0, 0.02) */
            float rx0 = raw_px, ry0 = raw_py - 0.02f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.02f;

            /* 3D layered coordinates: ears (back) -> head (mid) -> eyes (front-mid) -> snout/whiskers (front) */
            float ex_p = px - hx_off * 0.55f;
            float ey_p = py - hy_off * 0.55f;
            float hx_p = px - hx_off * 0.90f;
            float hy_p = py - hy_off * 0.90f;
            float ix_p = px - hx_off * 1.18f;
            float iy_p = py - hy_off * 1.18f;
            float sx_p = px - hx_off * 1.48f;
            float sy_p = py - hy_off * 1.42f;

            float ax_e = fabsf(ex_p);
            float ax_h = fabsf(hx_p);
            float ax_s = fabsf(sx_p);

            /* Per-ear curious twitch + natural organic rounded ear contours */
            float tw = (ex_p > 0.0f) ? ear_tw_r : ear_tw_l;
            float d_ear, d_inner_ear, d_head, d_tuft = 1.0f;

            if (style == 1) {
                /* 1. SNOW LYNX: Tall soft-tipped ears + feathered lynx tufts + plush wide cheek ruffs */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.125f, -0.215f, 0.340f, -0.105f, 0.320f + tw, -0.400f + tw * 0.6f) - 0.022f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.165f, -0.212f, 0.305f, -0.135f, 0.298f + tw, -0.345f + tw * 0.6f) - 0.012f;
                d_tuft = cat_sd_triangle(ax_e, ey_p, 0.298f + tw, -0.395f + tw * 0.6f, 0.342f + tw, -0.395f + tw * 0.6f, 0.335f + tw * 1.3f, -0.468f + tw * 0.8f) - 0.006f;
                float d_cran = (hypotf(hx_p / 0.325f, (hy_p + 0.030f) / 0.245f) - 1.0f) * 0.26f;
                float d_ruff = (hypotf((ax_h - 0.190f) / 0.255f, (hy_p - 0.095f) / 0.155f) - 1.0f) * 0.20f;
                float d_chin = (hypotf(sx_p / 0.185f, (sy_p - 0.155f) / 0.165f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_ruff, 0.085f), d_chin, 0.075f);
                d_head = cat_smin(d_face, cat_smin(d_ear, d_tuft, 0.022f), 0.038f);
            } else if (style == 2) {
                /* 2. VELVET SIAMESE: Graceful slender oval-wedge head + tall elegant curved ears */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.115f, -0.205f, 0.365f, -0.075f, 0.395f + tw, -0.395f + tw * 0.6f) - 0.024f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.155f, -0.200f, 0.330f, -0.110f, 0.358f + tw, -0.340f + tw * 0.6f) - 0.014f;
                float d_cran = (hypotf(hx_p / 0.295f, (hy_p + 0.040f) / 0.245f) - 1.0f) * 0.25f;
                float d_cheek = (hypotf((ax_h - 0.110f) / 0.220f, (hy_p - 0.045f) / 0.185f) - 1.0f) * 0.21f;
                float d_chin = (hypotf(sx_p / 0.145f, (sy_p - 0.155f) / 0.170f) - 1.0f) * 0.17f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.075f), d_chin, 0.075f);
                d_head = cat_smin(d_face, d_ear, 0.036f);
            } else if (style == 3) {
                /* 3. MOCHA KITTEN (Kawaii): Soft plush round head + cute rounded baby ears */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.140f, -0.215f, 0.335f, -0.100f, 0.285f + tw, -0.325f + tw * 0.5f) - 0.036f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.175f, -0.210f, 0.300f, -0.132f, 0.272f + tw, -0.288f + tw * 0.5f) - 0.018f;
                float d_cran = (hypotf(hx_p / 0.355f, (hy_p + 0.015f) / 0.265f) - 1.0f) * 0.28f;
                float d_cheek = (hypotf((ax_h - 0.155f) / 0.265f, (hy_p - 0.075f) / 0.195f) - 1.0f) * 0.22f;
                float d_chin = (hypotf(sx_p / 0.200f, (sy_p - 0.135f) / 0.160f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.105f), d_chin, 0.085f);
                d_head = cat_smin(d_face, d_ear, 0.046f);
            } else if (style == 4) {
                /* 4. HOLO-CAT (Friendly Cyber Companion): Smooth futuristic sleek curves + glowing accent ears */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.125f, -0.210f, 0.355f, -0.095f, 0.340f + tw, -0.390f + tw * 0.5f) - 0.020f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.170f, -0.205f, 0.315f, -0.125f, 0.318f + tw, -0.335f + tw * 0.5f) - 0.010f;
                float d_cran = (hypotf(hx_p / 0.335f, (hy_p + 0.030f) / 0.245f) - 1.0f) * 0.26f;
                float d_cheek = (hypotf((ax_h - 0.140f) / 0.245f, (hy_p - 0.060f) / 0.180f) - 1.0f) * 0.21f;
                float d_chin = (hypotf(sx_p / 0.170f, (sy_p - 0.145f) / 0.155f) - 1.0f) * 0.17f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.075f), d_chin, 0.070f);
                d_head = cat_smin(d_face, d_ear, 0.032f);
            } else if (style == 5) {
                /* 5. MIDNIGHT CAT (Ghibli / Toothless charm): Sleek plush round cheeks + perked curved ears */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.120f, -0.210f, 0.345f, -0.095f, 0.315f + tw, -0.395f + tw * 0.6f) - 0.028f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.165f, -0.205f, 0.305f, -0.130f, 0.295f + tw, -0.338f + tw * 0.6f) - 0.014f;
                float d_cran = (hypotf(hx_p / 0.340f, (hy_p + 0.020f) / 0.255f) - 1.0f) * 0.27f;
                float d_cheek = (hypotf((ax_h - 0.145f) / 0.255f, (hy_p - 0.070f) / 0.190f) - 1.0f) * 0.22f;
                float d_chin = (hypotf(sx_p / 0.185f, (sy_p - 0.140f) / 0.160f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.095f), d_chin, 0.080f);
                d_head = cat_smin(d_face, d_ear, 0.042f);
            } else {
                /* 0. COZY TABBY: Soft approachable round-almond domestic cat */
                d_ear = cat_sd_triangle(ax_e, ey_p, 0.128f, -0.215f, 0.340f, -0.102f, 0.312f + tw, -0.375f + tw * 0.6f) - 0.026f;
                d_inner_ear = cat_sd_triangle(ax_e, ey_p, 0.168f, -0.212f, 0.305f, -0.135f, 0.292f + tw, -0.325f + tw * 0.6f) - 0.014f;
                float d_cran = (hypotf(hx_p / 0.335f, (hy_p + 0.025f) / 0.250f) - 1.0f) * 0.27f;
                float d_cheek = (hypotf((ax_h - 0.142f) / 0.260f, (hy_p - 0.072f) / 0.190f) - 1.0f) * 0.22f;
                float d_chin = (hypotf(sx_p / 0.182f, (sy_p - 0.150f) / 0.168f) - 1.0f) * 0.18f;
                float d_face = cat_smin(cat_smin(d_cran, d_cheek, 0.090f), d_chin, 0.075f);
                d_head = cat_smin(d_face, d_ear, 0.040f);
            }

            /* Merge head with soft furry neck/chest bust */
            float d_total = cat_smin(d_head, d_bust, 0.055f);

            /* Silky fur edge modulation (soft velvet instead of jagged static!) */
            float ang = atan2f(hy_p, hx_p);
            float fur_n = noise2(cosf(ang) * 20.0f + hx_p * 10.0f, sinf(ang) * 20.0f + hy_p * 10.0f);
            float tuft_amp = (style == 4) ? 0.005f : ((style == 1 || style == 3) ? 0.024f : 0.016f);
            float fur_tuft = (fur_n - 0.5f) * tuft_amp;
            float head_cov = smoothf((-(d_head + fur_tuft)) / 0.028f);
            float bust_cov = smoothf((-(d_total + fur_tuft)) / 0.032f) * (raw_py > 0.24f ? bust_fade : 1.0f);
            float body_cov = head_cov > bust_cov ? head_cov : bust_cov;

            float l = 0.0f, h = 0.25f;
            float alpha_cov = body_cov;
            int region = 0;

            if (body_cov > 0.005f) {
                /* Soft studio 3D dome lighting + warm silhouette rim-light halo (eliminates creepy harsh darkness!) */
                float nz_h = sqrtf(clamp01(1.0f - (hx_p * hx_p * 2.2f + hy_p * hy_p * 2.8f)));
                float fur_silk = 0.5f + 0.5f * sinf(ang * 34.0f + fur_n * 3.8f + hypotf(hx_p, hy_p) * 22.0f);
                float light_d = expf(-((hx_p + 0.08f - lamp_x) * (hx_p + 0.08f - lamp_x) + (hy_p + 0.16f - lamp_y) * (hy_p + 0.16f - lamp_y)) * 3.2f);
                /* Warm moonlit/studio rim light hugging the outer silhouette (+ music beat pulse!) */
                float rim_glow = expf(-powf((d_total + 0.016f) / 0.030f, 2.0f)) * ((style == 5 ? 0.52f : (style == 4 ? 0.44f : 0.26f)) + beat_glow * 0.52f);
                /* Soft shadow directly under the chin separating head from fluffy chest */
                float neck_sh = (head_cov < 0.85f && raw_py > 0.18f) ? (1.0f - 0.35f * expf(-powf((d_head - 0.02f) / 0.045f, 2.0f))) : 1.0f;
                /* Soft bright chest ruff bib */
                float chest_bib = (raw_py > 0.22f) ? expf(-(powf(bx / 0.15f, 2.0f) + powf((raw_py - 0.36f) / 0.13f, 2.0f))) : 0.0f;

                float stripe = 0.0f;
                float base_l = 0.0f;

                if (style == 1) {
                    /* SNOW LYNX: Gentle warm snow-lynx spots + soft ear tips + plush bright ruffs */
                    float spot_n = noise2(hx_p * 14.0f + 2.1f, hy_p * 14.0f - 1.3f);
                    float spots = smoothf((spot_n - 0.64f) / 0.16f) * 0.42f;
                    stripe = spots;
                    if (d_tuft < 0.010f && ey_p < -0.36f) stripe = 0.72f;
                    float ruff_hl = smoothf((ax_h - 0.20f) / 0.14f) * smoothf((0.24f - fabsf(hy_p - 0.10f)) / 0.12f) * 0.20f;
                    base_l = (0.34f + 0.36f * nz_h + 0.14f * fur_silk + 0.08f * grain + ruff_hl) * (0.82f + 0.22f * light_d);
                    base_l *= (1.0f - 0.48f * stripe);
                } else if (style == 2) {
                    /* VELVET SIAMESE: Silky cream coat + soft feathered velvety mask & ears */
                    float mask_d = hypotf(sx_p / 0.205f, (sy_p - 0.045f) / 0.165f);
                    float face_mask = 1.0f - smoothf((mask_d - 0.55f) / 0.58f);
                    float ear_mask = (d_ear < 0.025f && ey_p < -0.14f) ? smoothf((-ey_p - 0.14f) / 0.18f) : 0.0f;
                    stripe = clamp01(face_mask * 0.64f + ear_mask * 0.62f);
                    base_l = (0.48f + 0.32f * nz_h + 0.10f * fur_silk + 0.06f * grain) * (0.84f + 0.20f * light_d);
                    base_l *= (1.0f - 0.54f * stripe);
                } else if (style == 3) {
                    /* MOCHA KITTEN: Ultra-soft plush pastel fur + rosy cheek blush + bright chest bib */
                    base_l = (0.40f + 0.36f * nz_h + 0.12f * fur_silk + 0.06f * grain) * (0.85f + 0.20f * light_d);
                    float blush = expf(-(powf((ax_s - 0.205f) / 0.068f, 2.0f) + powf((sy_p - 0.088f) / 0.040f, 2.0f)));
                    base_l = clamp01(base_l + 0.20f * blush);
                } else if (style == 4) {
                    /* HOLO-CAT: Sleek smooth companion chassis + soft glowing accent chevrons + collar light */
                    float scan = 0.95f + 0.05f * sinf((float)j * 1.8f + (float)(t * 0.004));
                    float cheek_gl = (ax_h > 0.19f && ax_h < 0.33f)
                        ? expf(-powf((hy_p - (0.07f + (ax_h - 0.19f) * 0.25f)) / 0.011f, 2.0f)) : 0.0f;
                    float brow_gl = (hy_p < -0.14f && hy_p > -0.23f)
                        ? expf(-powf((ax_h - (-hy_p - 0.14f) * 0.65f) / 0.012f, 2.0f)) : 0.0f;
                    float collar_gl = (raw_py > 0.26f && raw_py < 0.34f && fabsf(bx) < 0.18f)
                        ? expf(-powf((raw_py - 0.295f - bx * bx * 0.9f) / 0.011f, 2.0f)) : 0.0f;
                    float gl = clamp01(cheek_gl * 0.85f + brow_gl + collar_gl);
                    base_l = (0.28f + 0.36f * nz_h + 0.06f * grain) * scan * (0.84f + 0.22f * light_d);
                    if (gl > 0.15f) {
                        base_l = clamp01(base_l + gl * 0.62f);
                        if (gl > 0.42f && use_regions) region = 1;
                    }
                } else if (style == 5) {
                    /* MIDNIGHT CAT (Ghibli black cat): Velvety obsidian coat bathed in silky moonlit rim-light! */
                    base_l = (0.14f + 0.24f * nz_h + 0.10f * fur_silk + 0.05f * grain) * (0.80f + 0.26f * light_d);
                    stripe = 0.52f;
                } else {
                    /* 0. COZY TABBY: Soft gentle tabby M-mark + warm cheek stripes */
                    if (hy_p < -0.10f && ax_h < 0.21f) {
                        float m1 = expf(-powf((ax_h - 0.00f) / 0.022f, 2.0f));
                        float m2 = expf(-powf((ax_h - (0.068f + (-hy_p - 0.10f) * 0.14f)) / 0.024f, 2.0f));
                        float m3 = expf(-powf((ax_h - (0.138f + (-hy_p - 0.10f) * 0.20f)) / 0.026f, 2.0f));
                        float m_mask = smoothf((-hy_p - 0.10f) / 0.05f) * smoothf((0.25f + hy_p) / 0.06f);
                        stripe = clamp01((m1 * 0.72f + m2 * 0.76f + m3 * 0.64f) * m_mask);
                    }
                    if (ax_h > 0.19f && hy_p > -0.02f && hy_p < 0.19f) {
                        float cs1 = expf(-powf((hy_p - (0.035f + (ax_h - 0.19f) * 0.14f)) / 0.022f, 2.0f));
                        float cs2 = expf(-powf((hy_p - (0.115f + (ax_h - 0.19f) * 0.16f)) / 0.022f, 2.0f));
                        float cs = clamp01((cs1 * 0.70f + cs2 * 0.62f) * smoothf((ax_h - 0.19f) / 0.06f));
                        if (cs > stripe) stripe = cs;
                    }
                    base_l = (0.32f + 0.36f * nz_h + 0.14f * fur_silk + 0.08f * grain) * (0.82f + 0.22f * light_d);
                    base_l *= (1.0f - 0.48f * stripe);
                }

                /* Soft muzzle cheeks + bright fluffy chest bib + rim halo */
                float pad_gain = (style == 2 || style == 4) ? 0.08f : (style == 5 ? 0.10f : 0.24f);
                float muzzle_pad = expf(-(powf((ax_s - 0.055f) / 0.072f, 2.0f) + powf((sy_p - 0.150f) / 0.054f, 2.0f)));
                float chin_hl = expf(-(powf(sx_p / 0.085f, 2.0f) + powf((sy_p - 0.215f) / 0.048f, 2.0f)));
                base_l = clamp01((base_l + pad_gain * muzzle_pad + (pad_gain * 0.55f) * chin_hl + (style == 5 ? 0.08f : 0.22f) * chest_bib) * neck_sh + rim_glow);
                h = clamp01(0.22f + 0.48f * stripe + 0.14f * (1.0f - fur_silk) - 0.22f * muzzle_pad - 0.25f * rim_glow);

                /* Soft cozy inner ear hollow with gentle ear-fluff */
                if (d_ear < 0.018f && ey_p < -0.10f) {
                    if (d_inner_ear < 0.0f) {
                        float in_cov = smoothf((-d_inner_ear) / 0.022f);
                        float fluff = 0.5f + 0.5f * sinf(ax_e * 62.0f + ey_p * 30.0f + fur_n * 3.0f);
                        float inner_l = (style == 4)
                            ? (0.58f + 0.28f * expf(-powf((ax_e - 0.25f) / 0.05f, 2.0f)))
                            : ((style == 5 ? 0.26f : 0.42f) + 0.24f * fluff);
                        base_l = mixf(base_l, inner_l, in_cov * 0.80f);
                        h = mixf(h, style == 4 ? 0.10f : 0.25f, in_cov);
                        if (in_cov > 0.35f && use_regions) region = (style == 4) ? 1 : 2;
                    }
                }

                l = base_l * body_cov;

                /* Only draw facial features inside the head */
                if (head_cov > 0.15f) {
                    /* Cute soft rounded button/heart cat nose (gentle warm highlight, never harsh black!) */
                    float nw = (style == 3 || style == 5) ? 0.030f : 0.038f;
                    float ny0 = (style == 3) ? 0.102f : 0.096f;
                    float ny1 = (style == 3) ? 0.128f : 0.130f;
                    float d_nose = cat_sd_triangle(sx_p, sy_p, -nw, ny0, nw, ny0, 0.0f, ny1) - 0.010f;
                    if (d_nose < 0.010f) {
                        float n_cov = smoothf((0.004f - d_nose) / 0.010f);
                        float n_glint = expf(-(powf((sx_p + 0.008f) / 0.018f, 2.0f) + powf((sy_p - ny0 - 0.004f) / 0.010f, 2.0f)));
                        float n_l = (style == 4 ? 0.55f : 0.32f) + 0.52f * n_glint;
                        l = mixf(l, clamp01(n_l), n_cov);
                        h = mixf(h, 0.35f - 0.25f * n_glint, n_cov);
                        if (n_cov > 0.35f && use_regions) region = (style == 4) ? 1 : 2;
                    }

                    /* Gentle happy ':3' cat smile */
                    if (sy_p > 0.126f && sy_p < 0.215f && ax_s < 0.118f) {
                        float mw = (style == 3) ? 0.100f : 0.088f;
                        float phil = (sy_p < 0.168f) ? expf(-powf(ax_s / 0.007f, 2.0f)) : 0.0f;
                        float t_m = clamp01(ax_s / mw);
                        float mouth_y = 0.178f - 0.022f * cosf(t_m * (float)M_PI * 1.35f) - 0.012f * t_m * t_m;
                        float mouth_curve = expf(-powf((sy_p - mouth_y) / 0.0075f, 2.0f)) * smoothf((mw + 0.010f - ax_s) / 0.022f);
                        float m_dark = clamp01(phil * 0.75f + mouth_curve * 0.85f);
                        l *= (1.0f - 0.68f * m_dark);
                    }

                    /* TWO EXPRESSIVE, WARM, LUMINOUS CAT EYES */
                    float eye_side = (ix_p >= 0.0f) ? 1.0f : -1.0f;
                    float eye_sep = (style == 3) ? 0.155f : ((style == 2) ? 0.148f : 0.160f);
                    float eye_y0 = (style == 3 || style == 5) ? -0.008f : -0.020f;
                    float ex_loc = ix_p - eye_side * eye_sep;
                    float ey_loc = iy_p - eye_y0;
                    float tilt_k = (style == 3 || style == 5) ? 0.07f : ((style == 2) ? 0.20f : ((style == 1) ? 0.18f : 0.13f));
                    float tilt_s = tilt_k * eye_side, tilt_c = sqrtf(1.0f - tilt_k * tilt_k);
                    float rx = ex_loc * tilt_c + ey_loc * tilt_s;
                    float ry = -ex_loc * tilt_s + ey_loc * tilt_c;

                    float ew = (style == 3 || style == 5) ? 0.118f : 0.112f;
                    float eh_base = (style == 3) ? 0.098f : ((style == 5) ? 0.090f : ((style == 1) ? 0.068f : 0.076f));
                    float eh = eh_base * (1.0f - 0.34f * squint) * (1.0f + breath * 1.2f);
                    float nx_e = rx / ew;
                    if (fabsf(nx_e) < 1.18f && fabsf(ry) < 0.140f) {
                        float arch_x = clamp01(1.0f - nx_e * nx_e);
                        float eye_shut = ((eye_side > 0.0f && e->wink_side == 1) || (eye_side < 0.0f && e->wink_side == 0))
                                       ? fmaxf(shut, wink_amt) : shut;
                        float open_h = eh * powf(arch_x, (style == 3 || style == 5) ? 0.56f : 0.66f) * (1.0f - eye_shut);
                        float lid_top = -open_h;
                        /* Gentle smiling lower lid curve (+ joyful '^ ^' crescent during purr & music peaks!) */
                        float smile_lift = happy * 0.052f * powf(arch_x, 0.78f);
                        float lid_bot = open_h * 0.88f - 0.008f * (1.0f - arch_x) - smile_lift;

                        if (fabsf(nx_e) < 1.0f && ry >= lid_top && ry <= lid_bot && open_h > 0.002f) {
                            /* INSIDE CAT EYE! */
                            if (use_regions) region = 1;
                            float gx = rx - gaze_x;
                            float gy = ry - gaze_y;
                            float ir = hypotf(gx, gy);
                            float ia = atan2f(gy, gx);

                            float i_fine = noise2(cosf(ia) * 32.0f + ir * 14.0f, sinf(ia) * 32.0f + ir * 14.0f);
                            float spokes = 0.5f + 0.5f * sinf(34.0f * ia + 1.6f * sinf(ia * 7.0f) + ir * 22.0f);

                            /* Pixar/Ghibli eye lighting secret: soft upper-lid cast shadow + warm glowing lower-iris caustic crescent! */
                            float v_eye_pos = (ry - lid_top) / (lid_bot - lid_top + 0.001f);
                            float upper_cast = 0.48f + 0.52f * smoothf(v_eye_pos / 0.42f);
                            float lower_caustic = expf(-powf((v_eye_pos - 0.78f) / 0.24f, 2.0f)) * expf(-powf(gx / 0.075f, 2.0f)) * (0.38f + 0.18f * e->studio_dark + beat_glow * 0.42f);
                            float limbal = smoothf((ir - (style == 3 ? 0.086f : 0.074f)) / 0.022f);

                            l = clamp01(((0.38f + 0.26f * i_fine + 0.20f * spokes + 0.06f * grain) * upper_cast + lower_caustic) * (1.0f - 0.52f * limbal));
                            h = clamp01(0.16f + 0.44f * (1.0f - i_fine) + 0.28f * limbal - 0.36f * lower_caustic);

                            if (style == 4) {
                                l = clamp01(l + expf(-fabsf(ir - 0.052f) * 130.0f) * 0.42f);
                            }
                            if (halo_pulse > 0.0f) {
                                l = clamp01(l + halo_pulse * expf(-fabsf(ir - 0.062f) * 85.0f));
                            }
                            if (ring_sin > 0.0f) {
                                float rc = 1.0f - fabsf(ir - ring_age * 0.11f - 0.008f) / 0.010f;
                                if (rc > 0.0f) l = clamp01(l + 0.45f * rc * ring_sin);
                            }
                            if (cfg->orbit) {
                                float od = hypotf(gx - orb_x, gy - orb_y);
                                l = clamp01(l + 0.80f * expf(-od * od * 4500.0f));
                            }

                            /* Expressive friendly pupil */
                            float p_nx = fabsf(gx) / slit_w;
                            float p_ny = fabsf(gy) / slit_h;
                            float p_d = sqrtf(powf(p_nx, slit_pw) + p_ny * p_ny);
                            if (p_d < 1.10f) {
                                float p_cov = smoothf((p_d - 0.90f) / 0.20f);
                                float haze = (e->fog > 0.001f) ? (e->fog * 0.65f) : 0.0f;
                                l = mixf(0.025f + haze, l, p_cov);
                                h = mixf(0.14f, h, p_cov);
                            }

                            /* Big lively twin glossy catchlights (instantly gives warmth & soul!) */
                            float clx = gx + 0.028f, cly = gy + 0.024f;
                            float g_scale = (style == 3 || style == 5) ? 1450.0f : 2400.0f;
                            float glint = expf(-(clx * clx + cly * cly) * g_scale);
                            float glint2 = 0.72f * expf(-((gx - 0.028f) * (gx - 0.028f) + (gy - 0.024f) * (gy - 0.024f)) * 4600.0f);
                            float glint3 = (style == 3 || style == 5)
                                ? 0.55f * expf(-((gx + 0.006f) * (gx + 0.006f) + (gy - 0.036f) * (gy - 0.036f)) * 5800.0f) : 0.0f;
                            l = clamp01(l + 1.0f * glint + glint2 + glint3);
                            if (glint > 0.22f || glint2 > 0.22f || glint3 > 0.22f) h *= 0.10f;
                        } else {
                            /* Soft delicate upper lash curve only (no harsh creepy raccoon ring!) */
                            if (ry < lid_top) {
                                float edge_y = lid_top - ry;
                                float edge_x = (fabsf(nx_e) > 1.0f) ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                                float liner = 1.0f - smoothf(hypotf(edge_x, edge_y) / 0.013f);
                                l *= (1.0f - 0.68f * liner);
                            } else {
                                float edge_y = ry - lid_bot;
                                float edge_x = (fabsf(nx_e) > 1.0f) ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                                float soft_rim = 1.0f - smoothf(hypotf(edge_x, edge_y) / 0.009f);
                                l *= (1.0f - 0.30f * soft_rim);
                            }
                        }
                    }
                }
            }

            /* GRACEFUL LIVING WHISKERS (3 delicate curved whiskers per cheek that gently sway) */
            if (ax_s > 0.095f && ax_s < 0.66f && sy_p > 0.06f && sy_p < 0.32f) {
                float wt = (ax_s - 0.095f) / 0.54f;
                for (int w = 0; w < 3; w++) {
                    float wf = (float)w;
                    float y0 = 0.136f + wf * 0.020f;
                    float slope = -0.022f + wf * 0.034f;
                    float droop = (style == 4 ? 0.004f : 0.024f) + wf * (style == 4 ? 0.004f : 0.012f);
                    float sway = 0.005f * sinf((float)(t * 0.0022) + wf * 1.5f + (sx_p > 0.0f ? 0.0f : 2.1f));
                    float wy = y0 + slope * wt + droop * wt * wt + sway * wt;
                    float wd = fabsf(sy_p - wy);
                    float max_len = (style == 3 ? 0.72f : 0.90f) - 0.08f * fabsf(wf - 1.0f);
                    if (wt < max_len && wd < 0.0065f) {
                        float fade = (1.0f - wt / max_len) * smoothf(wt / 0.08f);
                        float wh = (1.0f - wd / 0.0065f) * fade;
                        float wl = 0.50f + 0.48f * wh;
                        if (wl > l) {
                            l = wl;
                            h = 0.06f;
                            if (use_regions) region = (style == 4) ? 1 : 2;
                        }
                        if (wh > alpha_cov) alpha_cov = wh;
                    }
                }
            }

            if (sweep_sin > 0.0f && body_cov > 0.1f) {
                l = clamp01(l + sweep_sin * expf(-fabsf(hx_p + 0.34f * hy_p - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            }
            /* Music-reactive neon halo hugging the cat silhouette on beats + Soundwave Aura + Sparkles */
            if (beat_glow > 0.04f && d_total > -0.015f && d_total < 0.085f) {
                float aura = expf(-powf((d_total - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.65f * (raw_py > 0.24f ? bust_fade : 1.0f);
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_total > 0.0f && d_total < 0.34f) {
                float r1 = aura_wave * 0.30f;
                float r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
                float ring_a = expf(-powf((d_total - r1) / 0.018f, 2.0f)) * (1.0f - aura_wave)
                             + expf(-powf((d_total - r2) / 0.018f, 2.0f)) * (1.0f - fmodf(aura_wave + 0.5f, 1.0f));
                float a_val = ring_a * clamp01((v_bass * 0.7f + v_beat * 0.6f + v_treb * 0.4f) * sens) * 0.72f;
                if (a_val > l) { l = a_val; h = 0.22f; if (use_regions) region = 1; }
                if (a_val > alpha_cov) alpha_cov = a_val;
            }
            if ((cfg->sparkles || (vs == 2 && v_treb > 0.28f)) && d_total > 0.02f && d_total < 0.26f) {
                float sp_h = hash2((float)i * 0.73f + floorf((float)(t * 0.0045)), (float)j * 0.91f);
                float sp_gate = (vs == 2 ? (0.988f - 0.022f * v_treb * sens) : (0.991f - 0.014f * v_treb * sens));
                if (sp_h > sp_gate) {
                    float sp_l = clamp01(0.55f + 0.45f * sinf((float)(t * 0.012) + sp_h * 90.0f)) * (0.45f + 0.55f * v_treb);
                    if (sp_l > l) { l = sp_l; h = 0.08f; if (use_regions) region = 1; }
                    if (sp_l > alpha_cov) alpha_cov = sp_l;
                }
            }
            if (cfg->etch) l = clamp01((l - 0.23f) * 1.85f + grain * 0.08f);
            l *= 1.0f - 0.22f * e->studio_dark * (region == 1 ? 0.0f : 1.0f);
            l = clamp01(l);

            e->cell_alpha[row_off + i] = (uint8_t)lrintf(clamp01(alpha_cov * 1.12f) * 255.0f);

            int ch = (int)lrintf(l * 13.0f + grain * 3.0f + (l > 0.55f ? 2.0f : 0.0f));
            if (ch < 0) ch = 0;
            if (ch >= VE_NUM_CHARS) ch = VE_NUM_CHARS - 1;
            int hi = (int)lrintf(clamp01(h) * (HUES - 1));
            int li = (int)lrintf(l * (LEVELS - 1));
            int eff_reg = use_regions ? region : 0;

            size_t tidx = (size_t)(((eff_reg * VE_NUM_CHARS + ch) * HUES + hi) * LEVELS + li);
            const uint32_t *tile = e->tiles + tidx * TILE_STRIDE;

            uint32_t *dst = row_dst_base + i * VE_GW;
            for (int y = 0; y < VE_GH; y++, dst += EYE_W) {
                memcpy(dst, tile + y * VE_GW, VE_GW * sizeof(uint32_t));
            }
        }
    }
}

static FILE *engine_open_utf8_rb(const char *path);

static bool engine_safe_char_id(const char *id) {
    if (!id || !id[0]) return false;
    size_t n = 0;
    for (const char *p = id; *p; p++, n++) {
        if (n >= 48) return false;
        unsigned char c = (unsigned char)*p;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    return n > 0;
}

static void engine_sync_custom_char(Engine *e) {
    if (!e->cfg.custom_char_id[0] || !e->cfg_dir[0]) return;
    if (e->cchar.valid && strcmp(e->cchar.loaded_id, e->cfg.custom_char_id) == 0 && e->cchar.loaded_rev == e->cfg.custom_char_rev) {
        return;
    }
    e->cchar.valid = false;
    snprintf(e->cchar.loaded_id, sizeof(e->cchar.loaded_id), "%s", e->cfg.custom_char_id);
    e->cchar.loaded_rev = e->cfg.custom_char_rev;
    if (!engine_safe_char_id(e->cfg.custom_char_id)) return;

    char path[1150];
#ifdef _WIN32
    snprintf(path, sizeof(path), "%s\\characters\\%s.vgch", e->cfg_dir, e->cfg.custom_char_id);
#else
    snprintf(path, sizeof(path), "%s/characters/%s.vgch", e->cfg_dir, e->cfg.custom_char_id);
#endif
    FILE *f = engine_open_utf8_rb(path);
    if (!f) return;
    uint8_t hdr[64];
    if (fread(hdr, 1, 64, f) != 64 || memcmp(hdr, "VGCH", 4) != 0) { fclose(f); return; }
    int w = (int)((uint16_t)hdr[4] | ((uint16_t)hdr[5] << 8));
    int h = (int)((uint16_t)hdr[6] | ((uint16_t)hdr[7] << 8));
    if (w < 32 || w > 256 || h < 32 || h > 256) { fclose(f); return; }
    size_t need = (size_t)w * (size_t)h * 6u;
    uint8_t *buf = (uint8_t *)malloc(need);
    if (!buf) { fclose(f); return; }
    if (fread(buf, 1, need, f) != need) { free(buf); fclose(f); return; }
    fclose(f);

    free(e->cchar.cells);
    e->cchar.cells = buf;
    e->cchar.w = w;
    e->cchar.h = h;
    e->cchar.color_mode = hdr[8];
    e->cchar.eye_count = hdr[9] > 2 ? 2 : hdr[9];
    e->cchar.eye_shape = hdr[10] > 4 ? 0 : hdr[10];
    e->cchar.flags = hdr[11];
    memcpy(&e->cchar.eye_x[0], hdr + 12, 4);
    memcpy(&e->cchar.eye_y[0], hdr + 16, 4);
    memcpy(&e->cchar.eye_x[1], hdr + 20, 4);
    memcpy(&e->cchar.eye_y[1], hdr + 24, 4);
    memcpy(&e->cchar.eye_w, hdr + 28, 4);
    memcpy(&e->cchar.eye_h, hdr + 32, 4);
    memcpy(&e->cchar.eye_tilt, hdr + 36, 4);
    if (!(e->cchar.eye_w >= 0.03f && e->cchar.eye_w <= 0.30f)) e->cchar.eye_w = 0.112f;
    if (!(e->cchar.eye_h >= 0.02f && e->cchar.eye_h <= 0.25f)) e->cchar.eye_h = 0.082f;
    if (!(e->cchar.eye_tilt >= -0.45f && e->cchar.eye_tilt <= 0.45f)) e->cchar.eye_tilt = 0.10f;
    e->cchar.valid = true;
}

static inline void cc_sample_cell(const CustomChar *cc, float u, float v, float *r, float *g, float *b, float *a, int *reg, float *lum) {
    if (u < 0.0f || u >= 1.0f || v < 0.0f || v >= 1.0f) {
        *r = *g = *b = *a = *lum = 0.0f; *reg = 0; return;
    }
    float fx = u * (float)(cc->w - 1);
    float fy = v * (float)(cc->h - 1);
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = x0 + 1 < cc->w ? x0 + 1 : cc->w - 1;
    int y1 = y0 + 1 < cc->h ? y0 + 1 : cc->h - 1;
    float tx = fx - (float)x0, ty = fy - (float)y0;
    const uint8_t *p00 = cc->cells + ((size_t)y0 * (size_t)cc->w + (size_t)x0) * 6u;
    const uint8_t *p10 = cc->cells + ((size_t)y0 * (size_t)cc->w + (size_t)x1) * 6u;
    const uint8_t *p01 = cc->cells + ((size_t)y1 * (size_t)cc->w + (size_t)x0) * 6u;
    const uint8_t *p11 = cc->cells + ((size_t)y1 * (size_t)cc->w + (size_t)x1) * 6u;
    float w00 = (1.0f - tx) * (1.0f - ty), w10 = tx * (1.0f - ty), w01 = (1.0f - tx) * ty, w11 = tx * ty;
    *r   = (p00[0]*w00 + p10[0]*w10 + p01[0]*w01 + p11[0]*w11);
    *g   = (p00[1]*w00 + p10[1]*w10 + p01[1]*w01 + p11[1]*w11);
    *b   = (p00[2]*w00 + p10[2]*w10 + p01[2]*w01 + p11[2]*w11);
    *a   = (p00[3]*w00 + p10[3]*w10 + p01[3]*w01 + p11[3]*w11) * (1.0f / 255.0f);
    *lum = (p00[5]*w00 + p10[5]*w10 + p01[5]*w01 + p11[5]*w11) * (1.0f / 255.0f);
    int rx = (tx > 0.5f) ? x1 : x0, ry = (ty > 0.5f) ? y1 : y0;
    int rg = cc->cells[((size_t)ry * (size_t)cc->w + (size_t)rx) * 6u + 4u];
    *reg = (rg >= 0 && rg <= 2) ? rg : 0;
}

static void render_custom_char_frame(Engine *e, double t) {
    const Config *cfg = &e->cfg;
    const CustomChar *cc = &e->cchar;
    bool use_regions = (cfg->variant > 0) || cfg->custom_palette;
    float shut = clamp01(1.0f - (1.0f - blink_amount(e, t)) * (1.0f - e->lid));
    float sens = cfg->music_sensitivity;
    int vs = cfg->vibe_style;
    float alert_k = (t < e->alert_until) ? clamp01((float)((e->alert_until - t) / 400.0)) : 0.0f;
    float happy = clamp01(e->purr_amt + (e->vibe_lvl > 0.58f && vs != 3 ? (e->vibe_lvl - 0.58f) * 1.4f * fmaxf(0.0f, sinf(e->vibe_phase * 0.5f)) : 0.0f) + e->vibe_mid * (vs == 1 ? 0.25f : 0.0f));
    float drowsy = (cfg->personality == 2 ? 0.30f : 0.0f) + (vs == 3 ? 0.22f * e->vibe_lvl : 0.0f);
    float squint = clamp01((cfg->squint ? 0.36f : 0.0f) + happy * 0.34f + drowsy - alert_k * 0.35f);
    float breath = 0.008f * sinf((float)(t * 0.0017)) + (vs == 2 ? 0.026f : 0.011f) * e->vibe_bass * sens;

    float sway_mul = (vs == 1) ? 1.65f : ((vs == 2) ? 1.35f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float roll = e->yaw * 0.135f + 0.014f * sinf((float)(t * 0.00095))
               + sinf(e->vibe_phase) * (0.115f * e->vibe_lvl + 0.095f * e->vibe_beat) * sens * sway_mul
               + e->purr_amt * 0.065f * sinf((float)(t * 0.0046)) + e->idle_tilt;
    float rcos = cosf(roll), rsin = sinf(roll);
    float inv_sc = 1.0f / (1.0f + breath * 1.3f);

    float hx_off = e->yaw * 0.120f + cosf(e->vibe_phase) * 0.035f * e->vibe_lvl * sens * sway_mul + e->purr_amt * 0.005f * sinf((float)(t * 0.048));
    float hy_off = e->pitch * 0.090f + breath * 0.55f + e->bob_y + (vs == 3 ? 0.020f * sinf(e->vibe_phase * 0.6f) * e->vibe_lvl : 0.0f);
    float gaze_x = e->yaw * 0.052f, gaze_y = e->pitch * 0.038f - e->bob_y * 0.16f;
    float beat_glow = cfg->music_glow ? clamp01((e->vibe_beat * (vs == 2 ? 0.68f : 0.45f) + e->vibe_bass * 0.22f + e->vibe_treble * (vs == 2 || vs == 4 ? 0.34f : 0.12f)) * sens + e->purr_amt * 0.22f) : (e->purr_amt * 0.16f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;

    float p_open = clamp01((e->pupil - 0.175f) / 0.145f + e->vibe_beat * 0.24f * sens + e->purr_amt * 0.16f);
    int es = cc->eye_shape;
    float slit_w = (es == 0 || es == 4) ? mixf(0.050f, 0.072f, p_open) : (es == 1 ? mixf(0.018f, 0.056f, p_open) : (es == 3 ? mixf(0.022f, 0.052f, p_open) : mixf(0.026f, 0.058f, p_open)));
    float slit_h = (es == 0 || es == 4) ? mixf(0.060f, 0.076f, p_open) : mixf(0.054f, 0.066f, p_open);
    float slit_pw = (es == 0 || es == 4) ? 1.92f : (es == 1 ? mixf(0.68f, 1.85f, p_open) : mixf(1.15f, 1.85f, p_open));

    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf(ring_age * (float)M_PI) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf(sweep_age * (float)M_PI) * 0.45f : 0.0f;
    float halo_pulse = cfg->halo ? (0.16f + 0.08f * sinf((float)(t * 0.0022))) : 0.0f;
    float orb_x = cfg->orbit ? 0.040f * cosf((float)(t * 0.0020)) : 0.0f;
    float orb_y = cfg->orbit ? 0.030f * sinf((float)(t * 0.0020)) : 0.0f;
    float lamp_x = e->studio_light * e->target_x * 0.35f, lamp_y = e->studio_light * e->target_y * 0.25f;

    /* Living-Image Motion Flags: bit2=3D Mouse Parallax, bit3=Energy Scan Wave, bit4=Orbiting Sparks */
    bool live_parallax = (cc->flags & 4) != 0;
    bool live_wave     = (cc->flags & 8) != 0;
    bool live_sparks   = (cc->flags & 16) != 0;
    float float_y = live_parallax ? (0.018f * sinf((float)(t * 0.0022))) : 0.0f;
    float wave_pos = live_wave ? (fmodf((float)(t * 0.00055) + e->vibe_phase * 0.04f, 1.9f) - 0.95f) : -9.0f;
    float spark_px[6], spark_py[6], spark_br[6];
    if (live_sparks) {
        for (int sp = 0; sp < 6; sp++) {
            float ang = (float)(t * (0.0008 + 0.00018 * sp)) + (float)sp * 1.0472f;
            float rad_x = 0.56f + 0.14f * sinf((float)(t * 0.0014) + (float)sp * 1.9f);
            float rad_y = 0.36f + 0.08f * cosf((float)(t * 0.0012) + (float)sp * 2.3f);
            spark_px[sp] = cosf(ang) * rad_x;
            spark_py[sp] = sinf(ang) * rad_y - 0.03f * sinf((float)(t * 0.003) + (float)sp);
            spark_br[sp] = (0.55f + 0.45f * sinf((float)(t * 0.0045) + (float)sp * 2.1f)) * (0.65f + 0.65f * beat_glow);
        }
    }
    float rim_energy = (cc->flags & 2) ? fmaxf(beat_glow, 0.22f + 0.10f * sinf((float)(t * 0.0032))) : 0.0f;

    for (int j = 0; j < ROWS; j++) {
        float raw_py = (((float)j + 0.5f) / (float)ROWS - 0.50f) * 1.22f;
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)j * VE_GH * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float raw_px = (((float)i + 0.5f) / (float)COLS - 0.50f) * 1.646f * 1.22f;
            float grain = e->grid[row_off + i].grain;

            float rx0 = (raw_px - hx_off) * inv_sc;
            float ry0 = (raw_py - hy_off - float_y) * inv_sc;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos;
            if (live_parallax) {
                /* Subtle 3D hologram tilt & perspective depth toward mouse cursor */
                float persp = 1.0f / clampf(1.0f - (px * e->yaw * 0.22f + py * e->pitch * 0.22f), 0.80f, 1.24f);
                px = px * persp - e->yaw * 0.045f * (1.0f - clamp01(px * px + py * py));
                py = py * persp - e->pitch * 0.035f * (1.0f - clamp01(px * px + py * py));
            }

            float su = px / 1.646f + 0.50f;
            float sv = py + 0.50f;
            float sr, sg, sb, sa, slum;
            int sreg;
            cc_sample_cell(cc, su, sv, &sr, &sg, &sb, &sa, &sreg, &slum);

            float l = 0.0f, h = 0.25f, alpha_cov = sa;
            int region = sreg;
            bool use_orig_rgb = (cc->color_mode == 1) && (sa > 0.02f);

            if (sa > 0.01f) {
                float lx = live_parallax ? (e->yaw * 0.52f) : lamp_x;
                float ly = live_parallax ? (e->pitch * 0.42f) : lamp_y;
                float light_d = expf(-((px - lx) * (px - lx) + (py + 0.12f - ly) * (py + 0.12f - ly)) * (live_parallax ? 1.8f : 2.4f));
                l = clamp01((slum * (0.84f + (live_parallax ? 0.34f : 0.22f) * light_d) + 0.06f * grain) * sa);
                h = clamp01(0.18f + 0.64f * (1.0f - slum));
                if (live_wave) {
                    float wd = fabsf((px * 0.65f + py * 0.95f) - wave_pos);
                    if (wd < 0.16f) {
                        float wv = expf(-(wd * wd) * 95.0f) * (0.34f + 0.42f * beat_glow);
                        l = clamp01(l + wv);
                        if (wv > 0.22f && use_regions) { region = 1; h *= 0.45f; }
                    }
                }
            }

            /* Beat-synced silhouette neon aura around custom character edges */
            if (rim_energy > 0.04f && sa < 0.85f && su > 0.02f && su < 0.98f && sv > 0.02f && sv < 0.98f) {
                float nr, ng, nb, na1, na2, na3, na4, nl; int nreg;
                cc_sample_cell(cc, su + 0.022f, sv, &nr, &ng, &nb, &na1, &nreg, &nl);
                cc_sample_cell(cc, su - 0.022f, sv, &nr, &ng, &nb, &na2, &nreg, &nl);
                cc_sample_cell(cc, su, sv + 0.032f, &nr, &ng, &nb, &na3, &nreg, &nl);
                cc_sample_cell(cc, su, sv - 0.032f, &nr, &ng, &nb, &na4, &nreg, &nl);
                float nmax = fmaxf(fmaxf(na1, na2), fmaxf(na3, na4));
                float edge = clamp01(nmax - sa);
                if (edge > 0.05f) {
                    float aura = edge * rim_energy * 0.78f;
                    if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; use_orig_rgb = false; }
                    if (aura > alpha_cov) alpha_cov = aura;
                }
            }

            /* Orbiting floating ASCII aura sparks */
            if (live_sparks && sa < 0.4f) {
                for (int sp = 0; sp < 6; sp++) {
                    float d2 = (raw_px - spark_px[sp]) * (raw_px - spark_px[sp]) + (raw_py - spark_py[sp]) * (raw_py - spark_py[sp]);
                    if (d2 < 0.0018f) {
                        float sp_l = expf(-d2 * 1650.0f) * spark_br[sp];
                        if (sp_l > l) { l = clamp01(sp_l); h = 0.08f; if (use_regions) region = 1; use_orig_rgb = false; }
                        if (sp_l > alpha_cov) alpha_cov = clamp01(sp_l * 1.4f);
                    }
                }
            }

            /* Optional animated whiskers */
            if ((cc->flags & 1) && fabsf(px) > 0.095f && fabsf(px) < 0.66f && py > 0.06f && py < 0.32f) {
                float ax_s = fabsf(px);
                float wt = (ax_s - 0.095f) / 0.54f;
                for (int w = 0; w < 3; w++) {
                    float wy = 0.136f + (float)w * 0.020f + (-0.022f + (float)w * 0.034f) * wt
                             + (0.024f + (float)w * 0.012f) * wt * wt
                             + 0.005f * sinf((float)(t * 0.0022) + (float)w * 1.5f + (px > 0.0f ? 0.0f : 2.1f)) * wt;
                    float wd = fabsf(py - wy), mlen = 0.90f - 0.08f * fabsf((float)w - 1.0f);
                    if (wt < mlen && wd < 0.0065f) {
                        float wh = (1.0f - wd / 0.0065f) * (1.0f - wt / mlen) * smoothf(wt / 0.08f);
                        float wl = 0.50f + 0.48f * wh;
                        if (wl > l) { l = wl; h = 0.06f; if (use_regions) region = 2; use_orig_rgb = false; }
                        if (wh > alpha_cov) alpha_cov = wh;
                    }
                }
            }

            /* Placed Living Eyes (0, 1, or 2) with cursor gaze tracking, blinking & happy purr! */
            for (int ek = 0; ek < cc->eye_count; ek++) {
                float ex_l = px - cc->eye_x[ek];
                float ey_l = py - cc->eye_y[ek];
                float eside = (cc->eye_count == 2) ? (ek == 0 ? -1.0f : 1.0f) : 1.0f;
                float tk = cc->eye_tilt;
                float ts = tk * eside, tc = sqrtf(fmaxf(0.1f, 1.0f - tk * tk));
                float erx = ex_l * tc + ey_l * ts, ery = -ex_l * ts + ey_l * tc;
                float ew = cc->eye_w;
                float eh = cc->eye_h * (1.0f - 0.34f * squint) * (1.0f + breath * 1.2f);
                float nx_e = erx / ew;
                if (fabsf(nx_e) < 1.16f && fabsf(ery) < eh * 1.65f + 0.03f) {
                    float arch_x = clamp01(1.0f - nx_e * nx_e);
                    float pow_k = (es == 0 || es == 4) ? 0.56f : (es == 3 ? 0.44f : 0.68f);
                    float eye_shut = (cc->eye_count == 2 && ek == e->wink_side) ? fmaxf(shut, wink_amt) : shut;
                    float open_h = eh * powf(arch_x, pow_k) * (1.0f - eye_shut);
                    float l_top = -open_h;
                    float l_bot = open_h * 0.90f - 0.006f * (1.0f - arch_x) - happy * (eh * 0.62f) * powf(arch_x, 0.78f);
                    if (fabsf(nx_e) < 1.0f && ery >= l_top && ery <= l_bot && open_h > 0.002f) {
                        if (use_regions) region = 1;
                        use_orig_rgb = false;
                        float gx = erx - gaze_x, gy = ery - gaze_y;
                        float ir = hypotf(gx, gy), ia = atan2f(gy, gx);
                        float i_fine = noise2(cosf(ia) * 32.0f + ir * 14.0f, sinf(ia) * 32.0f + ir * 14.0f);
                        float spokes = 0.5f + 0.5f * sinf(34.0f * ia + 1.6f * sinf(ia * 7.0f) + ir * 22.0f);
                        float v_ep = (ery - l_top) / (l_bot - l_top + 0.001f);
                        float u_cast = 0.48f + 0.52f * smoothf(v_ep / 0.42f);
                        float l_caust = expf(-powf((v_ep - 0.78f) / 0.24f, 2.0f)) * expf(-powf(gx / (ew * 0.68f), 2.0f)) * (0.38f + 0.18f * e->studio_dark + beat_glow * 0.42f);
                        float limbal = smoothf((ir - ew * 0.72f) / 0.022f);
                        l = clamp01(((0.38f + 0.26f * i_fine + 0.20f * spokes + 0.06f * grain) * u_cast + l_caust) * (1.0f - 0.52f * limbal));
                        h = clamp01(0.16f + 0.44f * (1.0f - i_fine) + 0.28f * limbal - 0.36f * l_caust);
                        if (es == 3) l = clamp01(l + expf(-fabsf(ir - ew * 0.45f) * 130.0f) * 0.45f);
                        if (halo_pulse > 0.0f) l = clamp01(l + halo_pulse * expf(-fabsf(ir - ew * 0.56f) * 85.0f));
                        if (ring_sin > 0.0f) { float rc = 1.0f - fabsf(ir - ring_age * 0.11f - 0.008f) / 0.010f; if (rc > 0.0f) l = clamp01(l + 0.45f * rc * ring_sin); }
                        if (cfg->orbit) { float od = hypotf(gx - orb_x, gy - orb_y); l = clamp01(l + 0.80f * expf(-od * od * 4500.0f)); }
                        float sw_s = slit_w * (ew / 0.112f), sh_s = slit_h * (eh / 0.082f);
                        float p_d = sqrtf(powf(fabsf(gx) / fmaxf(0.008f, sw_s), slit_pw) + (gy / fmaxf(0.008f, sh_s)) * (gy / fmaxf(0.008f, sh_s)));
                        if (p_d < 1.10f) {
                            float p_cov = smoothf((p_d - 0.90f) / 0.20f);
                            l = mixf(0.022f + (e->fog > 0.001f ? e->fog * 0.65f : 0.0f), l, p_cov);
                            h = mixf(0.14f, h, p_cov);
                        }
                        float gl = expf(-((gx + ew*0.24f)*(gx + ew*0.24f) + (gy + eh*0.28f)*(gy + eh*0.28f)) * ((es==0||es==4) ? 1450.0f : 2400.0f));
                        float gl2 = 0.72f * expf(-((gx - ew*0.24f)*(gx - ew*0.24f) + (gy - eh*0.28f)*(gy - eh*0.28f)) * 4600.0f);
                        float gl3 = (es == 4) ? 0.65f * expf(-((gx + ew*0.05f)*(gx + ew*0.05f) + (gy - eh*0.40f)*(gy - eh*0.40f)) * 5500.0f) : 0.0f;
                        l = clamp01(l + gl + gl2 + gl3);
                        if (gl > 0.22f || gl2 > 0.22f || gl3 > 0.22f) h *= 0.10f;
                        alpha_cov = 1.0f;
                    } else if (ery < l_top) {
                        float ex = fabsf(nx_e) > 1.0f ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                        float lid_d = 1.0f - smoothf(hypotf(ex, l_top - ery) / 0.013f);
                        l *= 1.0f - 0.68f * lid_d;
                    } else {
                        float ex = fabsf(nx_e) > 1.0f ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                        float lid_d = 1.0f - smoothf(hypotf(ex, ery - l_bot) / 0.009f);
                        l *= 1.0f - 0.30f * lid_d;
                    }
                }
            }

            if (sweep_sin > 0.0f && sa > 0.1f) {
                l = clamp01(l + sweep_sin * expf(-fabsf(px + 0.34f * py - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            }
            if (cfg->etch && l > 0.0f) l = clamp01((l - 0.23f) * 1.85f + grain * 0.08f);
            l *= 1.0f - 0.22f * e->studio_dark * (region == 1 ? 0.0f : 1.0f);
            l = clamp01(l);

            e->cell_alpha[row_off + i] = (uint8_t)lrintf(clamp01(alpha_cov * 1.12f) * 255.0f);

            int ch = (int)lrintf(l * 13.0f + grain * 3.0f + (l > 0.55f ? 2.0f : 0.0f));
            if (ch < 0) ch = 0;
            if (ch >= VE_NUM_CHARS) ch = VE_NUM_CHARS - 1;

            uint32_t *dst = row_dst_base + i * VE_GW;
            if (use_orig_rgb && l > 0.005f) {
                const uint8_t *mask = VE_CHAR_MASKS[ch];
                for (int y = 0; y < VE_GH; y++, dst += EYE_W) {
                    for (int x = 0; x < VE_GW; x++) {
                        float ink = l * (0.14f + 0.86f * ((float)mask[y * VE_GW + x] / 255.0f));
                        float r = 6.0f + ink * sr * 1.15f;
                        float g = 7.0f + ink * sg * 1.15f;
                        float b = 11.0f + ink * sb * 1.15f;
                        apply_color_filters(cfg, ink, &r, &g, &b);
                        dst[x] = (0xFFu << 24) | ((uint32_t)(uint8_t)r << 16) | ((uint32_t)(uint8_t)g << 8) | (uint32_t)(uint8_t)b;
                    }
                }
            } else {
                int hi = (int)lrintf(clamp01(h) * (HUES - 1));
                int li = (int)lrintf(l * (LEVELS - 1));
                int eff_reg = use_regions ? region : 0;
                size_t tidx = (size_t)(((eff_reg * VE_NUM_CHARS + ch) * HUES + hi) * LEVELS + li);
                const uint32_t *tile = e->tiles + tidx * TILE_STRIDE;
                for (int y = 0; y < VE_GH; y++, dst += EYE_W) {
                    memcpy(dst, tile + y * VE_GW, VE_GW * sizeof(uint32_t));
                }
            }
        }
    }
}

static int engine_effective_particle_mode(const Engine *e) {
    int m = e->cfg.ambient_particles;
    if (m == 6) return 0; /* Off */
    if (m >= 1 && m <= 5) return m;
    /* Auto (0): matches the active companion's collection! */
    int cs = e->cfg.cat_style;
    if (cs >= 0 && cs < 15) return 1;  /* Creatures -> Luminous Fireflies */
    if (cs >= 15 && cs < 30) return 3; /* Mecha -> Cyber Matrix Glyphs */
    return 2;                          /* Cosmic & Custom -> Twinkling Stardust + Shooting Stars */
}

static void engine_init_particles(Engine *e) {
    uint32_t s = 0x9E3779B9u;
    for (int i = 0; i < MAX_AMBIENT_PARTICLES; i++) {
        AmbientParticle *p = &e->particles[i];
        /* Stratified Halton-like spread so particles frame the entire screen evenly from frame 1 */
        s = s * 1664525u + 1013904223u;
        float r1 = (float)((s >> 8) & 0xFFFFu) / 65536.0f;
        s = s * 1664525u + 1013904223u;
        float r2 = (float)((s >> 8) & 0xFFFFu) / 65536.0f;
        s = s * 1664525u + 1013904223u;
        float r3 = (float)((s >> 8) & 0xFFFFu) / 65536.0f;
        s = s * 1664525u + 1013904223u;
        float r4 = (float)((s >> 8) & 0xFFFFu) / 65536.0f;

        int col = i % 12;
        int row = i / 12;
        p->x = ((float)col + 0.15f + 0.70f * r1) / 12.0f;
        p->y = ((float)row + 0.15f + 0.70f * r2) / 7.0f;
        p->depth = 0.28f + 0.72f * r3;
        p->size = 0.75f + 0.90f * r4;
        p->vx = (r1 - 0.5f) * 0.022f;
        p->vy = -0.008f - 0.022f * r2;
        p->phase = r4 * 6.283185f;
        p->freq = 1.15f + 2.45f * r3;
        p->glyph = (uint8_t)(i & 15);
    }
    memset(e->streaks, 0, sizeof(e->streaks));
    /* Seed one gentle cosmic shooting star ready for visual vitality */
    e->streaks[0].active = true;
    e->streaks[0].x = 0.14f;
    e->streaks[0].y = 0.15f;
    e->streaks[0].vx = 0.24f;
    e->streaks[0].vy = 0.11f;
    e->streaks[0].life = 0.42f;
    e->streaks[0].max_life = 1.15f;
    e->particles_init = true;
    e->particle_clock = 0.0f;
    e->next_streak_sec = 4.2f;
}

static void engine_step_particles(Engine *e, float dt) {
    if (!e->particles_init) engine_init_particles(e);
    int mode = engine_effective_particle_mode(e);
    if (mode == 0) return;

    float d = clampf(dt, 0.0f, 0.05f);
    float spd = clampf(e->cfg.particle_speed, 0.15f, 2.50f);
    e->particle_clock += d * spd;
    float beat_spd = 1.0f + clampf((e->vibe_beat * 0.85f + e->vibe_bass * 0.38f) * e->cfg.music_sensitivity, 0.0f, 1.4f);

    /* Smoothly follow exact mouse direction (-1..+1 left/right, up/down from center) */
    float w_blend = 1.0f - expf(-d * 6.5f);
    float goal_wx = e->cfg.track_mouse ? e->cursor_dx : 0.0f;
    float goal_wy = e->cfg.track_mouse ? e->cursor_dy : 0.0f;
    e->part_wind_x += (goal_wx - e->part_wind_x) * w_blend;
    e->part_wind_y += (goal_wy - e->part_wind_y) * w_blend;
    float wind_mag = clamp01(hypotf(e->part_wind_x, e->part_wind_y));
    float base_keep = 1.0f - 0.72f * wind_mag; /* mouse direction cleanly steers particles in all modes! */

    for (int i = 0; i < MAX_AMBIENT_PARTICLES; i++) {
        AmbientParticle *p = &e->particles[i];
        float dep = 0.42f + 0.58f * p->depth;
        p->phase += d * p->freq * (0.65f + 0.35f * spd) * (0.90f + 0.22f * beat_spd);
        if (p->phase > 628.3f) p->phase -= 628.3f;

        float bx = 0.0f, by = 0.0f;
        if (mode == 1) {
            /* Fireflies: calm organic meandering flight with gentle buoyant drift */
            float wx = sinf(p->phase * 0.55f + p->y * 5.0f) * 0.012f;
            float wy = cosf(p->phase * 0.42f + p->x * 4.0f) * 0.008f - 0.006f;
            bx = (p->vx * 0.45f + wx) * d * dep * beat_spd * spd;
            by = wy * d * dep * beat_spd * spd;
        } else if (mode == 2) {
            /* Stardust: serene multi-layer cosmic drift */
            bx = (0.004f + p->vx * 0.25f) * d * dep * spd;
            by = (-0.003f + p->vy * 0.20f) * d * dep * spd;
        } else if (mode == 3) {
            /* Matrix: crisp vertical cyber streams */
            float dir = (i % 3 == 0) ? -1.0f : 1.0f;
            bx = sinf(p->phase * 0.3f) * 0.002f * d * spd;
            by = dir * (0.022f + 0.034f * p->depth) * d * beat_spd * spd;
        } else if (mode == 4) {
            /* Embers: rising buoyant sparks with turbulent horizontal curl */
            float curl = sinf(p->y * 10.5f + p->phase * 0.85f) * 0.018f;
            bx = (p->vx * 0.35f + curl) * d * dep * beat_spd * spd;
            by = -(0.024f + 0.036f * p->depth) * d * beat_spd * spd;
        } else if (mode == 5) {
            /* Petals: graceful diagonal floating breeze */
            float flutter = sinf(p->phase * 0.90f) * 0.016f;
            bx = (0.016f + flutter) * d * dep * spd;
            by = (0.018f + 0.018f * p->depth) * d * dep * spd;
        }

        /* Mouse-steered directional wind: gentle, silky-smooth, scaled by user particle_speed! */
        float flow_x = e->part_wind_x * 0.072f * d * dep * spd * (0.88f + 0.24f * beat_spd);
        float flow_y = e->part_wind_y * 0.064f * d * dep * spd * (0.88f + 0.24f * beat_spd);
        p->x += bx * base_keep + flow_x;
        p->y += by * base_keep + flow_y;

        if (p->x < -0.04f) p->x += 1.08f;
        else if (p->x > 1.04f) p->x -= 1.08f;
        if (p->y < -0.04f) p->y += 1.08f;
        else if (p->y > 1.04f) p->y -= 1.08f;
    }

    /* Update occasional graceful shooting stars (Stardust mode) */
    if (mode == 2) {
        e->next_streak_sec -= d * (0.75f + 0.45f * spd) * (0.85f + 0.55f * e->vibe_beat);
        for (int k = 0; k < MAX_AMBIENT_STREAKS; k++) {
            AmbientStreak *st = &e->streaks[k];
            if (st->active) {
                st->life += d * (0.65f + 0.35f * spd);
                st->x += st->vx * d * (0.65f + 0.35f * spd);
                st->y += st->vy * d * (0.65f + 0.35f * spd);
                if (st->life >= st->max_life || st->x > 1.15f || st->x < -0.15f || st->y > 1.15f) {
                    st->active = false;
                }
            }
        }
        if (e->next_streak_sec <= 0.0f) {
            for (int k = 0; k < MAX_AMBIENT_STREAKS; k++) {
                if (!e->streaks[k].active) {
                    AmbientStreak *st = &e->streaks[k];
                    bool from_left = frand(e) > 0.45f;
                    st->active = true;
                    st->x = from_left ? (0.04f + frand(e) * 0.35f) : (0.60f + frand(e) * 0.36f);
                    st->y = 0.04f + frand(e) * 0.28f;
                    st->vx = (from_left ? 1.0f : -1.0f) * (0.22f + frand(e) * 0.16f);
                    st->vy = 0.08f + frand(e) * 0.10f;
                    st->life = 0.0f;
                    st->max_life = 0.90f + frand(e) * 0.55f;
                    break;
                }
            }
            e->next_streak_sec = 3.8f + frand(e) * 4.5f;
        }
    }
}

static void render_eye_frame(Engine *e, double t) {
    float dt = clampf((float)(t - e->last_t) / 1000.0f, 0.0f, 0.1f);
    e->last_t = t;

    const Config *cfg = &e->cfg;
    int variant = cfg->variant;
    bool feline = (variant == 1);
    bool mechanical = (variant == 2);
    bool human = (variant == 3);
    bool is_cat = (variant == 10);
    bool use_regions = (variant > 0) || cfg->custom_palette;

    /* Smooth transitions */
    float fog_k = cfg->cloudy ? 2.3f : 3.3f;
    float target_lid = cfg->sleep_mode ? 1.0f : (cfg->idle_anim == 3 ? 0.58f : 0.0f);
    float lid_k = (target_lid > 0.1f) ? 4.5f : 7.0f;
    e->fog += ((cfg->cloudy ? 1.0f : 0.0f) - e->fog) * (-expm1f(-fog_k * dt));
    e->lid += (target_lid - e->lid) * (-expm1f(-lid_k * dt));

    float blend = 1.0f - expf(-dt * 5.0f);
    e->studio_light += ((cfg->lamp ? 1.0f : 0.0f) - e->studio_light) * blend;
    e->studio_dark += ((cfg->night ? 1.0f : 0.0f) - e->studio_dark) * blend;

    /* Periodic auto events */
    if (cfg->tear_sec > 0 && t >= e->next_auto_tear) {
        trigger_action(e, "tear", t);
        e->next_auto_tear = t + cfg->tear_sec * 1000.0;
    }
    if (cfg->ripple_sec > 0 && t >= e->next_auto_ripple) {
        trigger_action(e, "ripple", t);
        e->next_auto_ripple = t + cfg->ripple_sec * 1000.0;
    }
    if (cfg->comet_sec > 0 && t >= e->next_auto_comet) {
        trigger_action(e, "comet", t);
        e->next_auto_comet = t + cfg->comet_sec * 1000.0;
    }
    if (cfg->beam_sec > 0 && t >= e->next_auto_beam) {
        trigger_action(e, "beam", t);
        e->next_auto_beam = t + cfg->beam_sec * 1000.0;
    }
    if (cfg->twist_sec > 0 && t >= e->next_auto_twist) {
        trigger_action(e, "twist", t);
        e->next_auto_twist = t + cfg->twist_sec * 1000.0;
    }

    if (t >= e->next_blink) trigger_blink(e, t, true);

    float idle = smoothf((float)(t - e->last_input - 750.0) / 900.0f);
    if (cfg->idle_anim == 4) idle = fmaxf(idle, 0.72f); /* Alert Scan stays actively curious */
    if (t >= e->next_fix) {
        if (cfg->idle_anim == 4) {
            e->fix_x = (frand(e) - 0.5f) * 0.44f;
            e->fix_y = (frand(e) - 0.5f) * 0.24f;
            e->next_fix = t + 750.0 + (double)frand(e) * 1100.0;
        } else {
            e->fix_x = (frand(e) - 0.5f) * 0.021f;
            e->fix_y = (frand(e) - 0.5f) * 0.013f;
            e->next_fix = t + 750.0 + (double)frand(e) * 1500.0;
        }
    }

    float max_idle = idle > e->fog ? idle : e->fog;
    float goal_x = e->target_x * (1.0f - e->fog) + max_idle * (e->fix_x + 0.010f * sinf((float)(t * 0.00065)));
    float goal_y = e->target_y * (1.0f - e->fog) + max_idle * (e->fix_y + 0.007f * sinf((float)(t * 0.00079)));

    float dist = hypotf(goal_x - e->yaw, goal_y - e->pitch);
    float pers_spd = (cfg->personality == 3) ? 1.50f : ((cfg->personality == 1) ? 1.22f : ((cfg->personality == 4 || cfg->personality == 2) ? 0.68f : 1.0f));
    float speed = (22.0f + 18.0f * smoothf(dist / 0.38f)) * pers_spd;
    spring_step(&e->yaw, &e->vy, goal_x, speed, dt);
    spring_step(&e->pitch, &e->vp, goal_y, speed, dt);

    float relaxed = (cfg->personality == 3 ? 0.168f : (cfg->personality == 1 ? 0.215f : 0.191f)) + 0.005f * sinf((float)(t * 0.00125));
    double pulse_age = t - e->shock;
    float swell = smoothf((float)((pulse_age - 55.0) / 295.0));
    float rel_amt = expf(-(float)(t > e->end_dilation ? (t - e->end_dilation) : 0.0) / 320.0f);
    float hb = 0.0f;
    if (cfg->heartbeat) {
        float s = sinf((float)(t * 0.0052));
        if (s > 0.0f) { float s2 = s*s; hb = 0.052f * s2 * s2 * s; }
    }
    float requested = relaxed + hb + 0.127f * swell * rel_amt + 0.055f * e->studio_dark - 0.048f * e->studio_light;
    spring_step(&e->pupil, &e->pupil_speed, requested, 22.0f, dt);

    e->lid_pitch = mixf(e->lid_pitch, e->pitch, 1.0f - expf(-dt * 12.0f));
    e->light_x = mixf(e->light_x, e->yaw, 1.0f - expf(-dt * 19.0f));
    e->light_y = mixf(e->light_y, e->pitch, 1.0f - expf(-dt * 19.0f));

    /* Update Music Vibe (3-Band + BPM Groove) & Living Companion Animation Physics */
    float raw_lvl = 0.0f, raw_bass = 0.0f, raw_mid = 0.0f, raw_treb = 0.0f, raw_beat = 0.0f, raw_phase = e->vibe_phase;
    if (t < e->beat_test_until) {
        /* Built-in 124 BPM 3-band demo groove (kick + melody + hi-hat) */
        float bp = fmodf((float)(t * 0.002067), 1.0f);
        float hp = fmodf((float)(t * 0.004134 + 0.5), 1.0f);
        raw_beat = expf(-bp * 6.5f);
        raw_bass = 0.40f + 0.60f * raw_beat;
        raw_mid  = 0.45f + 0.35f * sinf((float)(t * 0.0052));
        raw_treb = 0.25f + 0.65f * expf(-hp * 10.0f);
        raw_lvl  = 0.58f + 0.18f * sinf((float)(t * 0.0065)) + 0.26f * raw_beat;
        raw_phase += dt * 4.2f;
    } else if (cfg->music_reactive) {
        raw_lvl  = g_audio_vibe.level;
        raw_bass = g_audio_vibe.bass;
        raw_mid  = g_audio_vibe.mid;
        raw_treb = g_audio_vibe.treble;
        raw_beat = g_audio_vibe.beat;
        raw_phase = g_audio_vibe.phase;
    }
    float v_blend = 1.0f - expf(-dt * 18.0f);
    e->vibe_lvl    += (raw_lvl  - e->vibe_lvl)    * v_blend;
    e->vibe_bass   += (raw_bass - e->vibe_bass)   * v_blend;
    e->vibe_mid    += (raw_mid  - e->vibe_mid)    * v_blend;
    e->vibe_treble += (raw_treb - e->vibe_treble) * v_blend;
    e->vibe_beat   += (raw_beat - e->vibe_beat)   * (1.0f - expf(-dt * 24.0f));
    e->vibe_phase   = raw_phase;

    /* Springy musical head-bob + Default Standing Animation (idle_anim 0..5) */
    float bob_mul = (cfg->vibe_style == 2) ? 1.50f : ((cfg->vibe_style == 3) ? 0.40f : ((cfg->vibe_style == 4) ? 0.55f : 1.0f));
    float bob_target = (e->vibe_beat * 0.062f + e->vibe_bass * 0.026f) * cfg->music_sensitivity * bob_mul;
    if (cfg->idle_anim == 1) {
        /* Floating: smooth weightless levitation */
        bob_target += 0.040f * sinf((float)(t * 0.0020));
    } else if (cfg->idle_anim == 2) {
        /* Vibe Bounce: cheerful constant standing rhythm even without music */
        float bp = fmodf((float)(t * 0.00192), 1.0f);
        bob_target += 0.044f * expf(-bp * 5.2f);
    } else if (cfg->idle_anim == 3) {
        /* Cozy Sleep: slow deep slumber breath */
        bob_target += 0.018f * sinf((float)(t * 0.0011));
    }
    spring_step(&e->bob_y, &e->bob_vy, bob_target, (cfg->vibe_style == 2 ? 34.0f : 28.0f), dt);

    /* Happy purr envelope + standing animation tilt + autonomous idle quirks */
    float purr_goal = (t < e->purr_until || cfg->idle_anim == 5) ? 1.0f : (cfg->idle_anim == 3 ? 0.35f : 0.0f);
    e->purr_amt += (purr_goal - e->purr_amt) * (1.0f - expf(-dt * 7.5f));
    if (cfg->idle_anim == 1) {
        e->idle_tilt_goal = 0.055f * sinf((float)(t * 0.00135));
    } else if (cfg->idle_anim == 2) {
        e->idle_tilt_goal = 0.048f * sinf((float)(t * 0.0060));
    } else if (cfg->idle_anim == 3) {
        e->idle_tilt_goal = 0.035f + 0.015f * sinf((float)(t * 0.0008));
    }
    if (cfg->idle_life && t >= e->next_idle_life) {
        double base_wait = (cfg->personality == 1) ? 4500.0 : ((cfg->personality == 4 || cfg->personality == 2) ? 11500.0 : 8000.0);
        e->next_idle_life = t + base_wait + (double)frand(e) * base_wait;
        float roll_r = frand(e);
        if (cfg->personality == 1) {
            /* Playful: winks, bounces, curious head tilts! */
            if (roll_r < 0.30f) { e->wink_until = t + 650.0; e->wink_side = (frand(e) > 0.5f) ? 1 : 0; e->idle_tilt_goal = (e->wink_side ? 0.14f : -0.14f); }
            else if (roll_r < 0.55f && e->vibe_lvl < 0.15f) { e->bob_vy = -0.68f; e->purr_until = t + 1400.0; }
            else { e->idle_tilt_goal = (frand(e) - 0.5f) * 0.22f; }
        } else if (cfg->personality == 2) {
            /* Sleepy: contented purrs & gentle slow tilts */
            if (roll_r < 0.55f) e->purr_until = t + 2100.0;
            else e->idle_tilt_goal = (frand(e) - 0.5f) * 0.12f;
        } else if (cfg->personality == 3) {
            /* Hunter: sharp micro-tilts & alert perks */
            if (roll_r < 0.45f) { e->alert_until = t + 1100.0; e->idle_tilt_goal = (frand(e) - 0.5f) * 0.14f; }
            else { e->idle_tilt_goal = 0.0f; trigger_blink(e, t, true); }
        } else {
            /* Cozy / Zen */
            if (roll_r < 0.35f && e->vibe_lvl < 0.1f) e->purr_until = t + 1650.0;
            else if (roll_r < 0.70f) e->idle_tilt_goal = (frand(e) - 0.5f) * 0.16f;
            else { e->idle_tilt_goal = 0.0f; trigger_blink(e, t, true); }
        }
    }
    if (!cfg->idle_life && cfg->idle_anim == 0) e->idle_tilt_goal = 0.0f;
    e->idle_tilt += (e->idle_tilt_goal - e->idle_tilt) * (1.0f - expf(-dt * 3.5f));

    /* Step full-screen ambient particle physics (frame-rate independent & beat-reactive!) */
    engine_step_particles(e, dt);

    /* Cat-only or Custom Character desktop companion renderer */
    if (cfg->cat_style < 0) {
        if (cfg->custom_char_id[0]) engine_sync_custom_char(e);
        if (e->cchar.valid) {
            render_custom_char_frame(e, t);
            return;
        }
    }
    render_cat_face_frame(e, t);
    return;

    float cy = cosf(e->yaw), sy = sinf(e->yaw), cp = cosf(e->pitch), sp = sinf(e->pitch);
    float opening_pulse = (e->pupil - relaxed) * 0.42f;
    float breath = 0.005f * sinf((float)(t * 0.00118));
    float shutter = mechanical ? clamp01(1.0f - (1.0f - blink_amount(e, t)) * (1.0f - e->lid)) : 0.0f;
    float rotor = shutter * 0.42f;

    float twist_age = clamp01((float)((t - e->twist_t) / 1700.0));
    float twist_s = sinf((float)M_PI * twist_age);
    float twist = 0.72f * twist_s * twist_s;
    float twist_cos = cosf(twist), twist_sin = sinf(twist);

    float comet_age = (float)((t - e->comet_t) / 1800.0);
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float orbit_x = cfg->orbit ? 0.23f * cosf((float)(t * 0.0016)) : 0.0f;
    float orbit_y = cfg->orbit ? 0.18f * sinf((float)(t * 0.0016)) : 0.0f;
    float ring_age = (float)((t - e->ring_t) / 1180.0);

    float A[COLS], B[COLS];
    float narrowed = cfg->squint ? 0.32f : 0.0f;
    for (int i = 0; i < COLS; i++) {
        float u = ((float)i + 0.5f) / (float)COLS;
        float arch = sinf((float)M_PI * u);
        float shut = mechanical ? 0.0f : 1.0f - (1.0f - blink_amount(e, t - 18.0 * (double)u)) * (1.0f - e->lid);
        float a = e->upper_margin[i], b = e->bottom_margin[i];
        if (is_cat) {
            float tilt_wing = -62.0f * (u - 0.48f);
            float round_boost = 58.0f * powf(arch, 1.25f);
            a = clampf(a + tilt_wing - round_boost + 22.0f * powf(1.0f - u, 2.4f), 22.0f, 740.0f);
            b = clampf(b + tilt_wing * 0.72f + round_boost * 0.65f + 14.0f * powf(1.0f - u, 2.0f), a + 1.0f, 775.0f);
        }
        float gap = b - a;
        float meet = a + gap * (0.77f + 0.041f * (u - 0.5f));
        float follow = narrowed * gap * arch + e->lid_pitch * (0.18f + 0.055f * arch) * gap;
        float tilt = e->yaw * (u - 0.5f) * gap * 0.085f;
        A[i] = mixf(a + follow + tilt - gap * (opening_pulse + breath) * arch, meet, shut);
        B[i] = mixf(b + follow * 0.30f + tilt * 0.46f + gap * opening_pulse * 0.36f * arch, meet, shut);
    }

    float hx = 651.0f + 617.0f * sinf(e->light_x) * cp * 0.62f - 14.0f;
    float hy = 385.0f + 617.0f * sinf(e->light_y) * 0.62f - 14.0f;
    float lx = e->studio_light * e->target_x * 230.0f;
    float ly = e->studio_light * e->target_y * 180.0f;
    float wave_age = (float)((pulse_age - 120.0) / 630.0);
    float wave = (wave_age > 0.0f && wave_age < 1.0f) ? sinf((float)M_PI * wave_age) : 0.0f;
    float halo_sin = cfg->halo ? 0.007f * sinf((float)(t * 0.002)) : 0.0f;
    float comet_sin = (comet_age >= 0.0f && comet_age < 1.0f) ? sinf((float)M_PI * comet_age) * 1.5f : 0.0f;
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.57f : 0.0f;
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;

    const float inv_pupil = 1.0f / (e->pupil > 0.01f ? e->pupil : 0.01f);

    for (int j = 0; j < ROWS; j++) {
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            const GridCell *cell = &e->grid[row_off + i];
            float nx = cell->nx, ny = cell->ny, nz = cell->nz, Y = cell->Y, grain = cell->grain;
            float a = A[i], b = B[i];
            float l, h;
            int region = 0;

            if (Y < a || Y > b || b - a < 1.0f) {
                bool upper = Y < (a + b) * 0.5f;
                float edge = upper ? a : b;
                float orig = upper ? e->upper_margin[i] : e->bottom_margin[i];
                float d = fabsf(Y - edge);
                float corner_w = smoothf((e->bottom_margin[i] - e->upper_margin[i]) / 32.0f);
                float denom = upper ? (edge > 1.0f ? edge : 1.0f) : ((795.0f - edge) > 1.0f ? (795.0f - edge) : 1.0f);
                float shift = (orig - edge) * smoothf((upper ? Y : (795.0f - Y)) / denom);
                float X_px = ((float)i + 0.5f) * 1300.0f / (float)COLS;
                int sx_src = (int)clampf((651.0f + (X_px - 651.0f) * 1.20f) * ((float)COLS / 1300.0f) - 0.5f, 0.0f, (float)(COLS - 1));
                float sy_src = clampf((385.0f + (Y + shift - 385.0f) * 1.20f + (upper ? -15.0f : 15.0f)) * ((float)ROWS / 795.0f) - 0.5f, 0.0f, (float)(ROWS - 1));
                int y0 = (int)sy_src;
                float fy = sy_src - (float)y0;
                int y1 = y0 + 1 < ROWS ? y0 + 1 : ROWS - 1;
                int p0 = (y0 * COLS + sx_src) * 2;
                int p1 = (y1 * COLS + sx_src) * 2;
                float sr = mixf((float)VE_SKIN[p0], (float)VE_SKIN[p1], fy);
                float sg = mixf((float)VE_SKIN[p0 + 1], (float)VE_SKIN[p1 + 1], fy);
                l = clamp01((sr * 0.68f + sg * 0.32f) * (1.0f / 142.0f)) * (0.86f + grain * 0.24f);
                float rmax = sr > 8.0f ? sr : 8.0f;
                h = clamp01((sr - sg) / rmax * 1.95f);
                /* Sculpted eyelid skin glow + upper lid crease fold so the full eye reads clearly even zoomed out */
                float lid_glow = 0.13f * expf(-d / 78.0f) * (0.35f + 0.65f * corner_w);
                float crease = (upper && corner_w > 0.05f) ? (expf(-powf((d - 38.0f) / 11.0f, 2.0f)) * corner_w) : 0.0f;
                float brow_hl = (upper && corner_w > 0.05f) ? (0.14f * expf(-powf((d - 58.0f) / 24.0f, 2.0f)) * corner_w) : 0.0f;
                float lower_hl = (!upper && corner_w > 0.05f) ? (0.11f * expf(-powf((d - 22.0f) / 22.0f, 2.0f)) * corner_w) : 0.0f;
                l = clamp01((l + lid_glow + brow_hl + lower_hl) * (1.0f - 0.34f * crease));
                if (human) {
                    l = clamp01(0.27f + 0.67f * l + 0.13f * grain + 0.07f * sinf(d * 0.17f) * expf(-d / 44.0f));
                    h = 0.31f + 0.55f * h;
                }
                if (feline) {
                    l = clamp01(l + 0.15f * (0.5f + 0.5f * sinf(i * 0.53f + j * 0.88f + 3.0f * grain)));
                }
                if (is_cat) {
                    float u = ((float)i + 0.5f) / (float)COLS;
                    float v = ((float)j + 0.5f) / (float)ROWS;
                    float dx_f = u - 0.50f, dy_f = v - 0.48f;
                    float ang = atan2f(dy_f, dx_f);
                    float fur_fine = noise2(cosf(ang) * 52.0f + dx_f * 18.0f, sinf(ang) * 52.0f + dy_f * 18.0f);
                    float fur_flow = 0.5f + 0.5f * sinf(ang * 44.0f + fur_fine * 5.0f + (dx_f * dx_f + dy_f * dy_f) * 26.0f);
                    float cheek_dist = u - 0.64f;
                    float wing_band = 0.0f, cheek_s1 = 0.0f, cheek_s2 = 0.0f, brow_s = 0.0f;
                    if (cheek_dist > 0.0f) {
                        float t0 = (v - (0.44f - cheek_dist * 0.52f)) / 0.048f;
                        wing_band = expf(-(t0 * t0));
                        float t1 = (v - (0.58f - cheek_dist * 0.34f + 0.04f * sinf(cheek_dist * 12.0f))) / 0.034f;
                        cheek_s1 = expf(-(t1 * t1)) * smoothf(cheek_dist / 0.08f);
                    }
                    if (cheek_dist > 0.04f) {
                        float t2 = (v - (0.72f - cheek_dist * 0.24f)) / 0.030f;
                        cheek_s2 = expf(-(t2 * t2)) * smoothf((cheek_dist - 0.04f) / 0.08f);
                    }
                    if (v < 0.36f) {
                        float s = sinf(u * 17.0f + v * 8.0f + 0.8f * fur_fine);
                        if (s > 0.0f) brow_s = powf(s, 6.0f) * smoothf((0.36f - v) / 0.18f) * 0.72f;
                    }
                    float stripe = clamp01(wing_band * 0.92f + cheek_s1 * 0.80f + cheek_s2 * 0.65f + brow_s);
                    float te = (d - 34.0f) / 26.0f;
                    float eye_ring = expf(-(te * te)) * 0.22f;
                    float liner = 1.0f - smoothf(d / 20.0f);
                    l = clamp01((0.28f + 0.44f * fur_flow + 0.18f * fur_fine + 0.12f * grain + eye_ring) * (1.0f - 0.76f * stripe));
                    h = clamp01(0.22f + 0.68f * stripe + 0.18f * (1.0f - fur_flow) + 0.45f * liner);
                    l *= 1.0f - 0.84f * liner;
                    if (upper && u > 0.14f && u < 0.78f && v < 0.30f) {
                        for (int w = 0; w < 4; w++) {
                            float wx0 = 0.22f + (float)w * 0.075f;
                            float wy0 = 0.24f - (float)w * 0.016f;
                            float du = u - wx0;
                            if (du > 0.0f && du < 0.28f) {
                                float curve_y = wy0 - 0.15f * powf(du / 0.28f, 1.30f) + 0.025f * sinf(du * 8.0f + (float)w);
                                float wd = fabsf(v - curve_y);
                                if (wd < 0.010f) {
                                    float wh = (1.0f - wd / 0.010f) * (1.0f - 0.65f * (du / 0.28f));
                                    float wl = 0.88f + 0.12f * wh;
                                    if (wl > l) l = wl;
                                    h = 0.02f;
                                }
                            }
                        }
                    }
                    l *= mixf(1.0f, 0.32f + 0.68f * smoothf(d * (1.0f / 14.0f)), corner_w);
                } else {
                    l *= mixf(1.0f, 0.22f + 0.78f * smoothf(d * (1.0f / 18.0f)), corner_w);
                }
            } else {
                float xx = cy * nx - sy * nz;
                float zz = sy * nx + cy * nz;
                float yy = cp * ny - sp * zz;
                float front = sp * ny + cp * zz;
                float r = sqrtf(xx * xx + yy * yy);
                float ir_max = is_cat ? 0.550f : 0.452f;
                region = use_regions ? ((front > 0.0f && r < (is_cat ? 0.550f : 0.495f)) ? 1 : 2) : 0;

                float u = xx, v = yy;
                if (front > 0.0f && r < ir_max && r > e->pupil) {
                    float mapped = 0.193f + (r - e->pupil) * (ir_max - 0.193f) / (ir_max - e->pupil);
                    float sc = mapped / r;
                    u *= sc;
                    v *= sc;
                }
                if (twist > 0.0001f && front > 0.0f && r < ir_max) {
                    float old = u;
                    u = old * twist_cos - v * twist_sin;
                    v = old * twist_sin + v * twist_cos;
                }

                float sx = clampf((u + 1.0f) * (0.5f * ATLAS_SIZE), 0.0f, (float)ATLAS_SIZE - 1.001f);
                float sv = clampf((v + 1.0f) * (0.5f * ATLAS_SIZE), 0.0f, (float)ATLAS_SIZE - 1.001f);
                int ix = (int)sx, iy = (int)sv;
                int tex = iy * ATLAS_SIZE + ix;
                float fx = sx - (float)ix, fy = sv - (float)iy;
                l = sample_atlas(e->albedo, tex, fx, fy);
                h = sample_atlas(e->pigment, tex, fx, fy);

                if (wave > 0.0f && r < (is_cat ? 0.55f : 0.47f) && front > 0.0f) {
                    float crest = clamp01(1.0f - fabsf(r - (0.21f + 0.27f * wave_age)) / 0.065f);
                    l += 0.17f * crest * crest * wave;
                    h = clamp01(h + 0.13f * crest * wave);
                }

                float mdist = (Y - a) < (b - Y) ? (Y - a) : (b - Y);
                float rim = smoothf(mdist * (1.0f / (is_cat ? 18.0f : 24.0f)));
                float shadow = clamp01((nz - 0.39f) * (1.0f / 0.53f));
                l *= (0.2f + 0.8f * rim) * (0.14f + 0.86f * shadow) * (0.86f + 0.14f * grain);

                if (is_cat && front > 0.0f && r < 0.52f) {
                    float td = (r - 0.24f) / 0.20f;
                    float tap = expf(-(td * td)) * (0.14f + 0.22f * e->studio_dark);
                    l = clamp01(l + tap);
                    h = clamp01(h - tap * 0.35f);
                }
                if (is_cat) {
                    float iu = ((float)i + 0.5f) / (float)COLS;
                    if (iu < 0.17f) {
                        float fold = smoothf((0.17f - iu) / 0.07f);
                        l = mixf(l, 0.72f, fold * 0.65f);
                        h = mixf(h, 0.28f, fold * 0.5f);
                    }
                }

                float pdist = pupil_metric(variant, e->pupil, xx, yy, r, t);
                if (front > 0.0f && pdist < e->pupil + 0.005f) {
                    float cov = smoothf((pdist - e->pupil + 0.005f) * 100.0f);
                    float haze = (e->fog > 0.001f) ? (e->fog * lens_density(xx * inv_pupil, yy * inv_pupil)) : 0.0f;
                    l = mixf(0.012f + 0.85f * haze, l, cov);
                    h = mixf(0.1f * (1.0f - e->fog), h, cov);
                }

                if (ring_sin > 0.0f) {
                    float crest = 1.0f - fabsf(r - ring_age * 0.77f - 0.025f) / 0.023f;
                    if (crest > 0.0f) {
                        l += 0.36f * crest * ring_sin;
                        h += crest * 0.28f;
                    }
                }

                l *= 1.0f - 0.29f * e->studio_dark;
                h = h + e->studio_dark * 0.16f;
                if (h > 1.0f) h = 1.0f;

                /* Opposing refracted iris caustic crescent (makes the eye look wet, deep & alive!) */
                if (front > 0.0f && r > e->pupil * 1.05f && r < ir_max * 0.96f) {
                    float c_dx = (nx * 617.0f + 651.0f - (1302.0f - hx) + lx * 0.5f) * (1.0f / 72.0f);
                    float c_dy = (Y - (770.0f - hy) + ly * 0.5f) * (1.0f / 64.0f);
                    float caustic = 0.26f * expf(-0.85f * (c_dx * c_dx + c_dy * c_dy));
                    l = clamp01(l + caustic);
                    h = clamp01(h - caustic * 0.35f);
                }

                float dx = (nx * 617.0f + 651.0f - hx - lx + (is_cat ? 65.0f : 0.0f)) * (1.0f / 18.0f);
                float dy = (Y - hy - ly + (is_cat ? 72.0f : 0.0f)) * (1.0f / 19.0f);
                float d2 = dx * dx + dy * dy;
                if (e->studio_light > 0.005f) l += e->studio_light * 0.30f * expf(-0.053f * d2);
                l += 1.0f * expf(-1.60f * d2);
                /* Crisp secondary catchlight sparkle on opposite lower cornea */
                float dx2 = dx + 4.2f, dy2 = dy + 3.4f;
                l += 0.55f * expf(-2.6f * (dx2 * dx2 + dy2 * dy2));
                if (fabsf(dx) + fabsf(dy) < 2.2f) h *= 0.12f;

                if (cfg->orbit) {
                    float odx = xx - orbit_x, ody = yy - orbit_y;
                    l += 0.85f * expf(-900.0f * (odx * odx + ody * ody));
                }
                if (cfg->halo && front > 0.0f) {
                    l += 0.48f * expf(-fabsf(r - 0.444f - halo_sin) * 125.0f);
                }
                if (comet_sin > 0.0f && r < 0.46f) {
                    float theta = atan2f(yy, xx) - comet_age * 8.0f;
                    float tail = fmodf((float)(M_PI * 6.0) - theta, (float)(M_PI * 2.0));
                    if (tail < 0.0f) tail += (float)(M_PI * 2.0);
                    l += expf(-tail * 2.7f - fabsf(r - 0.35f) * 75.0f) * comet_sin;
                }
                if (sweep_sin > 0.0f) {
                    l += sweep_sin * expf(-fabsf(nx + 0.34f * ny - (sweep_age * 2.0f - 1.0f)) * 15.0f);
                }
                if (mechanical && shutter > 0.002f) {
                    float angle = atan2f(ny, nx) - rotor;
                    float sector = (float)(M_PI * 0.25);
                    float local = fmodf(angle + (float)(M_PI * 4.0), sector) - sector * 0.5f;
                    float radius = sqrtf(nx * nx + ny * ny);
                    float aperture = 0.99f * (1.0f - shutter);
                    if (radius * cosf(local) > aperture) {
                        float phase = fmodf(angle + (float)(8.0 * M_PI) + radius * 0.8f, sector);
                        float mphase = phase < (sector - phase) ? phase : (sector - phase);
                        float seam = mphase * radius;
                        region = 0;
                        l = clamp01(0.30f + 0.24f * cosf(local * 4.0f) + 0.11f * grain + 0.19f * sinf(phase * 7.0f + radius * 8.0f));
                        l *= 0.22f + 0.78f * smoothf(seam * (1.0f / 0.014f));
                        if (seam > 0.012f && seam < 0.021f) l += 0.24f;
                        h = 0.65f + 0.22f * sinf(angle * 3.0f);
                    }
                }
            }

            if (cfg->etch) l = clamp01((l - 0.23f) * 1.85f + grain * 0.08f);
            /* Smooth anatomical vignette around outer eyelid skin so zooming out reveals a complete sculpted eye */
            {
                float u_eye = ((float)i + 0.5f) / (float)COLS - 0.50f;
                float v_eye = ((float)j + 0.5f) / (float)ROWS - 0.48f;
                float r_ell = hypotf(u_eye / 0.50f, v_eye / 0.49f);
                bool inside_ap = (Y >= a && Y <= b && b - a >= 1.0f);
                float env = inside_ap ? 1.0f : (1.0f - smoothf((r_ell - 0.70f) / 0.30f));
                l = clamp01(l * env);
                if (cfg->bg_image_enabled) {
                    e->cell_alpha[row_off + i] = (uint8_t)lrintf(clamp01(inside_ap ? 1.0f : env) * 255.0f);
                } else {
                    e->cell_alpha[row_off + i] = 255;
                }
            }
            int ch = (int)lrintf(l * 13.0f + grain * 3.0f + (l > 0.55f ? 2.0f : 0.0f));
            if (ch < 0) ch = 0;
            if (ch >= VE_NUM_CHARS) ch = VE_NUM_CHARS - 1;
            int hi = (int)lrintf(clamp01(h) * (HUES - 1));
            int li = (int)lrintf(l * (LEVELS - 1));
            int eff_reg = use_regions ? region : 0;

            size_t tidx = (size_t)(((eff_reg * VE_NUM_CHARS + ch) * HUES + hi) * LEVELS + li);
            const uint32_t *tile = e->tiles + tidx * TILE_STRIDE;

            uint32_t *dst = row_dst_base + i * VE_GW;
            for (int y = 0; y < VE_GH; y++, dst += EYE_W) {
                memcpy(dst, tile + y * VE_GW, VE_GW * sizeof(uint32_t));
            }
        }
    }

    if (e->tear_count > 0) {
        render_tears(e, t, B);
    }
}

/* --- Minimal zero-dependency JSON config loader --- */

static void set_default_config(Config *c) {
    memset(c, 0, sizeof(*c));
    c->cat_mode = true;
    c->variant = 10;
    c->cat_style = 0;
    c->bg_r = 6; c->bg_g = 7; c->bg_b = 11;
    c->bg_preset = 0;
    c->ambient_particles = 0; /* Auto: matches Creatures/Mecha/Cosmic collection */
    c->particle_density = 0.90f;
    c->particle_speed = 0.75f;
    c->bg_image_enabled = false;
    c->bg_image_screen = false;
    c->bg_image_fit = 0;
    c->bg_image_blur = 0;
    c->bg_image_dim = 0.35f;
    c->bg_image_rev = 0;
    c->zoom = 1.0f;
    c->opacity = 1.0f;
    c->brightness = 1.0f;
    c->contrast = 1.0f;
    c->saturate = 1.0f;
    c->hue_rotate = 0.0f;
    c->track_mouse = true;
    c->gaze_sensitivity = 1.0f;
    strcpy(c->click_action, "purr");
    strcpy(c->right_click_action, "none");
    c->fps = 60;
    c->pause_when_fullscreen = true;
    c->ui_font = 0;
    c->ui_text_size = 0;
    c->ui_scale = 1;
    c->ui_accent = 0;
    c->ui_high_contrast = false;
    c->music_reactive = true;
    c->music_sensitivity = 1.25f;
    c->music_glow = true;
    c->idle_life = true;
    c->cp[0][0][0]=242; c->cp[0][0][1]=208; c->cp[0][0][2]=156;
    c->cp[0][1][0]=168; c->cp[0][1][1]=90;  c->cp[0][1][2]=35;
    c->cp[1][0][0]=255; c->cp[1][0][1]=237; c->cp[1][0][2]=146;
    c->cp[1][1][0]=194; c->cp[1][1][1]=112; c->cp[1][1][2]=22;
    c->cp[2][0][0]=222; c->cp[2][0][1]=196; c->cp[2][0][2]=131;
    c->cp[2][1][0]=139; c->cp[2][1][1]=76;  c->cp[2][1][2]=45;
}

static bool parse_hex(const char *s, float out[3]) {
    if (!s || s[0] != '#' || strlen(s) < 7) return false;
    unsigned int val = 0;
    if (sscanf(s + 1, "%6x", &val) != 1) return false;
    out[0] = (float)((val >> 16) & 255);
    out[1] = (float)((val >> 8) & 255);
    out[2] = (float)(val & 255);
    return true;
}

static const char *find_json_key(const char *json, const char *key) {
    char pat[96];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    size_t plen = strlen(pat);
    const char *p = json;
    while ((p = strstr(p, pat)) != NULL) {
        p += plen;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p == ':') {
            p++;
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
            return p;
        }
    }
    return NULL;
}

static bool json_bool(const char *scope, const char *key, bool def) {
    const char *p = find_json_key(scope, key);
    if (!p) return def;
    if (strncmp(p, "true", 4) == 0) return true;
    if (strncmp(p, "false", 5) == 0) return false;
    return def;
}

static float json_float(const char *scope, const char *key, float def) {
    const char *p = find_json_key(scope, key);
    if (!p) return def;
    char *end = NULL;
    float v = strtof(p, &end);
    return (end != p) ? v : def;
}

static void json_str(const char *scope, const char *key, char *out, size_t cap) {
    const char *p = find_json_key(scope, key);
    if (!p || *p != '"') return;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) out[n++] = *p++;
    out[n] = '\0';
}

static FILE *engine_open_utf8_rb(const char *path) {
#ifdef _WIN32
    int len = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (len <= 0) return _fsopen(path, "rb", _SH_DENYNO);
    wchar_t *wp = (wchar_t *)malloc((size_t)len * sizeof(wchar_t));
    if (!wp) return _fsopen(path, "rb", _SH_DENYNO);
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, len);
    FILE *f = _wfsopen(wp, L"rb", _SH_DENYNO);
    free(wp);
    return f;
#else
    return fopen(path, "rb");
#endif
}

static bool load_config_file(const char *path, Config *c) {
    FILE *f = engine_open_utf8_rb(path);
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    if (sz <= 0 || sz > 256 * 1024) { fclose(f); return false; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return false; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);

    Config n;
    set_default_config(&n);
    n.cat_mode = true;

    char cs_str[80] = {0};
    json_str(buf, "cat_style", cs_str, sizeof(cs_str));
    if (strncmp(cs_str, "custom:", 7) == 0 && cs_str[7] != '\0') {
        n.cat_style = -1;
        snprintf(n.custom_char_id, sizeof(n.custom_char_id), "%.63s", cs_str + 7);
    } else {
        n.custom_char_id[0] = '\0';
        for (int i = 0; i < NUM_CAT_STYLES; i++) {
            if (strcmp(cs_str, CAT_STYLE_NAMES[i]) == 0) { n.cat_style = i; break; }
        }
        /* Backwards-compatible aliases for earlier style IDs */
        if (strcmp(cs_str, "classic_tabby") == 0) n.cat_style = 0;
        else if (strcmp(cs_str, "classic_lynx") == 0) n.cat_style = 1;
        else if (strcmp(cs_str, "classic_siamese") == 0) n.cat_style = 2;
        else if (strcmp(cs_str, "classic_kawaii") == 0) n.cat_style = 3;
        else if (strcmp(cs_str, "classic_panther") == 0) n.cat_style = 4;
        else if (strcmp(cs_str, "cyber") == 0 || strcmp(cs_str, "classic_cyber") == 0) n.cat_style = 19;
        else if (strcmp(cs_str, "mecha_unit") == 0) n.cat_style = 15;
        else if (strcmp(cs_str, "mecha_phantom") == 0) n.cat_style = 23;
        else if (strcmp(cs_str, "mythic_kitsune") == 0) n.cat_style = 5;
        else if (strcmp(cs_str, "mythic_owl") == 0) n.cat_style = 6;
        else if (strcmp(cs_str, "mythic_dragon") == 0) n.cat_style = 7;
        else if (strcmp(cs_str, "mythic_wolf") == 0) n.cat_style = 8;
        else if (strcmp(cs_str, "mythic_bunny") == 0) n.cat_style = 9;
        else if (strcmp(cs_str, "mythic_bat") == 0) n.cat_style = 10;
        else if (strcmp(cs_str, "mythic_panda") == 0) n.cat_style = 11;
        else if (strcmp(cs_str, "mythic_moth") == 0) n.cat_style = 12;
        else if (strcmp(cs_str, "mythic_ghost") == 0) n.cat_style = 30;
        else if (strcmp(cs_str, "mythic_oni") == 0) n.cat_style = 31;
    }
    n.custom_char_rev = (int)json_float(buf, "custom_char_rev", 0.0f);

    char eye_str[32] = {0};
    json_str(buf, "eye", eye_str, sizeof(eye_str));
    for (int i = 0; i < NUM_EYES; i++) {
        if (strcmp(eye_str, EYE_NAMES[i]) == 0) { n.variant = i; break; }
    }

    n.music_reactive = json_bool(buf, "music_reactive", true);
    n.music_sensitivity = clampf(json_float(buf, "music_sensitivity", 1.25f), 0.2f, 2.5f);
    n.music_glow = json_bool(buf, "music_glow", true);
    n.idle_life = json_bool(buf, "idle_life", true);
    {
        char vs_str[24] = {0}, ps_str[24] = {0};
        json_str(buf, "vibe_style", vs_str, sizeof(vs_str));
        if (strcmp(vs_str, "groove") == 0) n.vibe_style = 1;
        else if (strcmp(vs_str, "rave") == 0) n.vibe_style = 2;
        else if (strcmp(vs_str, "lofi") == 0) n.vibe_style = 3;
        else if (strcmp(vs_str, "aura") == 0) n.vibe_style = 4;
        else n.vibe_style = 0;
        json_str(buf, "personality", ps_str, sizeof(ps_str));
        if (strcmp(ps_str, "playful") == 0) n.personality = 1;
        else if (strcmp(ps_str, "sleepy") == 0) n.personality = 2;
        else if (strcmp(ps_str, "hunter") == 0) n.personality = 3;
        else if (strcmp(ps_str, "zen") == 0) n.personality = 4;
        else n.personality = 0;

        char ia_str[24] = {0};
        json_str(buf, "idle_anim", ia_str, sizeof(ia_str));
        if (strcmp(ia_str, "floating") == 0) n.idle_anim = 1;
        else if (strcmp(ia_str, "bounce") == 0) n.idle_anim = 2;
        else if (strcmp(ia_str, "sleep") == 0) n.idle_anim = 3;
        else if (strcmp(ia_str, "scan") == 0) n.idle_anim = 4;
        else if (strcmp(ia_str, "purr") == 0) n.idle_anim = 5;
        else n.idle_anim = 0;
    }

    char hex[16] = {0};
    float rgb[3];
    json_str(buf, "background", hex, sizeof(hex));
    if (parse_hex(hex, rgb)) { n.bg_r = (uint8_t)rgb[0]; n.bg_g = (uint8_t)rgb[1]; n.bg_b = (uint8_t)rgb[2]; }

    {
        char bp_str[24] = {0}, fit_str[24] = {0};
        json_str(buf, "bg_preset", bp_str, sizeof(bp_str));
        if (strcmp(bp_str, "vignette") == 0) n.bg_preset = 1;
        else if (strcmp(bp_str, "aurora") == 0) n.bg_preset = 2;
        else if (strcmp(bp_str, "grid") == 0) n.bg_preset = 3;
        else if (strcmp(bp_str, "stars") == 0) n.bg_preset = 4;
        else if (strcmp(bp_str, "ember") == 0) n.bg_preset = 5;
        else n.bg_preset = 0;

        char ap_str[24] = {0};
        json_str(buf, "ambient_particles", ap_str, sizeof(ap_str));
        if (strcmp(ap_str, "fireflies") == 0) n.ambient_particles = 1;
        else if (strcmp(ap_str, "stardust") == 0) n.ambient_particles = 2;
        else if (strcmp(ap_str, "matrix") == 0) n.ambient_particles = 3;
        else if (strcmp(ap_str, "embers") == 0) n.ambient_particles = 4;
        else if (strcmp(ap_str, "petals") == 0) n.ambient_particles = 5;
        else if (strcmp(ap_str, "off") == 0) n.ambient_particles = 6;
        else n.ambient_particles = 0;
        n.particle_density = clampf(json_float(buf, "particle_density", 0.90f), 0.2f, 1.5f);
        n.particle_speed = clampf(json_float(buf, "particle_speed", 0.75f), 0.15f, 2.50f);

        json_str(buf, "bg_image_fit", fit_str, sizeof(fit_str));
        if (strcmp(fit_str, "contain") == 0) n.bg_image_fit = 1;
        else if (strcmp(fit_str, "center") == 0) n.bg_image_fit = 2;
        else n.bg_image_fit = 0;
        n.bg_image_blur = (int)clampf(json_float(buf, "bg_image_blur", 0.0f), 0.0f, 12.0f);
    }

    n.bg_image_enabled = json_bool(buf, "bg_image_enabled", false);
    char blend_str[24] = {0};
    json_str(buf, "bg_image_blend", blend_str, sizeof(blend_str));
    n.bg_image_screen = (strcmp(blend_str, "screen") == 0);
    n.bg_image_dim = clampf(json_float(buf, "bg_image_dim", 0.35f), 0.0f, 0.85f);
    n.bg_image_rev = (int)json_float(buf, "bg_image_rev", 0.0f);

    n.zoom = clampf(json_float(buf, "zoom", 1.0f), 0.25f, 2.5f);
    n.offset_x = clampf(json_float(buf, "offset_x", 0.0f), -50.0f, 50.0f);
    n.offset_y = clampf(json_float(buf, "offset_y", 0.0f), -50.0f, 50.0f);
    n.opacity = clampf(json_float(buf, "opacity", 1.0f), 0.1f, 1.0f);
    n.brightness = clampf(json_float(buf, "brightness", 1.0f), 0.2f, 2.0f);
    n.contrast = clampf(json_float(buf, "contrast", 1.0f), 0.5f, 2.5f);
    n.saturate = clampf(json_float(buf, "saturate", 1.0f), 0.0f, 2.5f);
    n.hue_rotate = clampf(json_float(buf, "hue_rotate", 0.0f), -180.0f, 180.0f);
    n.track_mouse = json_bool(buf, "track_mouse", true);
    n.gaze_sensitivity = clampf(json_float(buf, "gaze_sensitivity", 1.0f), 0.2f, 2.5f);
    n.invert_x = json_bool(buf, "invert_x", false);
    n.invert_y = json_bool(buf, "invert_y", false);
    json_str(buf, "click_action", n.click_action, sizeof(n.click_action));
    json_str(buf, "right_click_action", n.right_click_action, sizeof(n.right_click_action));
    n.fps = (int)clampf(json_float(buf, "fps", 60.0f), 10.0f, 60.0f);
    n.pause_when_fullscreen = json_bool(buf, "pause_when_fullscreen", true);
    {
        char uf[24] = {0}, uts[24] = {0}, usc[24] = {0}, uac[24] = {0};
        json_str(buf, "ui_font", uf, sizeof(uf));
        if (strcmp(uf, "mono") == 0) n.ui_font = 1;
        else if (strcmp(uf, "serif") == 0) n.ui_font = 2;
        else n.ui_font = 0;
        json_str(buf, "ui_text_size", uts, sizeof(uts));
        n.ui_text_size = (strcmp(uts, "large") == 0) ? 1 : 0;
        json_str(buf, "ui_scale", usc, sizeof(usc));
        if (strcmp(usc, "compact") == 0) n.ui_scale = 0;
        else if (strcmp(usc, "large") == 0) n.ui_scale = 2;
        else n.ui_scale = 1;
        json_str(buf, "ui_accent", uac, sizeof(uac));
        if (strcmp(uac, "sky") == 0) n.ui_accent = 1;
        else if (strcmp(uac, "violet") == 0) n.ui_accent = 2;
        else if (strcmp(uac, "amber") == 0) n.ui_accent = 3;
        else if (strcmp(uac, "rose") == 0) n.ui_accent = 4;
        else if (strcmp(uac, "white") == 0) n.ui_accent = 5;
        else n.ui_accent = 0;
        n.ui_high_contrast = json_bool(buf, "ui_high_contrast", false);
    }

    const char *ef = find_json_key(buf, "effects");
    if (ef) {
        n.lamp = json_bool(ef, "lamp", false);
        n.night = json_bool(ef, "night", false);
        n.heartbeat = json_bool(ef, "heartbeat", false);
        n.orbit = json_bool(ef, "orbit", false);
        n.etch = json_bool(ef, "etch", false);
        n.squint = json_bool(ef, "squint", false);
        n.halo = json_bool(ef, "halo", false);
        n.cloudy = json_bool(ef, "cloudy", false);
        n.sleep_mode = json_bool(ef, "sleep", false);
        n.sparkles = json_bool(ef, "sparkles", false);
    }

    const char *ae = find_json_key(buf, "auto_events");
    if (ae) {
        n.tear_sec = (int)clampf(json_float(ae, "tear_sec", 0.0f), 0.0f, 3600.0f);
        n.ripple_sec = (int)clampf(json_float(ae, "ripple_sec", 0.0f), 0.0f, 3600.0f);
        n.comet_sec = (int)clampf(json_float(ae, "comet_sec", 0.0f), 0.0f, 3600.0f);
        n.beam_sec = (int)clampf(json_float(ae, "beam_sec", 0.0f), 0.0f, 3600.0f);
        n.twist_sec = (int)clampf(json_float(ae, "twist_sec", 0.0f), 0.0f, 3600.0f);
    }

    const char *cp = find_json_key(buf, "custom_palette");
    if (cp) {
        n.custom_palette = json_bool(cp, "enabled", false);
        const char *keys[3][2] = {
            {"lid_light", "lid_dark"},
            {"iris_light", "iris_dark"},
            {"sclera_light", "sclera_dark"}
        };
        for (int r = 0; r < 3; r++) {
            for (int k = 0; k < 2; k++) {
                hex[0] = '\0';
                json_str(cp, keys[r][k], hex, sizeof(hex));
                if (parse_hex(hex, rgb)) {
                    n.cp[r][k][0] = rgb[0]; n.cp[r][k][1] = rgb[1]; n.cp[r][k][2] = rgb[2];
                }
            }
        }
    }

    *c = n;
    free(buf);
    return true;
}

static int serialize_config_json(const Config *c, char *out, size_t cap) {
    static const char *BG_PRESETS[6] = { "solid", "vignette", "aurora", "grid", "stars", "ember" };
    static const char *PARTICLE_MODES[7] = { "auto", "fireflies", "stardust", "matrix", "embers", "petals", "off" };
    static const char *BG_FITS[3] = { "cover", "contain", "center" };
    static const char *VIBE_STYLES[5] = { "headbob", "groove", "rave", "lofi", "aura" };
    static const char *PERSONALITIES[5] = { "cozy", "playful", "sleepy", "hunter", "zen" };
    static const char *IDLE_ANIMS[6] = { "breathing", "floating", "bounce", "sleep", "scan", "purr" };
    static const char *UI_FONTS_STR[3] = { "sans", "mono", "serif" };
    static const char *UI_SCALES_STR[3] = { "compact", "normal", "large" };
    static const char *UI_ACCENTS_STR[6] = { "lime", "sky", "violet", "amber", "rose", "white" };

    char style_val[80];
    if (c->cat_style < 0 && c->custom_char_id[0]) {
        snprintf(style_val, sizeof(style_val), "custom:%s", c->custom_char_id);
    } else {
        int si = (c->cat_style >= 0 && c->cat_style < NUM_CAT_STYLES) ? c->cat_style : 0;
        snprintf(style_val, sizeof(style_val), "%s", CAT_STYLE_NAMES[si]);
    }
    int vi = (c->variant >= 0 && c->variant < NUM_EYES) ? c->variant : 10;
    int bp = (c->bg_preset >= 0 && c->bg_preset < 6) ? c->bg_preset : 0;
    int ap = (c->ambient_particles >= 0 && c->ambient_particles < 7) ? c->ambient_particles : 0;
    int bf = (c->bg_image_fit >= 0 && c->bg_image_fit < 3) ? c->bg_image_fit : 0;
    int vs = (c->vibe_style >= 0 && c->vibe_style < 5) ? c->vibe_style : 0;
    int ps = (c->personality >= 0 && c->personality < 5) ? c->personality : 0;
    int ia = (c->idle_anim >= 0 && c->idle_anim < 6) ? c->idle_anim : 0;
    int uf = (c->ui_font >= 0 && c->ui_font < 3) ? c->ui_font : 0;
    int us = (c->ui_scale >= 0 && c->ui_scale < 3) ? c->ui_scale : 1;
    int ua = (c->ui_accent >= 0 && c->ui_accent < 6) ? c->ui_accent : 0;

    return snprintf(out, cap,
        "{\n"
        "  \"cat_mode\": true,\n"
        "  \"cat_style\": \"%s\",\n"
        "  \"custom_char_rev\": %d,\n"
        "  \"eye\": \"%s\",\n"
        "  \"background\": \"#%02x%02x%02x\",\n"
        "  \"bg_preset\": \"%s\",\n"
        "  \"ambient_particles\": \"%s\",\n"
        "  \"particle_density\": %.2f,\n"
        "  \"particle_speed\": %.2f,\n"
        "  \"bg_image_enabled\": %s,\n"
        "  \"bg_image_blend\": \"%s\",\n"
        "  \"bg_image_fit\": \"%s\",\n"
        "  \"bg_image_blur\": %d,\n"
        "  \"bg_image_dim\": %.3f,\n"
        "  \"bg_image_rev\": %d,\n"
        "  \"zoom\": %.3f,\n"
        "  \"offset_x\": %.2f,\n"
        "  \"offset_y\": %.2f,\n"
        "  \"opacity\": %.3f,\n"
        "  \"brightness\": %.3f,\n"
        "  \"contrast\": %.3f,\n"
        "  \"saturate\": %.3f,\n"
        "  \"hue_rotate\": %.1f,\n"
        "  \"track_mouse\": %s,\n"
        "  \"gaze_sensitivity\": %.3f,\n"
        "  \"invert_x\": %s,\n"
        "  \"invert_y\": %s,\n"
        "  \"click_action\": \"%s\",\n"
        "  \"right_click_action\": \"%s\",\n"
        "  \"fps\": %d,\n"
        "  \"pause_when_fullscreen\": %s,\n"
        "  \"ui_font\": \"%s\",\n"
        "  \"ui_text_size\": \"%s\",\n"
        "  \"ui_scale\": \"%s\",\n"
        "  \"ui_accent\": \"%s\",\n"
        "  \"ui_high_contrast\": %s,\n"
        "  \"music_reactive\": %s,\n"
        "  \"music_sensitivity\": %.3f,\n"
        "  \"music_glow\": %s,\n"
        "  \"idle_life\": %s,\n"
        "  \"vibe_style\": \"%s\",\n"
        "  \"personality\": \"%s\",\n"
        "  \"idle_anim\": \"%s\",\n"
        "  \"effects\": {\n"
        "    \"lamp\": %s, \"night\": %s, \"heartbeat\": %s, \"orbit\": %s, \"etch\": %s,\n"
        "    \"squint\": %s, \"halo\": %s, \"cloudy\": %s, \"sleep\": %s, \"sparkles\": %s\n"
        "  },\n"
        "  \"auto_events\": {\n"
        "    \"tear_sec\": %d, \"ripple_sec\": %d, \"comet_sec\": %d, \"beam_sec\": %d, \"twist_sec\": %d\n"
        "  },\n"
        "  \"custom_palette\": {\n"
        "    \"enabled\": %s,\n"
        "    \"lid_light\": \"#%02x%02x%02x\", \"lid_dark\": \"#%02x%02x%02x\",\n"
        "    \"iris_light\": \"#%02x%02x%02x\", \"iris_dark\": \"#%02x%02x%02x\",\n"
        "    \"sclera_light\": \"#%02x%02x%02x\", \"sclera_dark\": \"#%02x%02x%02x\"\n"
        "  }\n"
        "}\n",
        style_val, c->custom_char_rev, EYE_NAMES[vi],
        (unsigned)c->bg_r, (unsigned)c->bg_g, (unsigned)c->bg_b, BG_PRESETS[bp],
        PARTICLE_MODES[ap], (double)c->particle_density, (double)c->particle_speed,
        c->bg_image_enabled ? "true" : "false",
        c->bg_image_screen ? "screen" : "overlay",
        BG_FITS[bf], c->bg_image_blur, (double)c->bg_image_dim, c->bg_image_rev,
        (double)c->zoom, (double)c->offset_x, (double)c->offset_y,
        (double)c->opacity, (double)c->brightness, (double)c->contrast,
        (double)c->saturate, (double)c->hue_rotate,
        c->track_mouse ? "true" : "false", (double)c->gaze_sensitivity,
        c->invert_x ? "true" : "false", c->invert_y ? "true" : "false",
        c->click_action[0] ? c->click_action : "purr",
        c->right_click_action[0] ? c->right_click_action : "none",
        c->fps, c->pause_when_fullscreen ? "true" : "false",
        UI_FONTS_STR[uf], c->ui_text_size ? "large" : "normal",
        UI_SCALES_STR[us], UI_ACCENTS_STR[ua], c->ui_high_contrast ? "true" : "false",
        c->music_reactive ? "true" : "false", (double)c->music_sensitivity,
        c->music_glow ? "true" : "false", c->idle_life ? "true" : "false",
        VIBE_STYLES[vs], PERSONALITIES[ps], IDLE_ANIMS[ia],
        c->lamp ? "true" : "false", c->night ? "true" : "false",
        c->heartbeat ? "true" : "false", c->orbit ? "true" : "false",
        c->etch ? "true" : "false", c->squint ? "true" : "false",
        c->halo ? "true" : "false", c->cloudy ? "true" : "false",
        c->sleep_mode ? "true" : "false", c->sparkles ? "true" : "false",
        c->tear_sec, c->ripple_sec, c->comet_sec, c->beam_sec, c->twist_sec,
        c->custom_palette ? "true" : "false",
        (unsigned)clampf(c->cp[0][0][0],0,255), (unsigned)clampf(c->cp[0][0][1],0,255), (unsigned)clampf(c->cp[0][0][2],0,255),
        (unsigned)clampf(c->cp[0][1][0],0,255), (unsigned)clampf(c->cp[0][1][1],0,255), (unsigned)clampf(c->cp[0][1][2],0,255),
        (unsigned)clampf(c->cp[1][0][0],0,255), (unsigned)clampf(c->cp[1][0][1],0,255), (unsigned)clampf(c->cp[1][0][2],0,255),
        (unsigned)clampf(c->cp[1][1][0],0,255), (unsigned)clampf(c->cp[1][1][1],0,255), (unsigned)clampf(c->cp[1][1][2],0,255),
        (unsigned)clampf(c->cp[2][0][0],0,255), (unsigned)clampf(c->cp[2][0][1],0,255), (unsigned)clampf(c->cp[2][0][2],0,255),
        (unsigned)clampf(c->cp[2][1][0],0,255), (unsigned)clampf(c->cp[2][1][1],0,255), (unsigned)clampf(c->cp[2][1][2],0,255));
}

static void apply_config_to_engine(Engine *e, const Config *new_cfg, double t) {
    bool variant_changed = (e->prev_variant != new_cfg->variant);
    e->cfg = *new_cfg;
    if (variant_changed) {
        e->prev_variant = new_cfg->variant;
        rebuild_atlas(e);
    }
    rebuild_tiles(e);
    e->next_auto_tear = new_cfg->tear_sec > 0 ? t + new_cfg->tear_sec * 1000.0 : 1e18;
    e->next_auto_ripple = new_cfg->ripple_sec > 0 ? t + new_cfg->ripple_sec * 1000.0 : 1e18;
    e->next_auto_comet = new_cfg->comet_sec > 0 ? t + new_cfg->comet_sec * 1000.0 : 1e18;
    e->next_auto_beam = new_cfg->beam_sec > 0 ? t + new_cfg->beam_sec * 1000.0 : 1e18;
    e->next_auto_twist = new_cfg->twist_sec > 0 ? t + new_cfg->twist_sec * 1000.0 : 1e18;
}

static void engine_init(Engine *e) {
    memset(e, 0, sizeof(*e));
    e->rng_state = 0x12345678u;
    e->prev_variant = -1;
    set_default_config(&e->cfg);

    e->tiles = (uint32_t *)malloc((size_t)MAX_TILES * TILE_STRIDE * sizeof(uint32_t));
    e->albedo = (uint8_t *)malloc(ATLAS_SIZE * ATLAS_SIZE);
    e->pigment = (uint8_t *)malloc(ATLAS_SIZE * ATLAS_SIZE);

    for (int i = 0; i < COLS; i++) {
        float X = ((float)i + 0.5f) * 1300.0f / (float)COLS;
        /* Uniformly frame the complete eye (both corners + upper/lower eyelids) inside the canvas */
        float Xk = 651.0f + (X - 651.0f) * 1.20f;
        e->upper_margin[i] = 385.0f + (curve_at(Xk, 1) - 385.0f) / 1.20f;
        e->bottom_margin[i] = 385.0f + (curve_at(Xk, 2) - 385.0f) / 1.20f;
    }
    for (int j = 0; j < ROWS; j++) {
        float Y = ((float)j + 0.5f) * 795.0f / (float)ROWS;
        float ny = (Y - 385.0f) / 617.0f;
        for (int i = 0; i < COLS; i++) {
            float X = ((float)i + 0.5f) * 1300.0f / (float)COLS;
            float nx = (X - 651.0f) / 617.0f;
            float nz2 = 1.0f - nx * nx - ny * ny;
            e->grid[j * COLS + i] = (GridCell){
                nx, ny, sqrtf(nz2 > 0.003f ? nz2 : 0.003f), Y, hash2(i, j)
            };
        }
    }

    double t = now_ms();
    e->pupil = 0.195f;
    e->blink_start = -2000.0;
    e->next_blink = t + 3500.0;
    e->last_t = t;
    e->last_input = -10000.0;
    e->shock = -10000.0;
    e->end_dilation = -1.0;
    e->release_ms = 245.0f;
    e->close_ms = 85.0f;
    e->blink_depth = 1.0f;
    e->ring_t = e->water_t = e->comet_t = e->sweep_t = e->twist_t = -10000.0;
    e->purr_until = e->beat_test_until = -10000.0;
    e->next_idle_life = t + 8000.0;

    apply_config_to_engine(e, &e->cfg, t);
    engine_init_particles(e);
}

static void engine_free(Engine *e) {
    free(e->tiles);
    free(e->albedo);
    free(e->pigment);
    free(e->bg_raw_rgb);
    free(e->bg_scaled);
    free(e->cchar.cells);
}

static void engine_set_cfg_dir_from_path(Engine *e, const char *cfg_path) {
    if (!cfg_path || !cfg_path[0]) return;
    snprintf(e->cfg_dir, sizeof(e->cfg_dir), "%s", cfg_path);
    char *s1 = strrchr(e->cfg_dir, '/');
    char *s2 = strrchr(e->cfg_dir, '\\');
    char *s = (s1 && s2) ? (s1 > s2 ? s1 : s2) : (s1 ? s1 : s2);
    if (s) *s = '\0';
    else e->cfg_dir[0] = '\0';
}

static void engine_box_blur_bg(uint32_t *buf, int w, int h, int radius) {
    if (radius <= 0 || w < 4 || h < 4) return;
    if (radius > 12) radius = 12;
    uint32_t *tmp = (uint32_t *)malloc((size_t)w * (size_t)h * sizeof(uint32_t));
    if (!tmp) return;
    int diam = radius * 2 + 1;
    /* Two separable passes (horizontal + vertical) for smooth bokeh blur */
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < h; y++) {
            const uint32_t *src = buf + (size_t)y * w;
            uint32_t *dst = tmp + (size_t)y * w;
            uint32_t sr = 0, sg = 0, sb = 0;
            for (int k = -radius; k <= radius; k++) {
                int cx = k < 0 ? 0 : (k >= w ? w - 1 : k);
                uint32_t p = src[cx];
                sr += (p >> 16) & 255u; sg += (p >> 8) & 255u; sb += p & 255u;
            }
            for (int x = 0; x < w; x++) {
                dst[x] = (0xFFu << 24) | ((sr / (uint32_t)diam) << 16) | ((sg / (uint32_t)diam) << 8) | (sb / (uint32_t)diam);
                int lx = x - radius; if (lx < 0) lx = 0;
                int rx = x + radius + 1; if (rx >= w) rx = w - 1;
                uint32_t pl = src[lx], pr = src[rx];
                sr = sr + ((pr >> 16) & 255u) - ((pl >> 16) & 255u);
                sg = sg + ((pr >> 8) & 255u) - ((pl >> 8) & 255u);
                sb = sb + (pr & 255u) - (pl & 255u);
            }
        }
        for (int x = 0; x < w; x++) {
            uint32_t sr = 0, sg = 0, sb = 0;
            for (int k = -radius; k <= radius; k++) {
                int cy = k < 0 ? 0 : (k >= h ? h - 1 : k);
                uint32_t p = tmp[(size_t)cy * w + x];
                sr += (p >> 16) & 255u; sg += (p >> 8) & 255u; sb += p & 255u;
            }
            for (int y = 0; y < h; y++) {
                buf[(size_t)y * w + x] = (0xFFu << 24) | ((sr / (uint32_t)diam) << 16) | ((sg / (uint32_t)diam) << 8) | (sb / (uint32_t)diam);
                int ty = y - radius; if (ty < 0) ty = 0;
                int by = y + radius + 1; if (by >= h) by = h - 1;
                uint32_t pt = tmp[(size_t)ty * w + x], pb = tmp[(size_t)by * w + x];
                sr = sr + ((pb >> 16) & 255u) - ((pt >> 16) & 255u);
                sg = sg + ((pb >> 8) & 255u) - ((pt >> 8) & 255u);
                sb = sb + (pb & 255u) - (pt & 255u);
            }
        }
    }
    free(tmp);
}

/* Derive ambient backdrop & particle accent strictly from Backdrop Base Tint (bg_r/g/b),
 * completely decoupled from Gallery character color (cfg->variant). */
static void engine_backdrop_accent(const Config *cfg, int preset_hint, float *ar, float *ag, float *ab) {
    float br = (float)cfg->bg_r, bg = (float)cfg->bg_g, bb = (float)cfg->bg_b;
    float cmax = fmaxf(br, fmaxf(bg, bb));
    float cmin = fminf(br, fminf(bg, bb));
    float chroma = cmax - cmin;
    if (chroma >= 10.0f) {
        float nr = (br - cmin) / chroma;
        float ng = (bg - cmin) / chroma;
        float nb = (bb - cmin) / chroma;
        float sat = clamp01((chroma / fmaxf(cmax, 1.0f) - 0.18f) / 0.55f);
        float k = 0.35f + 0.65f * sat;
        *ar = mixf(145.0f, 38.0f + nr * 212.0f, k);
        *ag = mixf(165.0f, 38.0f + ng * 212.0f, k);
        *ab = mixf(205.0f, 38.0f + nb * 212.0f, k);
        return;
    }
    switch (preset_hint) {
        case 1: *ar = 140.0f; *ag = 162.0f; *ab = 208.0f; break;
        case 2: *ar = 84.0f;  *ag = 192.0f; *ab = 238.0f; break;
        case 3: *ar = 88.0f;  *ag = 188.0f; *ab = 228.0f; break;
        case 4: *ar = 166.0f; *ag = 196.0f; *ab = 248.0f; break;
        case 5: *ar = 242.0f; *ag = 128.0f; *ab = 62.0f;  break;
        default: *ar = 148.0f; *ag = 186.0f; *ab = 236.0f; break;
    }
}

static void engine_render_ambient_bg(Engine *e, int sw, int sh) {
    if (e->bg_scaled && !e->bg_scaled_is_photo &&
        e->bg_scaled_w == sw && e->bg_scaled_h == sh &&
        e->bg_scaled_preset == e->cfg.bg_preset &&
        e->bg_scaled_r == e->cfg.bg_r && e->bg_scaled_g == e->cfg.bg_g && e->bg_scaled_b == e->cfg.bg_b) {
        return;
    }
    free(e->bg_scaled);
    e->bg_scaled = (uint32_t *)malloc((size_t)sw * (size_t)sh * sizeof(uint32_t));
    if (!e->bg_scaled) return;
    e->bg_scaled_w = sw; e->bg_scaled_h = sh;
    e->bg_scaled_preset = e->cfg.bg_preset;
    e->bg_scaled_r = e->cfg.bg_r; e->bg_scaled_g = e->cfg.bg_g; e->bg_scaled_b = e->cfg.bg_b;
    e->bg_scaled_is_photo = false;

    int preset = e->cfg.bg_preset;
    float ar = 140.0f, ag = 162.0f, ab = 208.0f;
    engine_backdrop_accent(&e->cfg, preset, &ar, &ag, &ab);
    float br = (float)e->cfg.bg_r, bg = (float)e->cfg.bg_g, bb = (float)e->cfg.bg_b;

    for (int y = 0; y < sh; y++) {
        float ny = ((float)y + 0.5f) / (float)sh;
        float dy = (ny - 0.5f) * 2.0f;
        uint32_t *row = e->bg_scaled + (size_t)y * sw;
        for (int x = 0; x < sw; x++) {
            float nx = ((float)x + 0.5f) / (float)sw;
            float dx = (nx - 0.5f) * 2.0f;
            float r = br, g = bg, b = bb;
            if (preset == 1) { /* Midnight Studio Vignette */
                float d2 = dx * dx * 0.72f + dy * dy;
                float spot = expf(-d2 * 1.45f);
                r = br + (ar * 0.14f + 16.0f) * spot;
                g = bg + (ag * 0.14f + 18.0f) * spot;
                b = bb + (ab * 0.14f + 26.0f) * spot;
            } else if (preset == 2) { /* Aurora Gradient */
                float w1 = expf(-((nx - 0.25f) * (nx - 0.25f) * 3.8f + (ny - 0.22f) * (ny - 0.22f) * 5.2f));
                float w2 = expf(-((nx - 0.78f) * (nx - 0.78f) * 3.2f + (ny - 0.78f) * (ny - 0.78f) * 4.5f));
                r = br * 0.8f + ar * 0.24f * w1 + (ab * 0.16f + 18.0f) * w2;
                g = bg * 0.8f + ag * 0.24f * w1 + (ar * 0.10f + 14.0f) * w2;
                b = bb * 0.8f + ab * 0.24f * w1 + (ag * 0.20f + 36.0f) * w2;
            } else if (preset == 3) { /* Synth Grid */
                float spot = expf(-(dx * dx * 0.6f + dy * dy) * 1.1f);
                int gx = x % 44, gy = y % 44;
                float line = (gx == 0 || gy == 0) ? 1.0f : 0.0f;
                float dot  = (gx <= 1 && gy <= 1) ? 1.0f : 0.0f;
                float k = (line * 0.085f + dot * 0.14f) * (0.35f + 0.65f * spot);
                r = br + ar * k; g = bg + ag * k; b = bb + ab * k;
            } else if (preset == 4) { /* Deep Space Starfield */
                float glow = expf(-((nx - 0.5f)*(nx - 0.5f)*2.4f + (ny - 0.5f)*(ny - 0.5f)*3.0f));
                r = br + 8.0f * glow + ar * 0.05f * glow;
                g = bg + 10.0f * glow + ag * 0.05f * glow;
                b = bb + 22.0f * glow + ab * 0.08f * glow;
                uint32_t h = (uint32_t)(x * 374761393u + y * 668265263u);
                h = (h ^ (h >> 13)) * 1274126177u;
                h ^= (h >> 16);
                if ((h & 4095u) == 0u) {
                    float sb = 135.0f + (float)((h >> 12) & 127u);
                    r = sb * 0.88f + ar * 0.12f; g = sb * 0.92f + ag * 0.08f; b = sb;
                } else if ((h & 1023u) == 1u) {
                    r += 48.0f; g += 52.0f; b += 66.0f;
                }
            } else if (preset == 5) { /* Warm Ember Horizon */
                float hor = expf(-powf((ny - 0.88f) / 0.36f, 2.0f));
                float mid = expf(-powf(dx / 1.15f, 2.0f));
                float e_k = hor * (0.45f + 0.55f * mid);
                r = br + (74.0f + ar * 0.18f) * e_k;
                g = bg + (28.0f + ag * 0.12f) * e_k;
                b = bb + (14.0f + ab * 0.06f) * e_k;
            }
            uint32_t ur = (uint32_t)clampf(r, 0.0f, 255.0f);
            uint32_t ug = (uint32_t)clampf(g, 0.0f, 255.0f);
            uint32_t ub = (uint32_t)clampf(b, 0.0f, 255.0f);
            row[x] = (0xFFu << 24) | (ur << 16) | (ug << 8) | ub;
        }
    }
}

static void engine_sync_bg_image(Engine *e, int sw, int sh) {
    if (!e->cfg.bg_image_enabled) {
        if (e->cfg.bg_preset > 0) engine_render_ambient_bg(e, sw, sh);
        return;
    }
    if (e->cfg_dir[0] == '\0') return;

    /* Reload raw image if revision changed or not yet loaded */
    if (!e->bg_raw_rgb || e->bg_loaded_rev != e->cfg.bg_image_rev) {
        free(e->bg_raw_rgb);
        e->bg_raw_rgb = NULL;
        e->bg_raw_w = e->bg_raw_h = 0;
        e->bg_loaded_rev = e->cfg.bg_image_rev;
        e->bg_scaled_w = e->bg_scaled_h = 0;

        char img_path[1100];
#ifdef _WIN32
        snprintf(img_path, sizeof(img_path), "%s\\bg_image.raw", e->cfg_dir);
#else
        snprintf(img_path, sizeof(img_path), "%s/bg_image.raw", e->cfg_dir);
#endif
        FILE *f = engine_open_utf8_rb(img_path);
        if (f) {
            uint8_t hdr[12];
            if (fread(hdr, 1, 12, f) == 12 && memcmp(hdr, "VEBG", 4) == 0) {
                uint32_t iw = (uint32_t)hdr[4] | ((uint32_t)hdr[5] << 8) | ((uint32_t)hdr[6] << 16) | ((uint32_t)hdr[7] << 24);
                uint32_t ih = (uint32_t)hdr[8] | ((uint32_t)hdr[9] << 8) | ((uint32_t)hdr[10] << 16) | ((uint32_t)hdr[11] << 24);
                if (iw >= 16 && iw <= 4096 && ih >= 16 && ih <= 4096) {
                    size_t nbytes = (size_t)iw * (size_t)ih * 3u;
                    uint8_t *rgb = (uint8_t *)malloc(nbytes);
                    if (rgb && fread(rgb, 1, nbytes, f) == nbytes) {
                        e->bg_raw_rgb = rgb;
                        e->bg_raw_w = (int)iw;
                        e->bg_raw_h = (int)ih;
                    } else {
                        free(rgb);
                    }
                }
            }
            fclose(f);
        }
    }

    if (!e->bg_raw_rgb) return;
    if (e->bg_scaled && e->bg_scaled_is_photo &&
        e->bg_scaled_w == sw && e->bg_scaled_h == sh &&
        e->bg_scaled_fit == e->cfg.bg_image_fit &&
        e->bg_scaled_blur == e->cfg.bg_image_blur &&
        fabsf(e->bg_scaled_dim - e->cfg.bg_image_dim) < 0.002f) {
        return;
    }

    free(e->bg_scaled);
    e->bg_scaled = (uint32_t *)malloc((size_t)sw * (size_t)sh * sizeof(uint32_t));
    if (!e->bg_scaled) return;
    e->bg_scaled_w = sw;
    e->bg_scaled_h = sh;
    e->bg_scaled_dim = e->cfg.bg_image_dim;
    e->bg_scaled_fit = e->cfg.bg_image_fit;
    e->bg_scaled_blur = e->cfg.bg_image_blur;
    e->bg_scaled_is_photo = true;

    /* Scale bg_raw_rgb -> bg_scaled supporting Cover (0), Contain (1), and Center (2) */
    float sc_x = (float)sw / (float)e->bg_raw_w;
    float sc_y = (float)sh / (float)e->bg_raw_h;
    float sc = (e->cfg.bg_image_fit == 1) ? (sc_x < sc_y ? sc_x : sc_y)
             : ((e->cfg.bg_image_fit == 2) ? 1.0f : (sc_x > sc_y ? sc_x : sc_y));
    float crop_w = (float)sw / sc;
    float crop_h = (float)sh / sc;
    float off_x = ((float)e->bg_raw_w - crop_w) * 0.5f;
    float off_y = ((float)e->bg_raw_h - crop_h) * 0.5f;
    float dim = 1.0f - clampf(e->cfg.bg_image_dim, 0.0f, 0.85f);
    uint32_t pad_px = (0xFFu << 24) | ((uint32_t)e->cfg.bg_r << 16) | ((uint32_t)e->cfg.bg_g << 8) | (uint32_t)e->cfg.bg_b;

    for (int y = 0; y < sh; y++) {
        float sy = off_y + ((float)y + 0.5f) / sc;
        int iy = (int)floorf(sy);
        uint32_t *drow = e->bg_scaled + (size_t)y * (size_t)sw;
        if (iy < 0 || iy >= e->bg_raw_h) {
            for (int x = 0; x < sw; x++) drow[x] = pad_px;
            continue;
        }
        const uint8_t *srow = e->bg_raw_rgb + (size_t)iy * (size_t)e->bg_raw_w * 3u;
        for (int x = 0; x < sw; x++) {
            float sx = off_x + ((float)x + 0.5f) / sc;
            int ix = (int)floorf(sx);
            if (ix < 0 || ix >= e->bg_raw_w) {
                drow[x] = pad_px;
                continue;
            }
            const uint8_t *p = srow + (size_t)ix * 3u;
            uint32_t r = (uint32_t)((float)p[0] * dim);
            uint32_t g = (uint32_t)((float)p[1] * dim);
            uint32_t b = (uint32_t)((float)p[2] * dim);
            drow[x] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
        }
    }
    if (e->cfg.bg_image_blur > 0) {
        engine_box_blur_bg(e->bg_scaled, sw, sh, e->cfg.bg_image_blur);
    }
}

static void engine_set_cursor(Engine *e, float nx, float ny, int click_btn, double t) {
    if (e->cfg.track_mouse) {
        float ox = e->cfg.offset_x / 100.0f;
        float oy = e->cfg.offset_y / 100.0f;
        float inv_x = e->cfg.invert_x ? -1.0f : 1.0f;
        float inv_y = e->cfg.invert_y ? -1.0f : 1.0f;
        float dx = (nx - (0.5f + ox)) * inv_x;
        float dy = (ny - (0.5f + oy)) * inv_y;
        float sens = e->cfg.gaze_sensitivity;
        float X = 650.0f + dx * 1300.0f * sens;
        float Y = 385.0f + dy * 795.0f * sens;
        e->target_x = 0.57f * tanhf((X - 650.0f) / 370.0f);
        e->target_y = 0.39f * tanhf((Y - 385.0f) / 240.0f);
        /* Direct mouse direction vector from screen center (-1..+1) to steer ambient particles */
        e->cursor_dx = clampf((nx - 0.5f) * 2.0f * inv_x, -1.0f, 1.0f);
        e->cursor_dy = clampf((ny - 0.5f) * 2.0f * inv_y, -1.0f, 1.0f);
        e->last_input = t;
    }
    if (click_btn == 1) trigger_action(e, e->cfg.click_action, t);
    else if (click_btn == 3) trigger_action(e, e->cfg.right_click_action, t);
}

static inline uint32_t blend_px(uint32_t bg, uint32_t fg, uint32_t alpha256) {
    uint32_t inv = 256u - alpha256;
    uint32_t r = (((bg >> 16) & 255u) * inv + ((fg >> 16) & 255u) * alpha256) >> 8;
    uint32_t g = (((bg >> 8) & 255u) * inv + ((fg >> 8) & 255u) * alpha256) >> 8;
    uint32_t b = ((bg & 255u) * inv + (fg & 255u) * alpha256) >> 8;
    return (0xFFu << 24) | (r << 16) | (g << 8) | b;
}

static inline uint32_t screen_px(uint32_t bg, uint32_t fg, int br, int bgc, int bb, uint32_t op256) {
    int fr = (int)((fg >> 16) & 255u) - br; if (fr < 0) fr = 0;
    int fg_ = (int)((fg >> 8) & 255u) - bgc; if (fg_ < 0) fg_ = 0;
    int fb = (int)(fg & 255u) - bb; if (fb < 0) fb = 0;
    uint32_t lr = ((uint32_t)fr * op256) >> 8;
    uint32_t lg = ((uint32_t)fg_ * op256) >> 8;
    uint32_t lb = ((uint32_t)fb * op256) >> 8;
    uint32_t r0 = (bg >> 16) & 255u, g0 = (bg >> 8) & 255u, b0 = bg & 255u;
    uint32_t r = 255u - (((255u - r0) * (255u - lr)) >> 8);
    uint32_t g = 255u - (((255u - g0) * (255u - lg)) >> 8);
    uint32_t b = 255u - (((255u - b0) * (255u - lb)) >> 8);
    return (0xFFu << 24) | (r << 16) | (g << 8) | b;
}

static inline void add_px_clamped(uint32_t *px, int ar, int ag, int ab) {
    uint32_t p = *px;
    int r = (int)((p >> 16) & 255u) + ar; if (r > 255) r = 255;
    int g = (int)((p >> 8) & 255u)  + ag; if (g > 255) g = 255;
    int b = (int)(p & 255u)         + ab; if (b > 255) b = 255;
    *px = (0xFFu << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void draw_soft_disc_add(uint32_t *dst, int sw, int sh, float cx, float cy, float rad,
                               float cr, float cg, float cb, float intensity) {
    if (rad < 0.8f || intensity < 0.01f) return;
    int x0 = (int)floorf(cx - rad), x1 = (int)ceilf(cx + rad);
    int y0 = (int)floorf(cy - rad), y1 = (int)ceilf(cy + rad);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= sw) x1 = sw - 1;
    if (y1 >= sh) y1 = sh - 1;
    float inv_r2 = 1.0f / (rad * rad);
    for (int y = y0; y <= y1; y++) {
        float dy = (float)y - cy;
        float dy2 = dy * dy;
        uint32_t *row = dst + (size_t)y * (size_t)sw;
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x - cx;
            float u = (dx * dx + dy2) * inv_r2;
            if (u >= 1.0f) continue;
            float fall = 1.0f - u;
            float k = fall * fall * intensity;
            /* Hot white-tinted incandescent center */
            float core = (u < 0.16f) ? ((0.16f - u) * 3.8f * intensity) : 0.0f;
            int ar = (int)(cr * k + 255.0f * core);
            int ag = (int)(cg * k + 255.0f * core);
            int ab = (int)(cb * k + 255.0f * core);
            if (ar | ag | ab) add_px_clamped(&row[x], ar, ag, ab);
        }
    }
}

/* Full-screen living ambient particles composited around the companion (runs in <0.25 ms at 1080p!) */
static void engine_render_particles(Engine *e, uint32_t *dst, int sw, int sh) {
    if (!e->particles_init) engine_init_particles(e);
    int mode = engine_effective_particle_mode(e);
    if (mode == 0 || sw < 64 || sh < 64) return;

    int count = (int)lrintf(58.0f * clampf(e->cfg.particle_density, 0.2f, 1.5f));
    if (count < 8) count = 8;
    if (count > MAX_AMBIENT_PARTICLES) count = MAX_AMBIENT_PARTICLES;

    /* Backdrop-harmonized particle colors (independent of Gallery character color!) */
    float br = (float)e->cfg.bg_r, bg = (float)e->cfg.bg_g, bb = (float)e->cfg.bg_b;
    float bg_chroma = fmaxf(br, fmaxf(bg, bb)) - fminf(br, fminf(bg, bb));
    float bar = 148.0f, bag = 186.0f, bab = 236.0f;
    engine_backdrop_accent(&e->cfg, e->cfg.bg_preset, &bar, &bag, &bab);

    float tr = 246.0f, tg = 212.0f, tb = 118.0f;
    float sr = 255.0f, sg = 234.0f, sb = 186.0f;
    if (mode == 1) { /* Fireflies */
        tr = 246.0f; tg = 210.0f; tb = 112.0f;
        sr = 255.0f; sg = 238.0f; sb = 184.0f;
    } else if (mode == 2) { /* Stardust */
        tr = 166.0f; tg = 204.0f; tb = 255.0f;
        sr = 224.0f; sg = 236.0f; sb = 255.0f;
    } else if (mode == 3) { /* Matrix */
        tr = 86.0f;  tg = 236.0f; tb = 132.0f;
        sr = 168.0f; sg = 255.0f; sb = 196.0f;
    } else if (mode == 4) { /* Embers */
        tr = 255.0f; tg = 138.0f; tb = 52.0f;
        sr = 255.0f; sg = 204.0f; sb = 116.0f;
    } else if (mode == 5) { /* Petals */
        tr = 255.0f; tg = 176.0f; tb = 216.0f;
        sr = 255.0f; sg = 222.0f; sb = 238.0f;
    }
    if (bg_chroma >= 10.0f) {
        float tint_k = (mode == 4 || mode == 5) ? 0.35f : 0.65f;
        tr = mixf(tr, bar, tint_k);
        tg = mixf(tg, bag, tint_k);
        tb = mixf(tb, bab, tint_k);
        sr = mixf(sr, mixf(bar, 255.0f, 0.35f), tint_k);
        sg = mixf(sg, mixf(bag, 255.0f, 0.35f), tint_k);
        sb = mixf(sb, mixf(bab, 255.0f, 0.35f), tint_k);
    }

    float res_sc = (float)sh / 1080.0f;
    if (res_sc < 0.42f) res_sc = 0.42f;
    float beat_glow = 1.0f + clampf((e->vibe_beat * 0.55f + e->vibe_bass * 0.25f) * e->cfg.music_sensitivity, 0.0f, 0.75f);

    /* Companion center & protective breathing radius so particles frame rather than clutter the face */
    float comp_cx = (0.5f + e->cfg.offset_x / 100.0f) * (float)sw;
    float comp_cy = (0.5f + e->cfg.offset_y / 100.0f) * (float)sh;
    float comp_r = (float)(sw < sh ? sw : sh) * 0.25f * clampf(e->cfg.zoom, 0.45f, 1.8f);
    float inv_comp_r = 1.0f / (comp_r > 32.0f ? comp_r : 32.0f);

    static const uint8_t MATRIX_GLYPHS[8] = { 3, 6, 7, 8, 9, 10, 12, 15 }; /* : + = i l x Z # */

    for (int i = 0; i < count; i++) {
        const AmbientParticle *p = &e->particles[i];
        float nx = p->x;
        float ny = p->y;
        if (nx < 0.0f) nx += 1.0f; else if (nx >= 1.0f) nx -= 1.0f;
        if (ny < 0.0f) ny += 1.0f; else if (ny >= 1.0f) ny -= 1.0f;

        float px = nx * (float)sw;
        float py = ny * (float)sh;

        /* Softly dim particles directly over the companion's face, full glow all around it */
        float cd = hypotf(px - comp_cx, py - comp_cy) * inv_comp_r;
        float face_fade = 0.14f + 0.86f * smoothf((cd - 0.55f) / 0.85f);

        float tw = 0.5f + 0.5f * sinf(p->phase);
        float cr = (i & 1) ? tr : mixf(tr, sr, 0.45f);
        float cg = (i & 1) ? tg : mixf(tg, sg, 0.45f);
        float cb = (i & 1) ? tb : mixf(tb, sb, 0.45f);

        if (mode == 1) {
            /* FIREFLIES: warm breathing bokeh orbs + luminous incandescent cores */
            float pulse = 0.24f + 0.76f * (tw * tw);
            float rad = (4.5f + 8.5f * p->depth * p->size) * res_sc;
            float inten = (0.34f + 0.52f * p->depth) * pulse * face_fade * beat_glow;
            draw_soft_disc_add(dst, sw, sh, px, py, rad, cr, cg, cb, inten);
        } else if (mode == 2) {
            /* STARDUST: soft nebula motes + crisp twinkling 4-point star crosses */
            float pulse = 0.34f + 0.66f * (tw * tw);
            float rad = (3.0f + 6.4f * p->depth * p->size) * res_sc;
            float inten = (0.38f + 0.56f * p->depth) * pulse * face_fade * beat_glow;
            draw_soft_disc_add(dst, sw, sh, px, py, rad, cr, cg, cb, inten * 0.90f);

            /* 4-point star flare spikes on brighter mid/foreground stars */
            if (p->depth > 0.46f && pulse > 0.36f) {
                int arm = (int)lrintf((8.0f + 13.0f * p->depth * pulse) * res_sc);
                int ix = (int)lrintf(px), iy = (int)lrintf(py);
                for (int k = -arm; k <= arm; k++) {
                    float f = 1.0f - fabsf((float)k) / (float)(arm + 1);
                    float sp = f * f * inten * 0.96f;
                    int ar = (int)(mixf(cr, 255.0f, 0.45f) * sp);
                    int ag = (int)(mixf(cg, 255.0f, 0.45f) * sp);
                    int ab = (int)(mixf(cb, 255.0f, 0.45f) * sp);
                    if (ix + k >= 0 && ix + k < sw && iy >= 0 && iy < sh) {
                        add_px_clamped(&dst[(size_t)iy * (size_t)sw + (size_t)(ix + k)], ar, ag, ab);
                    }
                    if (iy + k >= 0 && iy + k < sh && ix >= 0 && ix < sw) {
                        add_px_clamped(&dst[(size_t)(iy + k) * (size_t)sw + (size_t)ix], ar, ag, ab);
                    }
                }
            }
        } else if (mode == 3) {
            /* MATRIX: authentic luminous ASCII cyber glyphs + trailing digital phosphor streams */
            float flicker = 0.42f + 0.58f * tw;
            float inten = (0.42f + 0.56f * p->depth) * flicker * face_fade * beat_glow;
            int gidx = MATRIX_GLYPHS[(p->glyph + (int)(e->particle_clock * 1.4f + (float)(i & 3))) & 7];
            const uint8_t *mask = VE_CHAR_MASKS[gidx];
            int scale = (p->depth > 0.48f) ? 2 : 1;
            int gx0 = (int)lrintf(px) - (VE_GW * scale) / 2;
            int gy0 = (int)lrintf(py) - (VE_GH * scale) / 2;

            /* Soft neon phosphor glow behind each cyber glyph */
            draw_soft_disc_add(dst, sw, sh, px, py, (6.5f + 6.5f * p->depth) * res_sc, cr, cg, cb, inten * 0.34f);

            for (int gy = 0; gy < VE_GH; gy++) {
                for (int gx = 0; gx < VE_GW; gx++) {
                    uint8_t mv = mask[gy * VE_GW + gx];
                    if (mv < 18) continue;
                    float k = ((float)mv / 255.0f) * inten;
                    int ar = (int)(mixf(cr, 255.0f, 0.16f) * k);
                    int ag = (int)(mixf(cg, 255.0f, 0.16f) * k);
                    int ab = (int)(mixf(cb, 255.0f, 0.16f) * k);
                    for (int sy = 0; sy < scale; sy++) {
                        int yy = gy0 + gy * scale + sy;
                        if (yy < 0 || yy >= sh) continue;
                        uint32_t *row = dst + (size_t)yy * (size_t)sw;
                        for (int sx = 0; sx < scale; sx++) {
                            int xx = gx0 + gx * scale + sx;
                            if (xx >= 0 && xx < sw) add_px_clamped(&row[xx], ar, ag, ab);
                        }
                    }
                }
            }
            /* Crisp 3-step fading vertical digital trail behind each glyph */
            float dir = (i % 3 == 0) ? 1.0f : -1.0f;
            for (int tr_i = 1; tr_i <= 3; tr_i++) {
                float ty = py + dir * (float)tr_i * ((float)(VE_GH * scale + 3));
                float tk = inten * (0.42f / (float)tr_i);
                draw_soft_disc_add(dst, sw, sh, px, ty, (2.2f + 1.6f * p->depth) * res_sc, cr, cg, cb, tk);
            }
        } else if (mode == 4) {
            /* EMBERS: glowing sparks with hot core + trail streaming behind flight direction */
            float pulse = 0.42f + 0.58f * tw;
            float rad = (3.4f + 6.4f * p->depth * p->size) * res_sc;
            float inten = (0.40f + 0.54f * p->depth) * pulse * face_fade * beat_glow;
            draw_soft_disc_add(dst, sw, sh, px, py, rad, cr, cg, cb, inten);
            float tdx = -e->part_wind_x * 2.4f * res_sc;
            float tdy = (2.4f - e->part_wind_y * 2.4f) * res_sc;
            for (int tl = 1; tl <= 4; tl++) {
                float ty = py + (float)tl * tdy;
                float tx = px + (float)tl * tdx;
                float tf = (1.0f - (float)tl / 5.0f) * inten * 0.42f;
                draw_soft_disc_add(dst, sw, sh, tx, ty, rad * 0.48f, cr, cg * 0.78f, cb * 0.5f, tf);
            }
        } else if (mode == 5) {
            /* PETALS: soft drifting tilted luminous blossom petals */
            float ang = p->phase * 0.65f + (float)i * 0.7f;
            float ca = cosf(ang), sa = sinf(ang);
            float rx = (5.8f + 6.2f * p->depth * p->size) * res_sc;
            float ry = rx * 0.44f;
            float inten = (0.34f + 0.48f * p->depth) * (0.72f + 0.28f * tw) * face_fade * beat_glow;
            int box = (int)ceilf(rx) + 1;
            int ix0 = (int)floorf(px) - box, ix1 = (int)ceilf(px) + box;
            int iy0 = (int)floorf(py) - box, iy1 = (int)ceilf(py) + box;
            if (ix0 < 0) ix0 = 0;
            if (iy0 < 0) iy0 = 0;
            if (ix1 >= sw) ix1 = sw - 1;
            if (iy1 >= sh) iy1 = sh - 1;
            float inv_rx2 = 1.0f / (rx * rx), inv_ry2 = 1.0f / (ry * ry);
            for (int y = iy0; y <= iy1; y++) {
                float dy = (float)y - py;
                uint32_t *row = dst + (size_t)y * (size_t)sw;
                for (int x = ix0; x <= ix1; x++) {
                    float dx = (float)x - px;
                    float lx = dx * ca + dy * sa;
                    float ly = -dx * sa + dy * ca;
                    float u = lx * lx * inv_rx2 + ly * ly * inv_ry2;
                    if (u >= 1.0f) continue;
                    float k = (1.0f - u) * (1.0f - u * 0.35f) * inten;
                    add_px_clamped(&row[x], (int)(cr * k), (int)(cg * k), (int)(cb * k));
                }
            }
        }
    }

    /* Render graceful shooting stars in Stardust mode */
    if (mode == 2) {
        for (int k = 0; k < MAX_AMBIENT_STREAKS; k++) {
            const AmbientStreak *st = &e->streaks[k];
            if (!st->active) continue;
            float u_life = clamp01(st->life / st->max_life);
            float env = sinf(u_life * (float)M_PI);
            float hx = st->x * (float)sw, hy = st->y * (float)sh;
            float vlen = hypotf(st->vx, st->vy);
            if (vlen < 0.001f) continue;
            float dx = -st->vx / vlen, dy = -st->vy / vlen;
            float tail_px = 78.0f * res_sc;
            int steps = 28;
            for (int s = 0; s < steps; s++) {
                float f = (float)s / (float)steps;
                float sx_p = hx + dx * f * tail_px;
                float sy_p = hy + dy * f * tail_px;
                float cd = hypotf(sx_p - comp_cx, sy_p - comp_cy) * inv_comp_r;
                float ff = 0.20f + 0.80f * smoothf((cd - 0.55f) / 0.85f);
                float fall = (1.0f - f);
                float rad = (1.2f + 2.8f * fall) * res_sc;
                draw_soft_disc_add(dst, sw, sh, sx_p, sy_p, rad,
                                   mixf(tr, 255.0f, 0.5f * fall),
                                   mixf(tg, 255.0f, 0.5f * fall),
                                   mixf(tb, 255.0f, 0.5f * fall),
                                   env * fall * fall * ff * 0.68f);
            }
        }
    }
}

/* Fast fullscreen aspect-COVER blit of eye_buf (1152x700) into screen_buf (sw x sh).
 * Supports both solid background and floating/hologram compositing over a user background image. */
static void blit_to_screen(Engine *e, uint32_t *dst, int sw, int sh, int *x_map) {
    uint32_t bg_px = (0xFFu << 24) | ((uint32_t)e->cfg.bg_r << 16)
                   | ((uint32_t)e->cfg.bg_g << 8) | (uint32_t)e->cfg.bg_b;

    bool has_backdrop = e->cfg.bg_image_enabled || (e->cfg.bg_preset > 0);
    if (has_backdrop) {
        engine_sync_bg_image(e, sw, sh);
    }
    const uint32_t *bg_img = (has_backdrop && e->bg_scaled &&
                              e->bg_scaled_w == sw && e->bg_scaled_h == sh)
                           ? e->bg_scaled : NULL;

    float sx = (float)sw / (float)EYE_W;
    float sy = (float)sh / (float)EYE_H;
    /* Fit the padded 1.26x coordinate canvas inside the monitor so animations NEVER hit an invisible edge! */
    float base_scale = (sx < sy ? sx : sy) * 1.05f * e->cfg.zoom;
    int dw = (int)lrintf((float)EYE_W * base_scale);
    int dh = (int)lrintf((float)EYE_H * base_scale);
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;

    int ox = (sw - dw) / 2 + (int)lrintf((e->cfg.offset_x / 100.0f) * (float)sw - e->light_x * 5.0f);
    int oy = (sh - dh) / 2 + (int)lrintf((e->cfg.offset_y / 100.0f) * (float)sh - e->light_y * 4.0f);

    int x0 = ox < 0 ? 0 : ox;
    int y0 = oy < 0 ? 0 : oy;
    int x1 = ox + dw > sw ? sw : ox + dw;
    int y1 = oy + dh > sh ? sh : oy + dh;

    /* Fill top/bottom bars if zoomed out or offset */
    for (int y = 0; y < y0; y++) {
        uint32_t *row = dst + (size_t)y * sw;
        if (bg_img) memcpy(row, bg_img + (size_t)y * sw, (size_t)sw * sizeof(uint32_t));
        else for (int x = 0; x < sw; x++) row[x] = bg_px;
    }
    for (int y = y1; y < sh; y++) {
        uint32_t *row = dst + (size_t)y * sw;
        if (bg_img) memcpy(row, bg_img + (size_t)y * sw, (size_t)sw * sizeof(uint32_t));
        else for (int x = 0; x < sw; x++) row[x] = bg_px;
    }

    if (x0 >= x1 || y0 >= y1) return;

    float inv_dw = (float)EYE_W / (float)dw;
    float inv_dh = (float)EYE_H / (float)dh;

    for (int x = x0; x < x1; x++) {
        int ex = (int)((float)(x - ox) * inv_dw);
        if (ex >= EYE_W) ex = EYE_W - 1;
        x_map[x] = ex;
    }

    uint32_t op256 = (uint32_t)lrintf(clampf(e->cfg.opacity, 0.1f, 1.0f) * 256.0f);

    if (bg_img) {
        /* Composite companion ON TOP of background image or ambient backdrop! */
        bool is_screen = e->cfg.bg_image_enabled && e->cfg.bg_image_screen;
        for (int y = y0; y < y1; y++) {
            uint32_t *row = dst + (size_t)y * sw;
            const uint32_t *bgrow = bg_img + (size_t)y * sw;
            if (x0 > 0) memcpy(row, bgrow, (size_t)x0 * sizeof(uint32_t));
            int ey = (int)((float)(y - oy) * inv_dh);
            if (ey >= EYE_H) ey = EYE_H - 1;
            const uint32_t *src = e->eye_buf + (size_t)ey * EYE_W;
            const uint8_t *arow = e->cell_alpha + (size_t)(ey / VE_GH) * COLS;

            if (is_screen) {
                for (int x = x0; x < x1; x++) {
                    int ex = x_map[x];
                    uint32_t ca = arow[ex / VE_GW];
                    if (ca == 0) row[x] = bgrow[x];
                    else row[x] = screen_px(bgrow[x], src[ex], 6, 7, 11, (ca * op256) >> 8);
                }
            } else {
                for (int x = x0; x < x1; x++) {
                    int ex = x_map[x];
                    uint32_t ca = arow[ex / VE_GW];
                    if (ca == 0) {
                        row[x] = bgrow[x];
                    } else {
                        uint32_t a = (ca * op256) >> 8;
                        if (a >= 254u) row[x] = src[ex];
                        else row[x] = blend_px(bgrow[x], src[ex], a);
                    }
                }
            }
            if (x1 < sw) memcpy(row + x1, bgrow + x1, (size_t)(sw - x1) * sizeof(uint32_t));
        }
        engine_render_particles(e, dst, sw, sh);
        return;
    }

    /* Solid Base Tint backdrop: composite character strictly via cell_alpha so Base Tint ONLY colors the backdrop! */
    bool any_exposed = (x0 > 0) || (x1 < sw) || (y0 > 0) || (y1 < sh);
    int fx_w = dw / 20; if (fx_w < 1) fx_w = 1;
    int fy_h = dh / 16; if (fy_h < 1) fy_h = 1;
    for (int y = y0; y < y1; y++) {
        uint32_t *row = dst + (size_t)y * sw;
        for (int x = 0; x < x0; x++) row[x] = bg_px;
        int ey = (int)((float)(y - oy) * inv_dh);
        if (ey >= EYE_H) ey = EYE_H - 1;
        const uint32_t *src = e->eye_buf + (size_t)ey * EYE_W;
        const uint8_t *arow = e->cell_alpha + (size_t)(ey / VE_GH) * COLS;

        float vy = 1.0f;
        if (any_exposed) {
            if (y0 > 0 && (y - y0) < fy_h) vy = smoothf((float)(y - y0) / (float)fy_h);
            if (y1 < sh && (y1 - 1 - y) < fy_h) {
                float vy2 = smoothf((float)(y1 - 1 - y) / (float)fy_h);
                if (vy2 < vy) vy = vy2;
            }
        }

        for (int x = x0; x < x1; x++) {
            int ex = x_map[x];
            uint32_t ca = arow[ex / VE_GW];
            if (ca == 0) {
                row[x] = bg_px;
                continue;
            }
            uint32_t a = (ca * op256) >> 8;
            if (any_exposed) {
                float vx = 1.0f;
                if (x0 > 0 && (x - x0) < fx_w) vx = smoothf((float)(x - x0) / (float)fx_w);
                if (x1 < sw && (x1 - 1 - x) < fx_w) {
                    float vx2 = smoothf((float)(x1 - 1 - x) / (float)fx_w);
                    if (vx2 < vx) vx = vx2;
                }
                float v = vx * vy;
                if (v < 0.996f) a = (uint32_t)((float)a * v);
            }
            if (a >= 254u) row[x] = src[ex];
            else if (a == 0u) row[x] = bg_px;
            else row[x] = blend_px(bg_px, src[ex], a);
        }
        for (int x = x1; x < sw; x++) row[x] = bg_px;
    }
    engine_render_particles(e, dst, sw, sh);
}

static void check_trigger_file(Engine *e, const char *trigger_path, double t) {
    if (!trigger_path || !trigger_path[0]) return;
    FILE *f = engine_open_utf8_rb(trigger_path);
    if (!f) return;
    char cmd[64] = {0};
    if (fgets(cmd, sizeof(cmd), f)) {
        char *p = cmd;
        while (*p && !isspace((unsigned char)*p)) p++;
        *p = '\0';
        trigger_action(e, cmd, t);
    }
    fclose(f);
#ifdef _WIN32
    int wlen = MultiByteToWideChar(CP_UTF8, 0, trigger_path, -1, NULL, 0);
    if (wlen > 0) {
        wchar_t *wp = (wchar_t *)malloc((size_t)wlen * sizeof(wchar_t));
        if (wp) { MultiByteToWideChar(CP_UTF8, 0, trigger_path, -1, wp, wlen); DeleteFileW(wp); free(wp); }
    }
#else
    remove(trigger_path);
#endif
}

/* ==================== LINUX X11 BACKEND ==================== */
#ifndef _WIN32

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_reload = 0;

static void on_term(int sig) { (void)sig; g_running = 0; }
static void on_usr1(int sig) { (void)sig; g_reload = 1; }

/* Use persistent POSIX sigaction (SA_RESTART) — NEVER SysV one-shot signal(),
 * which under _POSIX_C_SOURCE resets SIGUSR1 to SIG_DFL and kills the wallpaper on the 2nd edit! */
static void install_linux_signals(void) {
    struct sigaction sa_term;
    memset(&sa_term, 0, sizeof(sa_term));
    sa_term.sa_handler = on_term;
    sigemptyset(&sa_term.sa_mask);
    sa_term.sa_flags = 0;
    sigaction(SIGINT, &sa_term, NULL);
    sigaction(SIGTERM, &sa_term, NULL);

    struct sigaction sa_usr1;
    memset(&sa_usr1, 0, sizeof(sa_usr1));
    sa_usr1.sa_handler = on_usr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = SA_RESTART;
    sigaction(SIGUSR1, &sa_usr1, NULL);

    struct sigaction sa_ign;
    memset(&sa_ign, 0, sizeof(sa_ign));
    sa_ign.sa_handler = SIG_IGN;
    sigemptyset(&sa_ign.sa_mask);
    sigaction(SIGPIPE, &sa_ign, NULL);
}

static bool is_active_window_fullscreen(Display *dpy, Window root, Atom a_active, Atom a_state, Atom a_fs) {
    Atom type;
    int format;
    unsigned long nitems, after;
    unsigned char *data = NULL;
    if (XGetWindowProperty(dpy, root, a_active, 0, 1, False, XA_WINDOW,
                           &type, &format, &nitems, &after, &data) != Success || !data) {
        return false;
    }
    Window active = (nitems > 0) ? *(Window *)data : 0;
    XFree(data);
    if (!active || active == root) return false;

    data = NULL;
    bool fs = false;
    if (XGetWindowProperty(dpy, active, a_state, 0, 16, False, XA_ATOM,
                           &type, &format, &nitems, &after, &data) == Success && data) {
        Atom *atoms = (Atom *)data;
        for (unsigned long i = 0; i < nitems; i++) {
            if (atoms[i] == a_fs) { fs = true; break; }
        }
        XFree(data);
    }
    return fs;
}

static int run_linux_x11(Engine *e, const char *cfg_path, const char *trig_path, int gx, int gy, int gw, int gh) {
    install_linux_signals();

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "glimdesk-engine: cannot open X11 display\n");
        return 1;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    if (gw <= 0) gw = DisplayWidth(dpy, screen);
    if (gh <= 0) gh = DisplayHeight(dpy, screen);

    XSetWindowAttributes swa;
    memset(&swa, 0, sizeof(swa));
    swa.override_redirect = True;
    swa.background_pixel = ((unsigned long)e->cfg.bg_r << 16)
                         | ((unsigned long)e->cfg.bg_g << 8)
                         | (unsigned long)e->cfg.bg_b;
    swa.border_pixel = 0;

    Window win = XCreateWindow(
        dpy, root, gx, gy, (unsigned int)gw, (unsigned int)gh, 0,
        DefaultDepth(dpy, screen), InputOutput, DefaultVisual(dpy, screen),
        CWOverrideRedirect | CWBackPixel | CWBorderPixel, &swa
    );

    Atom a_wtype = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom a_desktop = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_below = XInternAtom(dpy, "_NET_WM_STATE_BELOW", False);
    Atom a_sticky = XInternAtom(dpy, "_NET_WM_STATE_STICKY", False);
    Atom a_skip_tb = XInternAtom(dpy, "_NET_WM_STATE_SKIP_TASKBAR", False);
    Atom a_skip_pg = XInternAtom(dpy, "_NET_WM_STATE_SKIP_PAGER", False);
    Atom a_wm_desk = XInternAtom(dpy, "_NET_WM_DESKTOP", False);
    Atom a_active = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom a_fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);

    XChangeProperty(dpy, win, a_wtype, XA_ATOM, 32, PropModeReplace, (unsigned char *)&a_desktop, 1);
    Atom states[4] = { a_below, a_sticky, a_skip_tb, a_skip_pg };
    XChangeProperty(dpy, win, a_state, XA_ATOM, 32, PropModeReplace, (unsigned char *)states, 4);
    unsigned long all_desk = 0xFFFFFFFFUL;
    XChangeProperty(dpy, win, a_wm_desk, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&all_desk, 1);

    /* 100% click-through via empty XShape input region */
    XShapeCombineRectangles(dpy, win, ShapeInput, 0, 0, NULL, 0, ShapeSet, 0);

    XMapWindow(dpy, win);
    XLowerWindow(dpy, win);
    XSync(dpy, False);

    GC gc = XCreateGC(dpy, win, 0, NULL);

    /* Try MIT-SHM for zero-copy frame blitting */
    bool use_shm = false;
    XShmSegmentInfo shminfo;
    memset(&shminfo, 0, sizeof(shminfo));
    XImage *ximg = NULL;

    if (XShmQueryExtension(dpy)) {
        ximg = XShmCreateImage(dpy, DefaultVisual(dpy, screen), (unsigned int)DefaultDepth(dpy, screen),
                               ZPixmap, NULL, &shminfo, (unsigned int)gw, (unsigned int)gh);
        if (ximg) {
            shminfo.shmid = shmget(IPC_PRIVATE, (size_t)ximg->bytes_per_line * (size_t)ximg->height, IPC_CREAT | 0600);
            if (shminfo.shmid >= 0) {
                shminfo.shmaddr = ximg->data = (char *)shmat(shminfo.shmid, NULL, 0);
                shminfo.readOnly = False;
                if (shminfo.shmaddr != (char *)-1 && XShmAttach(dpy, &shminfo)) {
                    XSync(dpy, False);
                    shmctl(shminfo.shmid, IPC_RMID, NULL);
                    use_shm = true;
                } else {
                    XDestroyImage(ximg);
                    ximg = NULL;
                }
            } else {
                XDestroyImage(ximg);
                ximg = NULL;
            }
        }
    }

    uint32_t *fallback_buf = NULL;
    if (!use_shm) {
        fallback_buf = (uint32_t *)malloc((size_t)gw * (size_t)gh * sizeof(uint32_t));
        ximg = XCreateImage(dpy, DefaultVisual(dpy, screen), (unsigned int)DefaultDepth(dpy, screen),
                            ZPixmap, 0, (char *)fallback_buf, (unsigned int)gw, (unsigned int)gh, 32, 0);
    }

    int *x_map = (int *)malloc((size_t)gw * sizeof(int));

    struct stat st_cfg;
    time_t last_mtime_sec = 0;
    long last_mtime_nsec = 0;
    if (cfg_path && stat(cfg_path, &st_cfg) == 0) {
        last_mtime_sec = st_cfg.st_mtim.tv_sec;
        last_mtime_nsec = st_cfg.st_mtim.tv_nsec;
    }

    double last_lower = 0.0, last_cfg_chk = 0.0, last_fs_chk = 0.0;
    bool paused_fs = false;
    int last_rx = -99999, last_ry = -99999;
    bool prev_lmb = false, prev_rmb = false;

    while (g_running) {
        double t0 = now_ms();

        /* Periodic config & trigger reload (~150ms + instant SIGUSR1) */
        if (g_reload || t0 - last_cfg_chk >= 150.0) {
            last_cfg_chk = t0;
            bool force_rel = (g_reload != 0);
            g_reload = 0;
            if (cfg_path && stat(cfg_path, &st_cfg) == 0) {
                bool changed = (st_cfg.st_mtim.tv_sec != last_mtime_sec) ||
                               (st_cfg.st_mtim.tv_nsec != last_mtime_nsec);
                if (force_rel || changed) {
                    last_mtime_sec = st_cfg.st_mtim.tv_sec;
                    last_mtime_nsec = st_cfg.st_mtim.tv_nsec;
                    Config nc;
                    set_default_config(&nc);
                    if (load_config_file(cfg_path, &nc)) {
                        apply_config_to_engine(e, &nc, t0);
                    }
                }
            }
            check_trigger_file(e, trig_path, t0);
        }

        /* Keep strictly below all windows */
        if (t0 - last_lower >= 1000.0) {
            last_lower = t0;
            XLowerWindow(dpy, win);
        }

        /* Optional fullscreen occlusion pause */
        if (e->cfg.pause_when_fullscreen && t0 - last_fs_chk >= 500.0) {
            last_fs_chk = t0;
            paused_fs = is_active_window_fullscreen(dpy, root, a_active, a_state, a_fs);
        } else if (!e->cfg.pause_when_fullscreen) {
            paused_fs = false;
        }

        if (paused_fs) {
            sleep_ms(200.0);
            e->last_t = now_ms();
            continue;
        }

        /* Poll global X11 cursor directly (zero IPC!) */
        Window r_ret, c_ret;
        int rx = 0, ry = 0, wx = 0, wy = 0;
        unsigned int mask = 0;
        if (XQueryPointer(dpy, root, &r_ret, &c_ret, &rx, &ry, &wx, &wy, &mask)) {
            bool lmb = (mask & Button1Mask) != 0;
            bool rmb = (mask & Button3Mask) != 0;
            int click_btn = 0;
            if (lmb && !prev_lmb) click_btn = 1;
            else if (rmb && !prev_rmb) click_btn = 3;
            prev_lmb = lmb;
            prev_rmb = rmb;
            if (rx != last_rx || ry != last_ry || click_btn) {
                last_rx = rx; last_ry = ry;
                float nx = (float)(rx - gx) / (float)gw;
                float ny = (float)(ry - gy) / (float)gh;
                engine_set_cursor(e, nx, ny, click_btn, t0);
            }
        }

        /* Render eye + blit directly to XShm buffer */
        render_eye_frame(e, t0);
        blit_to_screen(e, (uint32_t *)ximg->data, gw, gh, x_map);

        if (use_shm) {
            XShmPutImage(dpy, win, gc, ximg, 0, 0, 0, 0, (unsigned int)gw, (unsigned int)gh, False);
        } else {
            XPutImage(dpy, win, gc, ximg, 0, 0, 0, 0, (unsigned int)gw, (unsigned int)gh);
        }
        XFlush(dpy);

        double frame_budget = 1000.0 / (double)(e->cfg.fps > 10 ? e->cfg.fps : 30);
        double elapsed = now_ms() - t0;
        if (elapsed < frame_budget) sleep_ms(frame_budget - elapsed);
    }

    free(x_map);
    if (use_shm) {
        XShmDetach(dpy, &shminfo);
        XDestroyImage(ximg);
        shmdt(shminfo.shmaddr);
    } else if (ximg) {
        XDestroyImage(ximg);
    }
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}

#else
/* ==================== WINDOWS WORKERW BACKEND ==================== */

static volatile bool g_running = true;

static void enable_win_dpi_awareness(void) {
    typedef BOOL (WINAPI *SetDpiCtxFn)(void *);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        SetDpiCtxFn fn = (SetDpiCtxFn)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (fn && fn((void *)(intptr_t)-4)) return; /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */
    }
    SetProcessDPIAware();
}

#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif

typedef struct {
    HWND parent;
    HWND progman;
    HWND z_after;
    HWND child_worker;
    bool is_raised_24h2;
    bool use_child_workerw;
} WinWallpaperTarget;

static BOOL CALLBACK find_workerw_cb(HWND top, LPARAM lparam) {
    HWND shell = FindWindowExW(top, NULL, L"SHELLDLL_DefView", NULL);
    if (shell) {
        HWND worker = FindWindowExW(NULL, top, L"WorkerW", NULL);
        if (worker) {
            *(HWND *)lparam = worker;
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL CALLBACK last_child_cb(HWND hwnd, LPARAM lp) {
    *(HWND *)lp = hwnd;
    return TRUE;
}

static HWND get_last_child_window(HWND parent) {
    HWND last = NULL;
    EnumChildWindows(parent, last_child_cb, (LPARAM)&last);
    return last;
}

static WinWallpaperTarget get_win_wallpaper_target(void) {
    WinWallpaperTarget t = { NULL, NULL, HWND_TOP, NULL, false, false };
    HWND progman = FindWindowW(L"Progman", NULL);
    if (!progman) return t;
    t.progman = progman;

    LONG_PTR progman_ex = GetWindowLongPtrW(progman, GWL_EXSTYLE);
    bool is_raised = (progman_ex & WS_EX_NOREDIRECTIONBITMAP) != 0;

    DWORD_PTR res = 0;
    SendMessageTimeoutW(progman, 0x052C, 0xD, 0x1, SMTO_NORMAL, 1000, &res);
    Sleep(100);

    if (is_raised) {
        /* Windows 11 24H2/25H2 (Raised Desktop with WS_EX_NOREDIRECTIONBITMAP on Progman).
         * Prefer parenting INSIDE Progman's child WorkerW (Test #8: 4/4 visible, leaves
         * Progman's [0] SHELLDLL_DefView / [1] WorkerW hierarchy 100% native so clicking
         * desktop icons NEVER causes sibling clipping or disappearing icons!). */
        HWND shell_in_progman = FindWindowExW(progman, NULL, L"SHELLDLL_DefView", NULL);
        HWND worker_in_progman = FindWindowExW(progman, NULL, L"WorkerW", NULL);
        if (shell_in_progman && worker_in_progman && IsWindowVisible(worker_in_progman)) {
            t.parent = worker_in_progman;
            t.z_after = shell_in_progman;
            t.child_worker = worker_in_progman;
            t.is_raised_24h2 = true;
            t.use_child_workerw = true;
            return t;
        }
        if (shell_in_progman) {
            t.parent = progman;
            t.z_after = shell_in_progman;
            t.child_worker = worker_in_progman;
            t.is_raised_24h2 = true;
            t.use_child_workerw = false;
            return t;
        }
    }

    /* Windows 10 & Windows 11 (pre-24H2) — top-level WorkerW sibling behind SHELLDLL_DefView */
    HWND workerw = NULL;
    EnumWindows(find_workerw_cb, (LPARAM)&workerw);
    if (workerw) {
        t.parent = workerw;
        t.z_after = HWND_TOP;
        t.is_raised_24h2 = false;
        return t;
    }

    /* Fallback: check if SHELLDLL_DefView is directly under Progman */
    HWND shell_in_progman = FindWindowExW(progman, NULL, L"SHELLDLL_DefView", NULL);
    HWND worker_in_progman = FindWindowExW(progman, NULL, L"WorkerW", NULL);
    if (shell_in_progman && worker_in_progman && IsWindowVisible(worker_in_progman)) {
        t.parent = worker_in_progman;
        t.z_after = shell_in_progman;
        t.child_worker = worker_in_progman;
        t.is_raised_24h2 = true;
        t.use_child_workerw = true;
        return t;
    }
    if (shell_in_progman) {
        t.parent = progman;
        t.z_after = shell_in_progman;
        t.child_worker = worker_in_progman;
        t.is_raised_24h2 = true;
        return t;
    }

    t.parent = progman;
    t.z_after = HWND_BOTTOM;
    return t;
}

static bool is_win_foreground_fullscreen(int gx, int gy, int gw, int gh) {
    HWND fg = GetForegroundWindow();
    if (!fg || fg == GetDesktopWindow() || fg == GetShellWindow()) return false;
    LONG_PTR style = GetWindowLongPtrW(fg, GWL_STYLE);
    if ((style & WS_CAPTION) == WS_CAPTION) return false;
    wchar_t cls[64] = {0};
    GetClassNameW(fg, cls, 64);
    if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0 || wcscmp(cls, L"Shell_TrayWnd") == 0)
        return false;
    RECT rc;
    if (!GetWindowRect(fg, &rc)) return false;
    return (rc.left <= gx && rc.top <= gy && rc.right >= gx + gw && rc.bottom >= gy + gh);
}

static HDC g_win_memdc = NULL;
static int g_win_w = 0, g_win_h = 0;
static HANDLE g_win_stop_ev = NULL;
static HANDLE g_win_reload_ev = NULL;

static void win_ensure_ipc_events(void) {
    if (g_win_stop_ev && g_win_reload_ev) return;
    wchar_t stop_name[64], reload_name[64];
    DWORD my_pid = GetCurrentProcessId();
    swprintf(stop_name, 64, L"Local\\GlimDeskStop_%lu", (unsigned long)my_pid);
    swprintf(reload_name, 64, L"Local\\GlimDeskReload_%lu", (unsigned long)my_pid);
    if (!g_win_stop_ev) {
        g_win_stop_ev = CreateEventW(NULL, TRUE, FALSE, stop_name);
        if (g_win_stop_ev) ResetEvent(g_win_stop_ev);
    }
    if (!g_win_reload_ev) {
        g_win_reload_ev = CreateEventW(NULL, FALSE, FALSE, reload_name);
    }
}

static void win_log_diag(const char *msg) {
    wchar_t base[MAX_PATH] = {0};
    if (GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH) == 0) return;
    wchar_t path[MAX_PATH + 64];
    swprintf(path, MAX_PATH + 64, L"%ls\\glimdesk\\glimdesk.log", base);
    FILE *f = _wfsopen(path, L"ab", _SH_DENYNO);
    if (f) { fprintf(f, "%s\n", msg); fclose(f); }
}

/* 100-nanosecond resolution Windows file write timestamp (never misses multiple edits per second!) */
static uint64_t win_file_mtime64(const char *utf8_path) {
    if (!utf8_path || !utf8_path[0]) return 0;
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8_path, -1, NULL, 0);
    if (len <= 0) return 0;
    wchar_t *wp = (wchar_t *)malloc((size_t)len * sizeof(wchar_t));
    if (!wp) return 0;
    MultiByteToWideChar(CP_UTF8, 0, utf8_path, -1, wp, len);
    WIN32_FILE_ATTRIBUTE_DATA fad;
    uint64_t stamp = 0;
    if (GetFileAttributesExW(wp, GetFileExInfoStandard, &fad)) {
        stamp = ((uint64_t)fad.ftLastWriteTime.dwHighDateTime << 32) | (uint64_t)fad.ftLastWriteTime.dwLowDateTime;
    }
    free(wp);
    return stamp;
}

static LRESULT CALLBACK wp_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_SETFOCUS) return 0;
    if (msg == WM_WINDOWPOSCHANGING) {
        WINDOWPOS *wpos = (WINDOWPOS *)lp;
        if (wpos) wpos->flags |= SWP_NOACTIVATE;
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC phdc = BeginPaint(hwnd, &ps);
        if (g_win_memdc && g_win_w > 0 && g_win_h > 0) {
            BitBlt(phdc, 0, 0, g_win_w, g_win_h, g_win_memdc, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_DESTROY || msg == WM_CLOSE) {
        g_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* Minimal C COM vtables for DirectComposition (Windows 8+ / 10 / 11 24H2 & 25H2) */
static const GUID VE_IID_IDXGIDevice      = {0x54ec77fa,0x1377,0x44e6,{0x8c,0x32,0x88,0xfd,0x5f,0x44,0xc8,0x4c}};
static const GUID VE_IID_IDXGIFactory2    = {0x50c83a1c,0xe072,0x4c48,{0x87,0xb0,0x36,0x30,0xfa,0x36,0xa6,0xd0}};
static const GUID VE_IID_ID3D11Texture2D  = {0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
static const GUID VE_IID_IDCompositionDev = {0xc37ea93a,0xe7aa,0x450d,{0xb1,0x6f,0x97,0x46,0xcb,0x04,0x07,0xf3}};

typedef struct VeDCompVisual VeDCompVisual;
typedef struct VeDCompTarget VeDCompTarget;
typedef struct VeDCompDevice VeDCompDevice;

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(VeDCompVisual *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(VeDCompVisual *);
    ULONG   (STDMETHODCALLTYPE *Release)(VeDCompVisual *);
    void *_pad[12];
    HRESULT (STDMETHODCALLTYPE *SetContent)(VeDCompVisual *, IUnknown *);
} VeDCompVisualVtbl;
struct VeDCompVisual { VeDCompVisualVtbl *lpVtbl; };

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(VeDCompTarget *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(VeDCompTarget *);
    ULONG   (STDMETHODCALLTYPE *Release)(VeDCompTarget *);
    HRESULT (STDMETHODCALLTYPE *SetRoot)(VeDCompTarget *, VeDCompVisual *);
} VeDCompTargetVtbl;
struct VeDCompTarget { VeDCompTargetVtbl *lpVtbl; };

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(VeDCompDevice *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(VeDCompDevice *);
    ULONG   (STDMETHODCALLTYPE *Release)(VeDCompDevice *);
    HRESULT (STDMETHODCALLTYPE *Commit)(VeDCompDevice *);
    HRESULT (STDMETHODCALLTYPE *WaitForCommitCompletion)(VeDCompDevice *);
    void *_getFrameStats;
    HRESULT (STDMETHODCALLTYPE *CreateTargetForHwnd)(VeDCompDevice *, HWND, BOOL, VeDCompTarget **);
    HRESULT (STDMETHODCALLTYPE *CreateVisual)(VeDCompDevice *, VeDCompVisual **);
} VeDCompDeviceVtbl;
struct VeDCompDevice { VeDCompDeviceVtbl *lpVtbl; };

typedef HRESULT (WINAPI *VeDCompCreateDevFn)(IDXGIDevice *, REFIID, void **);

typedef struct {
    ID3D11Device *dev;
    ID3D11DeviceContext *ctx;
    IDXGISwapChain1 *sc1;
    ID3D11Texture2D *upload_tex;
    VeDCompDevice *dcomp;
    VeDCompTarget *dctarget;
    VeDCompVisual *dcvis;
    HMODULE hdcomp;
    bool using_dcomp;
    bool ok;
} WinD3DState;

static void win_d3d_release(WinD3DState *d) {
    if (d->dcvis) { d->dcvis->lpVtbl->Release(d->dcvis); d->dcvis = NULL; }
    if (d->dctarget) { d->dctarget->lpVtbl->Release(d->dctarget); d->dctarget = NULL; }
    if (d->dcomp) { d->dcomp->lpVtbl->Release(d->dcomp); d->dcomp = NULL; }
    if (d->hdcomp) { FreeLibrary(d->hdcomp); d->hdcomp = NULL; }
    if (d->upload_tex) { ID3D11Texture2D_Release(d->upload_tex); d->upload_tex = NULL; }
    if (d->sc1) { IDXGISwapChain1_Release(d->sc1); d->sc1 = NULL; }
    if (d->ctx) { ID3D11DeviceContext_Release(d->ctx); d->ctx = NULL; }
    if (d->dev) { ID3D11Device_Release(d->dev); d->dev = NULL; }
    d->ok = false;
    d->using_dcomp = false;
}

static bool win_d3d_try_dcomp(WinD3DState *d, IDXGIDevice *dxgi_dev, IDXGIFactory2 *fac2, HWND hwnd, int w, int h) {
    DXGI_SWAP_CHAIN_DESC1 sd;
    memset(&sd, 0, sizeof(sd));
    sd.Width = (UINT)w;
    sd.Height = (UINT)h;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.Scaling = DXGI_SCALING_STRETCH;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    HRESULT hr = IDXGIFactory2_CreateSwapChainForComposition(fac2, (IUnknown *)d->dev, &sd, NULL, &d->sc1);
    if (FAILED(hr) || !d->sc1) { d->sc1 = NULL; return false; }

    d->hdcomp = LoadLibraryA("dcomp.dll");
    VeDCompCreateDevFn create_fn = d->hdcomp ? (VeDCompCreateDevFn)GetProcAddress(d->hdcomp, "DCompositionCreateDevice") : NULL;
    if (create_fn &&
        SUCCEEDED(create_fn(dxgi_dev, &VE_IID_IDCompositionDev, (void **)&d->dcomp)) && d->dcomp &&
        SUCCEEDED(d->dcomp->lpVtbl->CreateTargetForHwnd(d->dcomp, hwnd, FALSE, &d->dctarget)) && d->dctarget &&
        SUCCEEDED(d->dcomp->lpVtbl->CreateVisual(d->dcomp, &d->dcvis)) && d->dcvis) {
        d->dcvis->lpVtbl->SetContent(d->dcvis, (IUnknown *)d->sc1);
        d->dctarget->lpVtbl->SetRoot(d->dctarget, d->dcvis);
        if (SUCCEEDED(d->dcomp->lpVtbl->Commit(d->dcomp))) {
            d->using_dcomp = true;
            return true;
        }
    }
    if (d->dcvis) { d->dcvis->lpVtbl->Release(d->dcvis); d->dcvis = NULL; }
    if (d->dctarget) { d->dctarget->lpVtbl->Release(d->dctarget); d->dctarget = NULL; }
    if (d->dcomp) { d->dcomp->lpVtbl->Release(d->dcomp); d->dcomp = NULL; }
    if (d->hdcomp) { FreeLibrary(d->hdcomp); d->hdcomp = NULL; }
    IDXGISwapChain1_Release(d->sc1);
    d->sc1 = NULL;
    return false;
}

static bool win_d3d_try_flip_hwnd(WinD3DState *d, IDXGIFactory2 *fac2, HWND hwnd, int w, int h) {
    DXGI_SWAP_CHAIN_DESC1 sd;
    memset(&sd, 0, sizeof(sd));
    sd.Width = (UINT)w;
    sd.Height = (UINT)h;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    HRESULT hr = IDXGIFactory2_CreateSwapChainForHwnd(fac2, (IUnknown *)d->dev, hwnd, &sd, NULL, NULL, &d->sc1);
    if (FAILED(hr) || !d->sc1) { d->sc1 = NULL; return false; }
    return true;
}

static bool win_d3d_init(WinD3DState *d, HWND hwnd, int w, int h, bool prefer_dcomp) {
    memset(d, 0, sizeof(*d));
    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   NULL, 0, D3D11_SDK_VERSION, &d->dev, &fl, &d->ctx);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                               NULL, 0, D3D11_SDK_VERSION, &d->dev, &fl, &d->ctx);
    }
    if (FAILED(hr) || !d->dev || !d->ctx) return false;

    IDXGIDevice *dxgi_dev = NULL;
    IDXGIAdapter *adapter = NULL;
    IDXGIFactory2 *fac2 = NULL;
    ID3D11Device_QueryInterface(d->dev, &VE_IID_IDXGIDevice, (void **)&dxgi_dev);
    if (dxgi_dev) IDXGIDevice_GetAdapter(dxgi_dev, &adapter);
    if (adapter) IDXGIAdapter_GetParent(adapter, &VE_IID_IDXGIFactory2, (void **)&fac2);

    if (fac2 && dxgi_dev) {
        if (prefer_dcomp) {
            /* Primary on Win11 24H2/25H2 ChildWorkerW (Test #8 — verified 4/4):
             * DirectComposition (topmost=FALSE) inside Explorer's own disabled WorkerW child!
             * Keeps SHELLDLL_DefView completely untouched so desktop icons never vanish on click! */
            if (!win_d3d_try_dcomp(d, dxgi_dev, fac2, hwnd, w, h)) {
                win_d3d_try_flip_hwnd(d, fac2, hwnd, w, h);
            }
        } else {
            if (!win_d3d_try_flip_hwnd(d, fac2, hwnd, w, h)) {
                win_d3d_try_dcomp(d, dxgi_dev, fac2, hwnd, w, h);
            }
        }
    }

    if (fac2) IDXGIFactory2_Release(fac2);
    if (adapter) IDXGIAdapter_Release(adapter);
    if (dxgi_dev) IDXGIDevice_Release(dxgi_dev);

    if (!d->sc1) {
        win_d3d_release(d);
        return false;
    }

    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof(td));
    td.Width = (UINT)w;
    td.Height = (UINT)h;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(ID3D11Device_CreateTexture2D(d->dev, &td, NULL, &d->upload_tex)) || !d->upload_tex) {
        win_d3d_release(d);
        return false;
    }

    d->ok = true;
    return true;
}

static HRESULT win_d3d_present(WinD3DState *d, const uint32_t *fb, int w) {
    if (!d->ok) return E_FAIL;
    ID3D11DeviceContext_UpdateSubresource(d->ctx, (ID3D11Resource *)d->upload_tex, 0, NULL, fb, (UINT)(w * 4), 0);
    ID3D11Texture2D *bb = NULL;
    if (SUCCEEDED(IDXGISwapChain1_GetBuffer(d->sc1, 0, &VE_IID_ID3D11Texture2D, (void **)&bb)) && bb) {
        ID3D11DeviceContext_CopyResource(d->ctx, (ID3D11Resource *)bb, (ID3D11Resource *)d->upload_tex);
        ID3D11Texture2D_Release(bb);
    }
    return IDXGISwapChain1_Present(d->sc1, 1, 0);
}

static int run_windows_workerw(Engine *e, const char *cfg_path, const char *trig_path, int gx, int gy, int gw, int gh) {
    enable_win_dpi_awareness();
    if (gw <= 0) gw = GetSystemMetrics(SM_CXSCREEN);
    if (gh <= 0) gh = GetSystemMetrics(SM_CYSCREEN);

    WinWallpaperTarget target = get_win_wallpaper_target();
    if (!target.parent) {
        win_log_diag("ERROR: Progman/WorkerW parent not found");
        return 1;
    }

    POINT origin = { gx, gy };
    ScreenToClient(target.parent, &origin);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = wp_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"GlimDeskWallpaperEngine";
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);

    /* Create top-level WS_POPUP with click-through/no-activate flags first.
     * On Win11 24H2/25H2 ChildWorkerW (Test #8), pass WS_EX_NOREDIRECTIONBITMAP at creation
     * time (required by DComp) and bind DirectComposition (topmost=FALSE) before attaching
     * inside ChildWorkerW so SHELLDLL_DefView desktop icons are NEVER touched or occluded! */
    DWORD init_ex = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT;
    if (target.is_raised_24h2 && target.use_child_workerw) {
        init_ex |= WS_EX_NOREDIRECTIONBITMAP;
    }
    HWND hwnd = CreateWindowExW(
        init_ex,
        wc.lpszClassName, L"GlimDesk Wallpaper",
        WS_POPUP | WS_VISIBLE | WS_DISABLED | WS_CLIPSIBLINGS,
        gx, gy, gw, gh, NULL, NULL, wc.hInstance, NULL
    );
    if (!hwnd) {
        win_log_diag("ERROR: CreateWindowExW failed");
        return 1;
    }

    SetWindowPos(hwnd, HWND_BOTTOM, gx, gy, gw, gh, SWP_NOACTIVATE | SWP_SHOWWINDOW);

    WinD3DState d3d;
    memset(&d3d, 0, sizeof(d3d));
    bool use_d3d = false;
    if (target.is_raised_24h2) {
        use_d3d = win_d3d_init(&d3d, hwnd, gw, gh, target.use_child_workerw);
        /* If DComp failed on a NOREDIR window, recreate without NOREDIR for FLIP_DISCARD fallback */
        if (!use_d3d && target.use_child_workerw) {
            DestroyWindow(hwnd);
            target.use_child_workerw = false;
            target.parent = target.progman;
            origin.x = gx; origin.y = gy;
            ScreenToClient(target.parent, &origin);
            hwnd = CreateWindowExW(
                WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                wc.lpszClassName, L"GlimDesk Wallpaper",
                WS_POPUP | WS_VISIBLE | WS_DISABLED | WS_CLIPSIBLINGS,
                gx, gy, gw, gh, NULL, NULL, wc.hInstance, NULL
            );
            if (!hwnd) return 1;
            use_d3d = win_d3d_init(&d3d, hwnd, gw, gh, false);
        }
    }

    /* Switch to WS_CHILD | WS_DISABLED (matches Explorer's own WorkerW) BEFORE SetParent */
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
    style |= WS_CHILD | WS_VISIBLE | WS_DISABLED | WS_CLIPSIBLINGS;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);

    if (target.is_raised_24h2 && !d3d.using_dcomp) {
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    }

    HWND prev_parent = SetParent(hwnd, target.parent);

    if (target.is_raised_24h2 && target.use_child_workerw) {
        /* Inside ChildWorkerW: sits strictly behind SHELLDLL_DefView without touching DefView! */
        SetWindowPos(hwnd, HWND_TOP, origin.x, origin.y, gw, gh,
                     SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        if (target.progman && target.child_worker && get_last_child_window(target.progman) != target.child_worker) {
            SetWindowPos(target.child_worker, HWND_BOTTOM, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    } else if (target.is_raised_24h2) {
        /* Fallback direct child of Progman strictly below SHELLDLL_DefView */
        SetWindowPos(hwnd, target.z_after, origin.x, origin.y, gw, gh,
                     SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        if (target.child_worker && get_last_child_window(target.parent) != target.child_worker) {
            SetWindowPos(target.child_worker, HWND_BOTTOM, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    } else {
        SetWindowPos(hwnd, HWND_BOTTOM, origin.x, origin.y, gw, gh,
                     SWP_NOACTIVATE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }

    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    UpdateWindow(hwnd);
    if (d3d.using_dcomp && d3d.dcomp) {
        d3d.dcomp->lpVtbl->Commit(d3d.dcomp);
    }

    win_ensure_ipc_events();
    HANDLE hStopEv = g_win_stop_ev;
    HANDLE hReloadEv = g_win_reload_ev;

    HDC hdc = NULL, memdc = NULL;
    HBITMAP hbmp = NULL;
    HGDIOBJ old_bmp = NULL;
    uint32_t *fb = NULL;
    bool fb_heap = false;

    if (use_d3d) {
        fb = (uint32_t *)malloc((size_t)gw * (size_t)gh * sizeof(uint32_t));
        fb_heap = true;
    } else {
        hdc = GetDC(hwnd);
        memdc = CreateCompatibleDC(hdc);
        BITMAPINFO bmi;
        memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = gw;
        bmi.bmiHeader.biHeight = -gh; /* top-down */
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void *dib_bits = NULL;
        hbmp = CreateDIBSection(memdc, &bmi, DIB_RGB_COLORS, &dib_bits, NULL, 0);
        old_bmp = hbmp ? SelectObject(memdc, hbmp) : NULL;
        fb = (uint32_t *)dib_bits;
        g_win_memdc = memdc;
        g_win_w = gw;
        g_win_h = gh;
    }

    if (!fb) {
        win_log_diag("ERROR: Framebuffer allocation failed");
        win_d3d_release(&d3d);
        if (memdc) DeleteDC(memdc);
        if (hdc) ReleaseDC(hwnd, hdc);
        DestroyWindow(hwnd);
        return 1;
    }

    {
        char diag[512];
        snprintf(diag, sizeof(diag),
            "ATTACH4: mode=%s renderer=%s parent=%p cur_parent=%p defview=%p child_worker=%p hwnd=%p prev=%p vis=%d size=%dx%d cat=%d style=%d eye=%d",
            target.use_child_workerw ? "24H2-ChildWorkerW" : (target.is_raised_24h2 ? "24H2-Progman" : "Legacy-WorkerW"),
            use_d3d ? (d3d.using_dcomp ? "D3D11+DComp-FLIP" : "D3D11-FLIP_DISCARD") : "GDI-BitBlt",
            (void *)target.parent, (void *)GetParent(hwnd), (void *)target.z_after,
            (void *)target.child_worker, (void *)hwnd, (void *)prev_parent,
            IsWindowVisible(hwnd) ? 1 : 0, gw, gh,
            e->cfg.cat_mode ? 1 : 0, e->cfg.cat_style, e->cfg.variant);
        win_log_diag(diag);
    }

    int *x_map = (int *)malloc((size_t)gw * sizeof(int));
    uint64_t last_mtime = win_file_mtime64(cfg_path);

    double last_cfg_chk = 0.0, last_fs_chk = 0.0, last_z_chk = 0.0;
    bool paused_fs = false;
    POINT last_pt = {-99999, -99999};
    bool prev_lmb = false, prev_rmb = false;
    int rendered_frames = 0;

    MSG msg;
    while (g_running) {
        if (hStopEv && WaitForSingleObject(hStopEv, 0) == WAIT_OBJECT_0) {
            g_running = false;
            break;
        }
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_running = false;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        double t0 = now_ms();
        bool force_reload = (hReloadEv && WaitForSingleObject(hReloadEv, 0) == WAIT_OBJECT_0);
        if (force_reload || t0 - last_cfg_chk >= 150.0) {
            last_cfg_chk = t0;
            uint64_t cur_mtime = win_file_mtime64(cfg_path);
            if (force_reload || (cur_mtime != 0 && cur_mtime != last_mtime)) {
                Config nc;
                set_default_config(&nc);
                bool loaded = false;
                for (int tries = 0; tries < 6 && !loaded; tries++) {
                    loaded = load_config_file(cfg_path, &nc);
                    if (!loaded) Sleep(3);
                }
                if (loaded) {
                    last_mtime = win_file_mtime64(cfg_path);
                    apply_config_to_engine(e, &nc, t0);
                }
            }
            check_trigger_file(e, trig_path, t0);
        }

        if (target.is_raised_24h2 && t0 - last_z_chk >= 1500.0) {
            last_z_chk = t0;
            if (!IsWindow(target.parent) || GetParent(hwnd) != target.parent) {
                /* Explorer restarted or recreated WorkerW: seamlessly re-attach */
                WinWallpaperTarget nt = get_win_wallpaper_target();
                if (nt.parent) {
                    target = nt;
                    origin.x = gx; origin.y = gy;
                    ScreenToClient(target.parent, &origin);
                    SetParent(hwnd, target.parent);
                    SetWindowPos(hwnd, target.use_child_workerw ? HWND_TOP : target.z_after,
                                 origin.x, origin.y, gw, gh, SWP_NOACTIVATE | SWP_SHOWWINDOW);
                }
            } else if (target.use_child_workerw && target.progman) {
                /* Keep ChildWorkerW strictly below SHELLDLL_DefView without touching DefView */
                if (target.z_after && GetWindow(target.progman, GW_CHILD) != target.z_after) {
                    SetWindowPos(target.child_worker, HWND_BOTTOM, 0, 0, 0, 0,
                                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                }
            } else if (target.progman) {
                HWND cur_worker = FindWindowExW(target.progman, NULL, L"WorkerW", NULL);
                if (cur_worker && get_last_child_window(target.progman) != cur_worker) {
                    SetWindowPos(hwnd, target.z_after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                    SetWindowPos(cur_worker, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                }
            }
        }

        if (e->cfg.pause_when_fullscreen && t0 - last_fs_chk >= 500.0) {
            last_fs_chk = t0;
            paused_fs = is_win_foreground_fullscreen(gx, gy, gw, gh);
        } else if (!e->cfg.pause_when_fullscreen) {
            paused_fs = false;
        }
        if (paused_fs) {
            sleep_ms(200.0);
            e->last_t = now_ms();
            continue;
        }

        POINT pt;
        if (GetCursorPos(&pt)) {
            bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
            bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
            int click_btn = 0;
            if (lmb && !prev_lmb) click_btn = 1;
            else if (rmb && !prev_rmb) click_btn = 3;
            prev_lmb = lmb; prev_rmb = rmb;
            if (pt.x != last_pt.x || pt.y != last_pt.y || click_btn) {
                last_pt = pt;
                engine_set_cursor(e, (float)(pt.x - gx)/(float)gw, (float)(pt.y - gy)/(float)gh, click_btn, t0);
            }
        }

        render_eye_frame(e, t0);
        blit_to_screen(e, fb, gw, gh, x_map);
        if (use_d3d) {
            HRESULT hr_p = win_d3d_present(&d3d, fb, gw);
            if (hr_p == DXGI_ERROR_DEVICE_REMOVED || hr_p == DXGI_ERROR_DEVICE_RESET) {
                win_d3d_release(&d3d);
                use_d3d = win_d3d_init(&d3d, hwnd, gw, gh, target.use_child_workerw);
                if (use_d3d && d3d.using_dcomp && d3d.dcomp) d3d.dcomp->lpVtbl->Commit(d3d.dcomp);
            }
        } else {
            BitBlt(hdc, 0, 0, gw, gh, memdc, 0, 0, SRCCOPY);
        }

        rendered_frames++;
        if (rendered_frames == 15) {
            RECT wr = {0};
            GetWindowRect(hwnd, &wr);
            uint32_t cpx = fb[(size_t)(gh / 2) * (size_t)gw + (size_t)(gw / 2)];
            char alive[256];
            snprintf(alive, sizeof(alive),
                "ALIVE3: frames=%d vis=%d rect=(%ld,%ld,%ld,%ld) center_rgb=%06x parent=%p last_child=%p",
                rendered_frames, IsWindowVisible(hwnd) ? 1 : 0,
                (long)wr.left, (long)wr.top, (long)wr.right, (long)wr.bottom,
                (unsigned int)(cpx & 0xFFFFFFu),
                (void *)GetParent(hwnd), (void *)get_last_child_window(target.parent));
            win_log_diag(alive);
        }

        double budget = 1000.0 / (double)(e->cfg.fps > 10 ? e->cfg.fps : 30);
        double el = now_ms() - t0;
        if (el < budget) sleep_ms(budget - el);
    }

    g_win_memdc = NULL;
    if (g_win_stop_ev) { CloseHandle(g_win_stop_ev); g_win_stop_ev = NULL; }
    if (g_win_reload_ev) { CloseHandle(g_win_reload_ev); g_win_reload_ev = NULL; }
    win_d3d_release(&d3d);
    if (fb_heap) free(fb);
    if (old_bmp) SelectObject(memdc, old_bmp);
    if (hbmp) DeleteObject(hbmp);
    if (memdc) DeleteDC(memdc);
    if (hdc) ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    free(x_map);
    InvalidateRect(NULL, NULL, TRUE);
    return 0;
}
#endif

#include "glimdesk_studio.h"

int main(int argc, char **argv) {
    const char *cfg_path = NULL;
    const char *trig_path = NULL;
    const char *dump_path = NULL;
    const char *qa_prefix = NULL;
    int gx = 0, gy = 0, gw = 0, gh = 0;
    bool benchmark = false;
    bool run_wallpaper = false;
    bool force_studio = false;
    bool do_stop = false;
    bool do_status = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            cfg_path = argv[++i];
            run_wallpaper = true;
        } else if (strcmp(argv[i], "--trigger-file") == 0 && i + 1 < argc) {
            trig_path = argv[++i];
            run_wallpaper = true;
        } else if (strcmp(argv[i], "--geom") == 0 && i + 1 < argc) {
            sscanf(argv[++i], "%d,%d,%d,%d", &gx, &gy, &gw, &gh);
            run_wallpaper = true;
        } else if (strcmp(argv[i], "--wallpaper") == 0 || strcmp(argv[i], "start") == 0) {
            run_wallpaper = true;
        } else if (strcmp(argv[i], "--studio") == 0 || strcmp(argv[i], "gui") == 0 || strcmp(argv[i], "studio") == 0) {
            force_studio = true;
        } else if (strcmp(argv[i], "--stop") == 0 || strcmp(argv[i], "stop") == 0) {
            do_stop = true;
        } else if (strcmp(argv[i], "--status") == 0 || strcmp(argv[i], "status") == 0) {
            do_status = true;
        } else if (strcmp(argv[i], "--benchmark") == 0) {
            benchmark = true;
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 1 < argc) {
            dump_path = argv[++i];
        } else if (strcmp(argv[i], "--qa-shots") == 0 && i + 1 < argc) {
            qa_prefix = argv[++i];
        }
    }

    if (qa_prefix) {
        return run_studio_screenshot_qa(qa_prefix);
    }

    if (do_stop) {
        studio_stop_wallpaper();
        return 0;
    }

    if (do_status) {
        char st[256];
        studio_format_status_json(st, sizeof(st));
        printf("%s\n", st);
        return 0;
    }

    /* Default (double-click / no args): open GlimDesk Studio GUI */
    if (!run_wallpaper && !benchmark && !dump_path) {
        (void)force_studio;
        audio_vibe_start();
        int rc = run_studio_gui_native();
        audio_vibe_stop();
        return rc;
    }

    char default_cfg[1024], default_trig[1024];
    if (!cfg_path) {
        size_t tmp_len = 0;
        char *init_cfg = studio_ensure_config_text(&tmp_len);
        free(init_cfg);
        studio_get_config_path(default_cfg, sizeof(default_cfg));
        cfg_path = default_cfg;
    }
    if (!trig_path) {
        studio_get_trigger_path(default_trig, sizeof(default_trig));
        trig_path = default_trig;
    }

    Engine *e = (Engine *)malloc(sizeof(Engine));
    if (!e) return 1;
    engine_init(e);

    if (cfg_path) {
        engine_set_cfg_dir_from_path(e, cfg_path);
        Config nc;
        set_default_config(&nc);
        load_config_file(cfg_path, &nc);
        apply_config_to_engine(e, &nc, now_ms());
    }

    if (dump_path) {
        int bw = gw > 0 ? gw : 1920, bh = gh > 0 ? gh : 1080;
        uint32_t *fb = (uint32_t *)malloc((size_t)bw * (size_t)bh * sizeof(uint32_t));
        int *x_map = (int *)malloc((size_t)bw * sizeof(int));
        render_eye_frame(e, now_ms());
        blit_to_screen(e, fb, bw, bh, x_map);
        FILE *f = ve_fopen(dump_path, "wb");
        if (f) {
            fprintf(f, "P6\n%d %d\n255\n", bw, bh);
            for (int i = 0; i < bw * bh; i++) {
                uint32_t px = fb[i];
                uint8_t rgb[3] = { (uint8_t)((px >> 16) & 255), (uint8_t)((px >> 8) & 255), (uint8_t)(px & 255) };
                fwrite(rgb, 1, 3, f);
            }
            fclose(f);
        }
        free(fb);
        free(x_map);
        engine_free(e);
        free(e);
        return 0;
    }

    if (benchmark) {
        int bw = gw > 0 ? gw : 1920, bh = gh > 0 ? gh : 1080;
        uint32_t *fb = (uint32_t *)malloc((size_t)bw * (size_t)bh * sizeof(uint32_t));
        int *x_map = (int *)malloc((size_t)bw * sizeof(int));
        double t0 = now_ms();
        const int frames = 120;
        for (int f = 0; f < frames; f++) {
            engine_set_cursor(e, 0.5f + 0.35f * sinf(f * 0.1f), 0.5f + 0.25f * cosf(f * 0.1f), 0, t0 + f * 16.6);
            render_eye_frame(e, t0 + f * 16.6);
            blit_to_screen(e, fb, bw, bh, x_map);
        }
        double total = now_ms() - t0;
        printf("Benchmark (%dx%d, %d frames): %.2f ms/frame (%.1f max FPS)\n",
               bw, bh, frames, total / frames, frames * 1000.0 / total);
        free(fb);
        free(x_map);
        engine_free(e);
        free(e);
        return 0;
    }

#ifdef _WIN32
    long my_pid = (long)GetCurrentProcessId();
    win_ensure_ipc_events();
#else
    long my_pid = (long)getpid();
    install_linux_signals();
#endif
    long prev_pid = studio_get_daemon_pid();
    if (prev_pid > 0 && prev_pid != my_pid) {
        studio_stop_wallpaper();
    }
    studio_write_daemon_state(my_pid);
    audio_vibe_start();

#ifdef _WIN32
    int rc = run_windows_workerw(e, cfg_path, trig_path, gx, gy, gw, gh);
#else
    int rc = run_linux_x11(e, cfg_path, trig_path, gx, gy, gw, gh);
#endif
    audio_vibe_stop();
    studio_clear_daemon_state_if_pid(my_pid);
    engine_free(e);
    free(e);
    return rc;
}
