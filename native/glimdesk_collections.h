/*
 * GlimDesk Built-in Character Collections (45 Total Unique Companions)
 *   - Creatures (0..14):  5 Felines (in glimdesk_engine.c) + 10 Diverse Wild/Mythic Beasts (5..14)
 *   - Mecha     (15..29): 15 Genuinely Unique Robots, Sci-Fi Helmets, Drones & Retro Machines
 *   - Cosmic    (30..44): 15 Celestial, Elemental & Supernatural Entities (Zero Animals, Zero Robots)
 * Pure C11 procedural SDF + ASCII tile-atlas renderers sharing Engine gaze, standing animations,
 * 3-band music reactivity, and all 11 color palettes.
 */

#ifndef GLIMDESK_COLLECTIONS_H
#define GLIMDESK_COLLECTIONS_H

static inline float gd_sd_rbox(float px, float py, float bx, float by, float r) {
    float qx = fabsf(px) - bx + r;
    float qy = fabsf(py) - by + r;
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float in = qx > qy ? qx : qy;
    if (in > 0.0f) in = 0.0f;
    return sqrtf(ox * ox + oy * oy) + in - r;
}

static inline float gd_sd_seg(float px, float py, float ax, float ay, float bx, float by) {
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float h = clamp01((pax * bax + pay * bay) / (bax * bax + bay * bay + 1e-6f));
    return hypotf(pax - bax * h, pay - bay * h);
}

static inline float gd_sd_capsule(float px, float py, float ax, float ay, float bx, float by, float r) {
    return gd_sd_seg(px, py, ax, ay, bx, by) - r;
}

static inline float gd_sd_ellipse(float px, float py, float rx, float ry) {
    float k0 = hypotf(px / rx, py / ry);
    return (k0 - 1.0f) * fminf(rx, ry);
}

static inline void gd_emit_cell(Engine *e, int row_off, int i, uint32_t *row_dst_base,
                                float l, float h, float alpha_cov, int region, bool use_regions, float grain) {
    if (e->cfg.etch) l = clamp01((l - 0.23f) * 1.85f + grain * 0.08f);
    l *= 1.0f - 0.20f * e->studio_dark * (region == 1 ? 0.0f : 1.0f);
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

/* Shared expressive living eye helper for Creatures & Cosmic */
static inline void gd_shade_eye(Engine *e, float rx, float ry, float ew, float eh, float arch_pow,
                                float gaze_x, float gaze_y, float eye_shut, float happy,
                                float pupil_open, int pupil_style, /* 0=round, 1=slit, 2=star, 3=owl */
                                float beat_glow, float halo_pulse, float ring_sin, float ring_age,
                                float orb_x, float orb_y, float grain,
                                float *io_l, float *io_h, int *io_reg, bool use_regions) {
    float nx_e = rx / ew;
    if (fabsf(nx_e) >= 1.18f || fabsf(ry) >= 0.165f) return;
    float arch_x = clamp01(1.0f - nx_e * nx_e);
    float open_h = eh * powf(arch_x, arch_pow) * (1.0f - eye_shut);
    float lid_top = -open_h;
    float smile_lift = happy * 0.052f * powf(arch_x, 0.78f);
    float lid_bot = open_h * 0.90f - 0.006f * (1.0f - arch_x) - smile_lift;

    if (fabsf(nx_e) < 1.0f && ry >= lid_top && ry <= lid_bot && open_h > 0.002f) {
        if (use_regions) *io_reg = 1;
        float gx = rx - gaze_x, gy = ry - gaze_y;
        float ir = hypotf(gx, gy), ia = atan2f(gy, gx);
        float i_fine = noise2(cosf(ia) * 30.0f + ir * 14.0f, sinf(ia) * 30.0f + ir * 14.0f);
        float spokes = 0.5f + 0.5f * sinf(32.0f * ia + ir * 20.0f);
        float v_ep = (ry - lid_top) / (lid_bot - lid_top + 0.001f);
        float upper_c = 0.52f + 0.48f * smoothf(v_ep / 0.38f);
        float caustic = expf(-powf((v_ep - 0.78f) / 0.24f, 2.0f)) * expf(-powf(gx / 0.078f, 2.0f)) * (0.44f + beat_glow * 0.44f);
        float limbal = smoothf((ir - (pupil_style == 3 ? 0.105f : 0.078f)) / 0.022f);
        float l = clamp01(((0.46f + 0.26f * i_fine + 0.22f * spokes + 0.06f * grain) * upper_c + caustic) * (1.0f - 0.44f * limbal));
        float h = clamp01(0.14f + 0.40f * (1.0f - i_fine) + 0.24f * limbal - 0.36f * caustic);

        if (halo_pulse > 0.0f) l = clamp01(l + halo_pulse * expf(-fabsf(ir - 0.062f) * 85.0f));
        if (ring_sin > 0.0f) {
            float rc = 1.0f - fabsf(ir - ring_age * 0.11f - 0.008f) / 0.010f;
            if (rc > 0.0f) l = clamp01(l + 0.45f * rc * ring_sin);
        }
        if (e->cfg.orbit) {
            float od = hypotf(gx - orb_x, gy - orb_y);
            l = clamp01(l + 0.80f * expf(-od * od * 4500.0f));
        }

        float sw, sh, spw;
        if (pupil_style == 1) { sw = mixf(0.018f, 0.046f, pupil_open); sh = 0.064f; spw = mixf(0.75f, 1.55f, pupil_open); }
        else if (pupil_style == 3) { sw = mixf(0.056f, 0.078f, pupil_open); sh = sw; spw = 2.0f; }
        else { sw = mixf(0.042f, 0.064f, pupil_open); sh = mixf(0.052f, 0.068f, pupil_open); spw = 1.92f; }

        float p_d = sqrtf(powf(fabsf(gx) / sw, spw) + powf(fabsf(gy) / sh, 2.0f));
        if (p_d < 1.10f) {
            float p_cov = smoothf((p_d - 0.90f) / 0.20f);
            l = mixf(0.025f, l, p_cov);
            h = mixf(0.14f, h, p_cov);
        }
        float g1 = expf(-((gx + 0.028f)*(gx + 0.028f) + (gy + 0.024f)*(gy + 0.024f)) * (pupil_style == 2 ? 1300.0f : 2300.0f));
        float g2 = 0.74f * expf(-((gx - 0.028f)*(gx - 0.028f) + (gy - 0.022f)*(gy - 0.022f)) * 4200.0f);
        float star = (pupil_style == 2)
            ? 0.65f * expf(-fabsf(gx + 0.024f) * 85.0f - fabsf(gy + 0.020f) * 16.0f)
            + 0.65f * expf(-fabsf(gy + 0.020f) * 85.0f - fabsf(gx + 0.024f) * 16.0f)
            : 0.0f;
        l = clamp01(l + g1 + g2 + star);
        if (g1 > 0.22f || g2 > 0.22f || star > 0.25f) h *= 0.10f;
        *io_l = l; *io_h = h;
    } else if (ry < lid_top) {
        float ex_e = (fabsf(nx_e) > 1.0f) ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
        float liner = 1.0f - smoothf(hypotf(ex_e, lid_top - ry) / 0.013f);
        *io_l *= (1.0f - 0.68f * liner);
    }
}

/* ============================================================================
 * COLLECTION 1 (PART 2): CREATURES (5..14, paired with 5 Cats 0..4 = 15 Total)
 *   0: Spirit Kitsune   1: Night Owl      2: Ember Dragon   3: Frost Wolf
 *   4: Moon Bunny       5: Shadow Bat     6: Cosmic Panda   7: Lunar Moth
 *   8: Tree Frog        9: Coral Axolotl
 * ============================================================================ */
static void render_creatures_frame(Engine *e, double t, int style) {
    const Config *cfg = &e->cfg;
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
    float breath = 0.008f * sinf((float)(t * 0.0017)) + (vs == 2 ? 0.026f : 0.011f) * v_bass * sens;

    float sway_mul = (vs == 1) ? 1.65f : ((vs == 2) ? 1.35f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float roll = e->yaw * 0.135f + 0.015f * sinf((float)(t * 0.00095))
               + sinf(v_ph) * (0.115f * v_lvl + 0.095f * v_beat) * sens * sway_mul
               + purr * 0.065f * sinf((float)(t * 0.0046)) + e->idle_tilt;
    float rcos = cosf(roll), rsin = sinf(roll);
    float hx_off = e->yaw * 0.125f + cosf(v_ph) * 0.035f * v_lvl * sens * sway_mul;
    float hy_off = e->pitch * 0.095f + breath * 0.65f + e->bob_y + (vs == 3 ? 0.020f * sinf(v_ph * 0.6f) * v_lvl : 0.0f);
    float gaze_x = e->yaw * 0.052f, gaze_y = e->pitch * 0.038f - e->bob_y * 0.16f;
    float beat_glow = cfg->music_glow ? clamp01((v_beat * (vs == 2 ? 0.68f : 0.45f) + v_bass * 0.22f + v_treb * (vs == 2 || vs == 4 ? 0.34f : 0.12f)) * sens + purr * 0.22f) : (purr * 0.16f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;
    float aura_wave = (vs == 4 && v_lvl > 0.04f) ? fmodf(v_ph * 0.28f, 1.0f) : -1.0f;
    float ear_beat = (v_beat * 0.045f + v_bass * 0.018f + alert_k * 0.035f) * sens;
    float pupil_open = clamp01((e->pupil - 0.175f) / 0.145f + v_beat * 0.24f * sens + purr * 0.16f);
    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.45f : 0.0f;
    float halo_pulse = cfg->halo ? (0.16f + 0.08f * sinf((float)(t * 0.0022))) : 0.0f;
    float orbit_a = (float)(t * 0.0020);
    float orb_x = cfg->orbit ? 0.040f * cosf(orbit_a) : 0.0f;
    float orb_y = cfg->orbit ? 0.030f * sinf(orbit_a) : 0.0f;

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float raw_py = (v - 0.50f) * 1.26f; /* extra headroom prevents invisible ceiling/floor clip */
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f * 1.26f;
            float grain = e->grid[row_off + i].grain;

            float bx = raw_px - hx_off * 0.28f;
            float by = raw_py - 0.34f - breath * 0.8f - e->bob_y * 0.25f;
            float bust_w = (style == 1 || style == 6) ? 0.42f : ((style == 3 || style == 7) ? 0.40f : 0.32f);
            float d_bust = (hypotf(bx / bust_w, (by - 0.14f) / 0.28f) - 1.0f) * 0.26f;
            float bust_fade = 1.0f - smoothf((by + 0.03f) / 0.16f);

            float rx0 = raw_px, ry0 = raw_py - 0.02f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.02f;

            float ex = px - hx_off * 0.58f, ey = py - hy_off * 0.58f;
            float hx = px - hx_off * 0.90f, hy = py - hy_off * 0.90f;
            float ix = px - hx_off * 1.18f, iy = py - hy_off * 1.18f;
            float sx = px - hx_off * 1.44f, sy = py - hy_off * 1.40f;
            float ax_e = fabsf(ex), ax_h = fabsf(hx), ax_s = fabsf(sx);

            float d_head = 1.0f, d_ear = 1.0f, d_in_ear = 1.0f, d_glow = 1.0f;

            if (style == 0) { /* 0. SPIRIT KITSUNE */
                float w = 0.34f + 0.08f * expf(-powf((hy - 0.06f) / 0.13f, 2.0f)) - 0.19f * clamp01((hy - 0.07f) / 0.25f);
                float base_h = gd_sd_ellipse(hx, hy + 0.01f, fmaxf(0.11f, w), 0.28f);
                float t1 = cat_sd_triangle(ax_h, hy, 0.22f, 0.04f, 0.48f, 0.06f, 0.25f, 0.17f) - 0.018f;
                float t2 = cat_sd_triangle(ax_h, hy, 0.18f, 0.11f, 0.43f, 0.18f, 0.20f, 0.23f) - 0.016f;
                d_head = cat_smin(base_h, fminf(t1, t2), 0.035f);
                d_ear = cat_sd_triangle(ax_e, ey, 0.10f, -0.20f, 0.34f, -0.05f, 0.40f + ear_beat * 0.4f, -0.45f - ear_beat * 0.4f) - 0.018f;
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.16f, -0.20f, 0.29f, -0.10f, 0.34f + ear_beat * 0.3f, -0.37f - ear_beat * 0.3f);
                float wy = -0.18f + 0.032f * sinf((float)(t * 0.0032) + (ex > 0 ? 0.0f : 2.2f));
                d_glow = fminf(hypotf(ax_e - 0.50f, ey - wy) - 0.036f, (fabsf(hx) * 1.6f + fabsf(hy + 0.16f) * 0.9f) - 0.056f);
            } else if (style == 1) { /* 1. NIGHT OWL */
                d_head = gd_sd_ellipse(hx, hy - 0.01f, 0.365f, 0.315f);
                d_ear = cat_sd_triangle(ax_e, ey, 0.08f, -0.22f, 0.32f, -0.14f, 0.43f + ear_beat * 0.5f, -0.39f - ear_beat * 0.4f) - 0.016f;
            } else if (style == 2) { /* 2. EMBER DRAGON */
                float cr = gd_sd_ellipse(hx, hy + 0.03f, 0.32f, 0.25f);
                float sn = gd_sd_rbox(hx, hy - 0.17f, 0.19f - 0.06f * clamp01((hy - 0.12f) / 0.20f), 0.15f, 0.065f);
                float jsp = cat_sd_triangle(ax_h, hy, 0.24f, 0.04f, 0.44f, 0.12f, 0.24f, 0.21f) - 0.014f;
                d_head = cat_smin(cat_smin(cr, sn, 0.04f), jsp, 0.025f);
                float h1 = gd_sd_capsule(ax_e, ey, 0.13f, -0.19f, 0.34f, -0.34f, 0.042f);
                float h2 = gd_sd_capsule(ax_e, ey, 0.34f, -0.34f, 0.52f, -0.42f - ear_beat * 0.4f, 0.024f);
                float h3 = gd_sd_capsule(ax_e, ey, 0.26f, -0.10f, 0.46f, -0.18f, 0.022f);
                d_ear = cat_smin(fminf(h1, h2), h3, 0.02f);
                d_glow = hypotf(ax_e - 0.52f, ey + 0.42f + ear_beat * 0.4f) - 0.030f;
            } else if (style == 3) { /* 3. FROST WOLF */
                float cr = gd_sd_ellipse(hx, hy + 0.03f, 0.33f, 0.26f);
                float sn = gd_sd_rbox(hx, hy - 0.17f, 0.175f, 0.145f, 0.065f);
                float m1 = cat_sd_triangle(ax_h, hy, 0.22f, -0.02f, 0.47f, 0.05f, 0.24f, 0.18f) - 0.022f;
                float m2 = cat_sd_triangle(ax_h, hy, 0.18f, 0.10f, 0.44f, 0.22f, 0.16f, 0.28f) - 0.020f;
                d_head = cat_smin(cat_smin(cr, sn, 0.045f), fminf(m1, m2), 0.03f);
                d_ear = cat_sd_triangle(ax_e, ey, 0.11f, -0.19f, 0.32f, -0.08f, 0.33f + ear_beat * 0.3f, -0.44f - ear_beat * 0.4f) - 0.018f;
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.17f, -0.20f, 0.28f, -0.12f, 0.29f + ear_beat * 0.2f, -0.36f - ear_beat * 0.3f);
            } else if (style == 4) { /* 4. MOON BUNNY */
                d_head = cat_smin(gd_sd_ellipse(hx, hy - 0.05f, 0.32f, 0.265f), gd_sd_ellipse(ax_h - 0.14f, hy - 0.12f, 0.20f, 0.16f), 0.05f);
                float le = gd_sd_capsule(ex, ey, -0.15f, -0.18f, -0.22f, -0.44f - ear_beat * 0.5f, 0.072f);
                float re1 = gd_sd_capsule(ex, ey, 0.15f, -0.18f, 0.23f, -0.39f - ear_beat * 0.4f, 0.070f);
                float re2 = gd_sd_capsule(ex, ey, 0.23f, -0.39f - ear_beat * 0.4f, 0.34f, -0.34f - ear_beat * 0.2f, 0.058f);
                d_ear = fminf(le, cat_smin(re1, re2, 0.03f));
                d_in_ear = fminf(gd_sd_capsule(ex, ey, -0.15f, -0.20f, -0.21f, -0.40f - ear_beat * 0.4f, 0.036f),
                                 gd_sd_capsule(ex, ey, 0.16f, -0.20f, 0.23f, -0.36f - ear_beat * 0.3f, 0.034f));
            } else if (style == 5) { /* 5. SHADOW BAT */
                d_head = cat_smin(gd_sd_ellipse(hx, hy - 0.02f, 0.31f, 0.255f),
                                  cat_sd_triangle(ax_h, hy, 0.22f, 0.02f, 0.46f, 0.12f, 0.24f, 0.20f) - 0.015f, 0.03f);
                float em = cat_sd_triangle(ax_e, ey, 0.09f, -0.18f, 0.36f, -0.02f, 0.42f + ear_beat * 0.5f, -0.46f - ear_beat * 0.5f) - 0.018f;
                d_ear = fmaxf(em, -(hypotf(ax_e - 0.40f, ey + 0.14f) - 0.075f));
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.15f, -0.18f, 0.31f, -0.08f, 0.36f + ear_beat * 0.4f, -0.37f - ear_beat * 0.4f);
            } else if (style == 6) { /* 6. COSMIC PANDA */
                d_head = gd_sd_ellipse(hx, hy - 0.02f, 0.38f, 0.305f);
                d_ear = hypotf(ax_e - 0.285f, ey + 0.255f + ear_beat * 0.35f) - 0.115f;
                d_in_ear = hypotf(ax_e - 0.285f, ey + 0.255f + ear_beat * 0.35f) - 0.062f;
            } else if (style == 7) { /* 7. LUNAR MOTH */
                d_head = cat_smin(gd_sd_ellipse(hx, hy - 0.02f, 0.31f, 0.255f), gd_sd_ellipse(hx, hy - 0.24f, 0.39f, 0.13f), 0.04f);
                float a1 = gd_sd_capsule(ax_e, ey, 0.11f, -0.22f, 0.26f, -0.37f, 0.020f);
                float a2 = gd_sd_capsule(ax_e, ey, 0.26f, -0.37f, 0.48f, -0.33f - ear_beat * 0.4f, 0.018f);
                float pl = gd_sd_ellipse(ax_e - 0.33f, ey + 0.35f + ear_beat * 0.3f, 0.18f, 0.085f);
                d_ear = fminf(fminf(a1, a2), pl + (sinf(ax_e * 55.0f + ey * 35.0f) < 0.0f ? 0.022f : 0.0f));
                d_glow = fmaxf(hypotf(hx, hy + 0.16f) - 0.060f, -(hypotf(hx, hy + 0.19f) - 0.052f));
            } else if (style == 8) { /* 8. TREE FROG (NEW!): Wide flat head + twin perched dome eyes on top! */
                float face = gd_sd_ellipse(hx, hy - 0.08f, 0.44f, 0.225f);
                float eye_bump = hypotf(ax_h - 0.21f, hy + 0.17f + ear_beat * 0.2f) - 0.145f;
                d_head = cat_smin(face, eye_bump, 0.045f);
            } else { /* 9. CORAL AXOLOTL (NEW!): Smooth plump head + 3 iconic flaring feathery gill fronds per side! */
                d_head = gd_sd_ellipse(hx, hy - 0.01f, 0.34f, 0.275f);
                float gw = 0.016f * sinf((float)(t * 0.0038)) + ear_beat * 0.4f;
                float g1 = gd_sd_capsule(ax_e, ey, 0.28f, -0.10f, 0.56f + gw, -0.26f - gw * 0.5f, 0.046f);
                float g2 = gd_sd_capsule(ax_e, ey, 0.31f,  0.00f, 0.62f + gw, -0.02f, 0.046f);
                float g3 = gd_sd_capsule(ax_e, ey, 0.29f,  0.10f, 0.56f + gw,  0.22f + gw * 0.5f, 0.044f);
                float frill = sinf((ax_e * 56.0f + ey * 40.0f)) * 0.012f;
                d_ear = fminf(fminf(g1, g2), g3) + frill;
                d_glow = fminf(fminf(hypotf(ax_e - 0.56f - gw, ey + 0.26f) - 0.026f,
                                     hypotf(ax_e - 0.62f - gw, ey + 0.02f) - 0.026f),
                               hypotf(ax_e - 0.56f - gw, ey - 0.22f) - 0.026f);
            }

            float d_body = fminf(fminf(cat_smin(d_head, d_ear, 0.022f), d_glow), d_ear);
            float d_total = fminf(d_body, d_bust);
            float head_cov = smoothf((0.016f - d_body) / 0.028f);
            float bust_cov = smoothf((0.014f - d_bust) / 0.028f) * bust_fade;
            float body_cov = fmaxf(head_cov, bust_cov);

            float l = 0.0f, h = 0.50f, alpha_cov = body_cov;
            int region = 0;

            if (body_cov > 0.005f) {
                float fur_n = noise2(hx * 22.0f, hy * 22.0f);
                float r2 = clamp01((hx * hx + (hy - 0.02f) * (hy - 0.02f)) / 0.24f);
                float nz = sqrtf(1.0f - r2 * 0.72f);
                float key = clamp01(0.32f + 0.58f * nz + 0.18f * (-hy + 0.14f) + 0.08f * fur_n);
                float rim_g = expf(-powf(fmaxf(0.0f, -d_body) / 0.042f, 2.0f)) * (0.16f + beat_glow * 0.46f);
                float base_l = clamp01(key + rim_g);
                h = clamp01(0.24f + 0.34f * (1.0f - nz) - 0.24f * rim_g);

                if (style == 0) {
                    float mask = smoothf(1.0f - hypotf(hx / 0.28f, (hy - 0.12f) / 0.18f));
                    base_l = clamp01(base_l + 0.26f * mask);
                    if (mask > 0.4f && use_regions) region = 2;
                    if (d_ear < d_head && ey < -0.32f) base_l *= 0.52f;
                } else if (style == 1) {
                    float disc = smoothf(1.0f - hypotf((ax_h - 0.155f) / 0.175f, (hy + 0.02f) / 0.165f));
                    float disc_r = expf(-powf(fabsf(hypotf((ax_h - 0.155f) / 0.175f, (hy + 0.02f) / 0.165f) - 0.92f) / 0.09f, 2.0f));
                    base_l = clamp01(base_l + 0.24f * disc - 0.28f * disc_r);
                    if (disc > 0.35f && use_regions) region = 2;
                    if (hy > 0.16f) base_l *= (0.76f + 0.24f * (0.5f + 0.5f * sinf(hx * 38.0f) * sinf(hy * 42.0f)));
                } else if (style == 2) {
                    if (d_ear < d_head) { base_l = clamp01(base_l * (0.72f + 0.28f * sinf((ax_e + fabsf(ey)) * 68.0f)) + 0.16f); if (use_regions) region = 2; }
                    else base_l *= (0.84f + 0.16f * sinf(hx * 42.0f + sinf(hy * 24.0f)));
                } else if (style == 3) {
                    float muz = smoothf(1.0f - hypotf(hx / 0.26f, (hy - 0.14f) / 0.18f));
                    float stp = expf(-powf(ax_h / 0.075f, 2.0f)) * smoothf((-0.04f - hy) / 0.20f);
                    base_l = clamp01(base_l + 0.26f * muz - 0.22f * stp);
                    if (muz > 0.40f && use_regions) region = 2;
                } else if (style == 6) {
                    float patch = smoothf(1.0f - hypotf((ax_h - 0.15f) / 0.125f, (hy - 0.00f) / 0.105f));
                    float snout = smoothf(1.0f - hypotf(hx / 0.18f, (hy - 0.14f) / 0.13f));
                    base_l = clamp01(base_l * (1.0f - 0.48f * patch) + 0.28f * snout);
                    if (snout > 0.4f && use_regions) region = 2;
                    if (d_ear < d_head) base_l *= 0.56f;
                } else if (style == 7) {
                    if (hy > 0.14f || d_ear < d_head) { base_l = clamp01(base_l + 0.22f); if (use_regions) region = 2; }
                } else if (style == 8) { /* Tree Frog pale chin belly + rosy cheeks */
                    float belly = smoothf(1.0f - hypotf(hx / 0.34f, (hy - 0.22f) / 0.16f));
                    float blush = smoothf(1.0f - hypotf((ax_h - 0.28f) / 0.11f, (hy - 0.08f) / 0.07f));
                    base_l = clamp01(base_l + 0.26f * belly + 0.18f * blush);
                    if (belly > 0.45f && use_regions) region = 2;
                    if (blush > 0.45f && use_regions) region = 1;
                } else if (style == 9) { /* Axolotl vibrant glowing gill fronds */
                    if (d_ear < d_head) { base_l = clamp01(base_l + 0.24f); if (use_regions) region = 1; h = 0.14f; }
                }

                if (d_in_ear < 0.0f && d_ear < 0.012f) {
                    float ic = smoothf((-d_in_ear) / 0.020f);
                    base_l = mixf(base_l, 0.58f, ic * 0.72f);
                    if (ic > 0.35f && use_regions) region = 2;
                }
                if (d_glow < 0.012f) {
                    float gc = smoothf((0.010f - d_glow) / 0.018f);
                    base_l = mixf(base_l, clamp01(0.86f + 0.14f * beat_glow), gc);
                    if (gc > 0.3f && use_regions) region = 1;
                    h = mixf(h, 0.08f, gc);
                }

                l = base_l * body_cov;

                if (head_cov > 0.15f) {
                    if (style == 1) { /* Owl beak */
                        float d_bk = cat_sd_triangle(sx, sy, -0.055f, 0.055f, 0.055f, 0.055f, 0.0f, 0.175f) - 0.008f;
                        if (d_bk < 0.010f) {
                            float bc = smoothf((0.005f - d_bk) / 0.010f);
                            l = mixf(l, clamp01(0.58f + 0.36f * expf(-powf((sx + 0.012f) / 0.024f, 2.0f))), bc);
                            if (bc > 0.35f && use_regions) region = 1;
                        }
                    } else if (style == 2) { /* Dragon nostrils + fangs */
                        if (hypotf(ax_s - 0.055f, sy - 0.125f) < 0.024f) { l = clamp01(0.84f + beat_glow * 0.16f); if (use_regions) region = 1; }
                        if (sy > 0.18f && sy < 0.25f && ax_s < 0.15f) l *= (1.0f - 0.68f * expf(-powf((sy - (0.205f - 0.018f * cosf(ax_s * 18.0f))) / 0.009f, 2.0f)));
                        if (cat_sd_triangle(ax_s, sy, 0.06f, 0.19f, 0.105f, 0.19f, 0.082f, 0.255f) < 0.0f) { l = 0.94f; if (use_regions) region = 2; }
                    } else if (style == 8 || style == 9) { /* Wide happy smiling amphibian mouth! */
                        float mw = (style == 8) ? 0.26f : 0.18f;
                        float my_base = (style == 8) ? 0.145f : 0.125f;
                        if (ax_s < mw && sy > my_base - 0.06f && sy < my_base + 0.06f) {
                            float tm = ax_s / mw;
                            float curve_y = my_base - 0.036f * tm * tm;
                            float md = expf(-powf((sy - curve_y) / 0.010f, 2.0f));
                            l *= (1.0f - 0.72f * md);
                        }
                    } else if (style != 7) {
                        float nw = (style == 3 || style == 6) ? 0.056f : 0.036f;
                        float ny0 = (style == 3) ? 0.120f : 0.098f;
                        float d_nose = cat_sd_triangle(sx, sy, -nw, ny0, nw, ny0, 0.0f, ny0 + 0.042f) - 0.012f;
                        if (d_nose < 0.010f) {
                            float nc = smoothf((0.005f - d_nose) / 0.010f);
                            float ng = expf(-(powf((sx + 0.010f) / 0.020f, 2.0f) + powf((sy - ny0 - 0.006f) / 0.012f, 2.0f)));
                            l = mixf(l, clamp01(0.24f + 0.56f * ng), nc);
                        }
                        if (sy > ny0 + 0.038f && sy < ny0 + 0.115f && ax_s < 0.11f) {
                            float mw = (style == 6) ? 0.095f : 0.085f;
                            float tm = clamp01(ax_s / mw);
                            float my_c = ny0 + 0.082f - 0.020f * cosf(tm * (float)M_PI * 1.3f);
                            l *= (1.0f - 0.66f * expf(-powf((sy - my_c) / 0.008f, 2.0f)) * smoothf((mw + 0.01f - ax_s) / 0.02f));
                        }
                        if (style == 5 && cat_sd_triangle(ax_s, sy, 0.045f, 0.165f, 0.078f, 0.165f, 0.062f, 0.215f) < 0.0f) {
                            l = 0.95f; if (use_regions) region = 2;
                        }
                    }

                    /* Living eyes per creature */
                    float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                    float sep = (style == 8) ? 0.210f : ((style == 1) ? 0.155f : ((style == 7 || style == 9) ? 0.145f : 0.152f));
                    float ey0 = (style == 8) ? -0.170f : ((style == 1) ? -0.025f : -0.015f);
                    float tilt_k = (style == 0 || style == 2) ? 0.22f : ((style == 3 || style == 5) ? 0.15f : 0.04f);
                    float ex_l = ix - side * sep, ey_l = iy - ey0;
                    float tc = sqrtf(1.0f - tilt_k * tilt_k), ts = tilt_k * side;
                    float rx = ex_l * tc + ey_l * ts, ry = -ex_l * ts + ey_l * tc;
                    float ew = (style == 1) ? 0.126f : ((style == 8) ? 0.108f : 0.106f);
                    float eh = ((style == 1) ? 0.118f : ((style == 8) ? 0.102f : ((style == 2) ? 0.066f : 0.088f))) * (1.0f - 0.34f * squint) * (1.0f + breath * 1.1f);
                    float eye_shut = ((side > 0.0f && e->wink_side == 1) || (side < 0.0f && e->wink_side == 0)) ? fmaxf(shut, wink_amt) : shut;
                    int psty = (style == 0 || style == 2) ? 1 : ((style == 1) ? 3 : ((style == 7 || style == 9) ? 2 : 0));
                    gd_shade_eye(e, rx, ry, ew, eh, (style == 1 || style == 7 || style == 8 || style == 9) ? 0.50f : 0.66f,
                                 gaze_x, gaze_y, eye_shut, happy, pupil_open, psty,
                                 beat_glow, halo_pulse, ring_sin, ring_age, orb_x, orb_y, grain, &l, &h, &region, use_regions);
                }
            }

            if (sweep_sin > 0.0f && body_cov > 0.1f) l = clamp01(l + sweep_sin * expf(-fabsf(hx + 0.34f * hy - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            if (beat_glow > 0.04f && d_total > -0.015f && d_total < 0.085f) {
                float aura = expf(-powf((d_total - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.65f * (raw_py > 0.24f ? bust_fade : 1.0f);
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_total > 0.0f && d_total < 0.34f) {
                float r1 = aura_wave * 0.30f, r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
                float a_val = (expf(-powf((d_total - r1) / 0.018f, 2.0f)) * (1.0f - aura_wave)
                             + expf(-powf((d_total - r2) / 0.018f, 2.0f)) * (1.0f - fmodf(aura_wave + 0.5f, 1.0f)))
                             * clamp01((v_bass * 0.7f + v_beat * 0.6f + v_treb * 0.4f) * sens) * 0.72f;
                if (a_val > l) { l = a_val; h = 0.22f; if (use_regions) region = 1; }
                if (a_val > alpha_cov) alpha_cov = a_val;
            }
            if ((cfg->sparkles || (vs == 2 && v_treb > 0.28f)) && d_total > 0.02f && d_total < 0.26f) {
                float sp_h = hash2((float)i * 0.73f + floorf((float)(t * 0.0045)), (float)j * 0.91f);
                if (sp_h > (vs == 2 ? (0.988f - 0.022f * v_treb * sens) : (0.991f - 0.014f * v_treb * sens))) {
                    float sp_l = clamp01(0.55f + 0.45f * sinf((float)(t * 0.012) + sp_h * 90.0f)) * (0.45f + 0.55f * v_treb);
                    if (sp_l > l) { l = sp_l; h = 0.08f; if (use_regions) region = 1; }
                    if (sp_l > alpha_cov) alpha_cov = sp_l;
                }
            }
            gd_emit_cell(e, row_off, i, row_dst_base, l, h, alpha_cov, region, use_regions, grain);
        }
    }
}

/* ============================================================================
 * COLLECTION 2: MECHA (15..29 — 15 Genuinely Unique Robots, Machines & Drones!)
 *   0: Retro CRT Bot         1: Pulse DJ Synth        2: Nova AI Core (Orb)
 *   3: Aegis Gundam V-Fin    4: Kitsune-X Cyber       5: Sentinel Cylon Drone
 *   6: Pocket Byte Cube      7: Valkyrie Winged Helm  8: Daft Full-Visor Dome
 *   9: Arcade Cabinet Bot   10: Tri-Optic Stealth    11: Boombox Stereo Head
 *  12: Spider Turret Core   13: Brass Deep-Sea Mech  14: Holo-Crystal Matrix
 * ============================================================================ */
static void render_mecha_frame(Engine *e, double t, int style) {
    const Config *cfg = &e->cfg;
    bool use_regions = (cfg->variant > 0) || cfg->custom_palette;

    float shut = clamp01(1.0f - (1.0f - blink_amount(e, t)) * (1.0f - e->lid));
    float sens = cfg->music_sensitivity;
    int vs = cfg->vibe_style;
    float v_lvl = e->vibe_lvl, v_bass = e->vibe_bass, v_mid = e->vibe_mid, v_treb = e->vibe_treble, v_beat = e->vibe_beat, v_ph = e->vibe_phase;
    float purr = e->purr_amt;
    float alert_k = (t < e->alert_until) ? clamp01((float)((e->alert_until - t) / 400.0)) : 0.0f;
    float happy = clamp01(purr + (v_lvl > 0.56f && vs != 3 ? (v_lvl - 0.56f) * 1.4f * fmaxf(0.0f, sinf(v_ph * 0.5f)) : 0.0f) + v_mid * (vs == 1 ? 0.25f : 0.0f));
    float drowsy = (cfg->personality == 2 ? 0.28f : 0.0f) + (vs == 3 ? 0.20f * v_lvl : 0.0f);
    float squint = clamp01((cfg->squint ? 0.34f : 0.0f) + happy * 0.28f + drowsy - alert_k * 0.35f);
    float breath = 0.006f * sinf((float)(t * 0.0018)) + (vs == 2 ? 0.024f : 0.010f) * v_bass * sens;

    float sway_mul = (vs == 1) ? 1.55f : ((vs == 2) ? 1.30f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float roll = e->yaw * 0.125f + 0.012f * sinf((float)(t * 0.0011))
               + sinf(v_ph) * (0.105f * v_lvl + 0.090f * v_beat) * sens * sway_mul
               + purr * 0.055f * sinf((float)(t * 0.0050)) + e->idle_tilt;
    float rcos = cosf(roll), rsin = sinf(roll);
    float hx_off = e->yaw * 0.120f + cosf(v_ph) * 0.032f * v_lvl * sens * sway_mul;
    float hy_off = e->pitch * 0.090f + breath * 0.60f + e->bob_y + (vs == 3 ? 0.018f * sinf(v_ph * 0.6f) * v_lvl : 0.0f);
    float gaze_x = e->yaw * 0.058f, gaze_y = e->pitch * 0.042f - e->bob_y * 0.14f;
    float beat_glow = cfg->music_glow ? clamp01((v_beat * (vs == 2 ? 0.72f : 0.48f) + v_bass * 0.24f + v_treb * 0.26f) * sens + purr * 0.20f) : (purr * 0.14f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;
    float aura_wave = (vs == 4 && v_lvl > 0.04f) ? fmodf(v_ph * 0.28f, 1.0f) : -1.0f;
    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.48f : 0.0f;
    float halo_pulse = cfg->halo ? (0.18f + 0.08f * sinf((float)(t * 0.0024))) : 0.0f;
    float pulse_t = 0.5f + 0.5f * sinf((float)(t * 0.0042));
    float scan_y = fmodf((float)(t * 0.00055), 1.0f) * 0.90f - 0.45f;
    float ant_bounce = 0.016f * sinf((float)(t * 0.0055)) + v_beat * 0.032f * sens;
    bool floating_unit = (style == 2 || style == 12 || style == 14);

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float raw_py = (v - 0.50f) * 1.26f; /* extra headroom prevents invisible ceiling/floor clip */
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f * 1.26f;
            float grain = e->grid[row_off + i].grain;

            float bx = raw_px - hx_off * 0.26f;
            float by = raw_py - 0.36f - breath * 0.7f - e->bob_y * 0.22f;
            float d_bust = floating_unit ? 1.0f : gd_sd_rbox(bx, by - 0.11f, (style == 11) ? 0.42f : ((style == 3 || style == 5) ? 0.36f : 0.28f), 0.18f, 0.07f);
            float bust_fade = 1.0f - smoothf((by + 0.03f) / 0.16f);

            float rx0 = raw_px, ry0 = raw_py - 0.01f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.01f;

            float hx = px - hx_off * 0.90f, hy = py - hy_off * 0.90f;
            float ix = px - hx_off * 1.18f, iy = py - hy_off * 1.16f;
            float ax = fabsf(hx);

            float d_head = 1.0f, d_acc = 1.0f, d_glow = 1.0f, d_visor = 1.0f;

            if (style == 0) { /* 0. RETRO CRT BOT */
                d_head = gd_sd_rbox(hx, hy - 0.02f, 0.39f, 0.275f, 0.085f);
                d_acc = fminf(gd_sd_capsule(ax, hy, 0.11f, -0.28f, 0.24f, -0.44f - ant_bounce * 0.5f, 0.014f),
                              gd_sd_rbox(ax - 0.41f, hy - 0.02f, 0.032f, 0.095f, 0.016f));
                d_glow = hypotf(ax - 0.24f, hy + 0.44f + ant_bounce * 0.5f) - 0.036f;
                d_visor = gd_sd_rbox(ix, iy - 0.02f, 0.325f, 0.215f, 0.058f);
            } else if (style == 1) { /* 1. PULSE DJ SYNTH */
                d_head = gd_sd_ellipse(hx, hy - 0.02f, 0.34f, 0.30f);
                float band_r = (hy > 0.04f) ? 1.0f : (fabsf(hypotf(hx / 0.405f, (hy + 0.02f) / 0.375f) - 1.0f) * 0.36f - 0.024f);
                d_acc = fminf(band_r, gd_sd_rbox(ax - 0.395f, hy - 0.01f, 0.068f, 0.145f, 0.042f));
                d_glow = gd_sd_rbox(ax - 0.435f, hy - 0.01f, 0.020f, 0.105f, 0.012f);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.31f, 0.105f, 0.075f);
            } else if (style == 2) { /* 2. NOVA AI CORE (ORB) */
                d_head = hypotf(hx, hy) - 0.285f;
                float ang1 = 0.34f + 0.12f * sinf((float)(t * 0.0014));
                float c1 = cosf(ang1), s1 = sinf(ang1);
                float rx1 = hx * c1 + hy * s1, ry1 = -hx * s1 + hy * c1;
                float rx2 = hx * c1 - hy * s1, ry2 = hx * s1 + hy * c1;
                d_glow = fminf(fabsf(hypotf(rx1 / 0.47f, ry1 / 0.16f) - 1.0f) * 0.17f - 0.014f,
                               fabsf(hypotf(rx2 / 0.45f, ry2 / 0.15f) - 1.0f) * 0.16f - 0.012f);
                d_acc = gd_sd_rbox(ax - 0.32f, hy, 0.045f, 0.075f, 0.020f);
                d_visor = hypotf(ix, iy) - 0.175f;
            } else if (style == 3) { /* 3. AEGIS GUNDAM V-FIN */
                d_head = cat_smin(gd_sd_rbox(hx, hy + 0.03f, 0.33f, 0.24f, 0.06f),
                                  cat_sd_triangle(ax, hy, 0.0f, 0.34f, 0.28f, 0.12f, 0.0f, 0.08f) - 0.02f, 0.03f);
                d_glow = fminf(gd_sd_capsule(ax, hy, 0.02f, -0.15f, 0.44f, -0.37f - ant_bounce * 0.4f, 0.022f),
                               gd_sd_capsule(ax, hy, 0.03f, -0.18f, 0.27f, -0.39f - ant_bounce * 0.4f, 0.015f));
                d_acc = fminf(gd_sd_rbox(hx, hy + 0.24f, 0.048f, 0.105f, 0.015f), gd_sd_rbox(ax - 0.35f, hy + 0.02f, 0.045f, 0.12f, 0.016f));
                d_visor = gd_sd_rbox(ix, iy + 0.02f, 0.27f, 0.072f, 0.020f);
            } else if (style == 4) { /* 4. KITSUNE-X CYBER */
                float w = 0.36f + 0.06f * expf(-powf((hy - 0.05f) / 0.14f, 2.0f)) - 0.18f * clamp01((hy - 0.06f) / 0.28f);
                d_head = gd_sd_ellipse(hx, hy - 0.01f, fmaxf(0.14f, w), 0.29f);
                d_acc = cat_sd_triangle(ax, hy, 0.11f, -0.20f, 0.33f, -0.06f, 0.37f, -0.45f - ant_bounce * 0.5f) - 0.012f;
                d_glow = fminf(cat_sd_triangle(ax, hy, 0.17f, -0.22f, 0.29f, -0.12f, 0.33f, -0.37f - ant_bounce * 0.5f),
                               gd_sd_capsule(ax, hy, 0.22f, 0.12f, 0.44f, 0.08f, 0.010f));
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.28f, 0.088f, 0.032f);
            } else if (style == 5) { /* 5. SENTINEL CYLON STEALTH DRONE */
                d_head = cat_sd_triangle(ax, hy, 0.0f, -0.30f, 0.44f, -0.02f, 0.0f, 0.29f) - 0.045f;
                d_acc = fminf(cat_sd_triangle(ax, hy, 0.34f, -0.06f, 0.58f, -0.24f - ant_bounce * 0.3f, 0.48f, 0.10f) - 0.012f,
                              gd_sd_capsule(ax, hy, 0.32f, 0.12f, 0.50f, 0.24f, 0.016f));
                d_glow = gd_sd_capsule(ax, hy, 0.04f, -0.21f, 0.20f, -0.15f, 0.011f);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.33f, 0.056f, 0.024f);
            } else if (style == 6) { /* 6. POCKET BYTE CUBE */
                d_head = gd_sd_rbox(hx, hy - 0.04f, 0.335f, 0.27f, 0.115f);
                float tipx = sinf((float)(t * 0.004)) * 0.04f;
                d_acc = fminf(gd_sd_capsule(hx, hy, 0.0f, -0.30f, tipx, -0.43f - ant_bounce * 0.6f, 0.015f),
                              gd_sd_rbox(ax - 0.355f, hy - 0.04f, 0.036f, 0.088f, 0.022f));
                d_glow = hypotf(hx - tipx, hy + 0.44f + ant_bounce * 0.6f) - 0.045f;
                d_visor = gd_sd_rbox(ix, iy - 0.04f, 0.275f, 0.205f, 0.075f);
            } else if (style == 7) { /* 7. VALKYRIE WINGED HELM */
                d_head = cat_smin(gd_sd_ellipse(hx, hy + 0.01f, 0.30f, 0.29f), gd_sd_rbox(hx, hy - 0.15f, 0.20f, 0.15f, 0.065f), 0.05f);
                d_acc = fminf(cat_sd_triangle(ax, hy, 0.26f, -0.02f, 0.56f, -0.38f - ant_bounce * 0.5f, 0.40f, -0.02f) - 0.014f,
                              cat_sd_triangle(ax, hy, 0.28f, 0.06f, 0.54f, -0.16f - ant_bounce * 0.3f, 0.44f, 0.12f) - 0.012f);
                d_glow = (fabsf(hx) * 1.4f + fabsf(hy + 0.19f)) - 0.072f;
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.255f, 0.084f, 0.034f);
            } else if (style == 8) { /* 8. DAFT CYCLOPS FULL-VISOR DOME */
                d_head = gd_sd_ellipse(hx, hy, 0.35f, 0.34f);
                d_acc = gd_sd_rbox(ax - 0.35f, hy + 0.02f, 0.032f, 0.105f, 0.020f);
                d_visor = gd_sd_rbox(ix, iy + 0.04f, 0.32f, 0.115f, 0.095f);
                d_glow = gd_sd_rbox(hx, hy - 0.20f, 0.11f, 0.018f, 0.008f);
            } else if (style == 9) { /* 9. ARCADE CABINET BOT (NEW!) */
                float cab = gd_sd_rbox(hx, hy - 0.02f, 0.34f, 0.35f, 0.05f);
                float marq = gd_sd_rbox(hx, hy + 0.31f, 0.37f, 0.075f, 0.025f);
                float deck = gd_sd_rbox(hx, hy - 0.27f, 0.38f, 0.075f, 0.025f);
                d_head = fminf(cab, deck);
                d_acc = marq;
                d_glow = gd_sd_rbox(hx, hy + 0.31f, 0.31f, 0.040f, 0.014f);
                d_visor = gd_sd_rbox(ix, iy + 0.02f, 0.285f, 0.190f, 0.032f);
            } else if (style == 10) { /* 10. TRI-OPTIC SPLINTER STEALTH HELM (NEW!) */
                d_head = cat_smin(gd_sd_ellipse(hx, hy + 0.01f, 0.33f, 0.31f),
                                  gd_sd_rbox(hx, hy - 0.19f, 0.21f, 0.14f, 0.06f), 0.04f);
                /* Iconic 3-lens night vision goggle cluster (triangle of 3 round tubes!) */
                float t_top = hypotf(ix, iy + 0.115f) - 0.088f;
                float t_bot = hypotf(fabsf(ix) - 0.135f, iy - 0.035f) - 0.088f;
                d_acc = fminf(fminf(t_top, t_bot), gd_sd_rbox(ax - 0.34f, hy, 0.040f, 0.11f, 0.020f));
                d_visor = fminf(hypotf(ix, iy + 0.115f) - 0.068f, hypotf(fabsf(ix) - 0.135f, iy - 0.035f) - 0.068f);
            } else if (style == 11) { /* 11. BOOMBOX STEREO HEAD (NEW!) */
                d_head = gd_sd_rbox(hx, hy - 0.03f, 0.50f, 0.255f, 0.055f);
                /* Classic top carry handle arch! */
                float h_bar = gd_sd_rbox(hx, hy + 0.37f, 0.26f, 0.028f, 0.014f);
                float h_leg = gd_sd_rbox(ax - 0.24f, hy + 0.31f, 0.026f, 0.075f, 0.010f);
                d_acc = fminf(h_bar, h_leg);
                /* Twin giant round woofer speakers as eyes + center cassette bay */
                d_visor = fminf(hypotf(fabsf(ix) - 0.275f, iy - 0.03f) - 0.165f,
                                gd_sd_rbox(ix, iy - 0.02f, 0.095f, 0.105f, 0.020f));
                d_glow = gd_sd_rbox(hx, hy + 0.17f, 0.11f, 0.020f, 0.008f);
            } else if (style == 12) { /* 12. SPIDER TURRET SENTRY CORE (NEW!) */
                /* Octagonal armored sentry chassis + 4 mechanical claw prongs! */
                float hex = fmaxf(gd_sd_rbox(hx, hy, 0.28f, 0.25f, 0.07f), (fabsf(hx) + fabsf(hy)) * 0.707f - 0.31f);
                d_head = hex;
                float p_up = gd_sd_capsule(ax, hy, 0.20f, -0.18f, 0.44f, -0.35f - ant_bounce * 0.4f, 0.028f);
                float p_dn = gd_sd_capsule(ax, hy, 0.20f,  0.18f, 0.46f,  0.34f + ant_bounce * 0.3f, 0.028f);
                float claw_u = gd_sd_capsule(ax, hy, 0.44f, -0.35f - ant_bounce * 0.4f, 0.54f, -0.22f, 0.020f);
                float claw_d = gd_sd_capsule(ax, hy, 0.46f,  0.34f + ant_bounce * 0.3f, 0.56f,  0.20f, 0.020f);
                d_acc = fminf(fminf(p_up, p_dn), fminf(claw_u, claw_d));
                d_glow = hypotf(ax - 0.55f, fabsf(hy) - 0.21f) - 0.022f;
                d_visor = hypotf(ix, iy) - 0.165f;
            } else if (style == 13) { /* 13. BRASS DEEP-SEA DIVING MECH (NEW!) */
                d_head = gd_sd_ellipse(hx, hy + 0.01f, 0.35f, 0.35f);
                /* Heavy top valve wheel + bolted collar ring + side ear ports */
                float valve = gd_sd_rbox(hx, hy + 0.38f, 0.11f, 0.032f, 0.014f);
                float stem  = gd_sd_rbox(hx, hy + 0.34f, 0.032f, 0.05f, 0.010f);
                float collar = gd_sd_rbox(hx, hy - 0.31f, 0.36f, 0.055f, 0.025f);
                float side_p = hypotf(ax - 0.36f, hy + 0.01f) - 0.075f;
                d_acc = fminf(fminf(valve, stem), fminf(collar, side_p));
                /* Iconic round cross-barred porthole faceplate! */
                d_visor = hypotf(ix, iy + 0.01f) - 0.215f;
            } else { /* 14. HOLO-CRYSTAL MATRIX (NEW!) */
                /* Levitating sharp diamond prism + 4 detached orbiting crystal shards! */
                float bob_s = 0.025f * sinf((float)(t * 0.0032));
                d_head = (fabsf(hx) * 0.92f + fabsf(hy) * 0.72f) - 0.285f;
                float sh1 = (fabsf(ax - 0.43f) + fabsf(hy + 0.20f - bob_s)) - 0.095f;
                float sh2 = (fabsf(ax - 0.40f) + fabsf(hy - 0.22f + bob_s)) - 0.085f;
                d_glow = fminf(sh1, sh2);
                d_visor = (fabsf(ix) * 0.95f + fabsf(iy) * 0.85f) - 0.175f;
            }

            float d_body = fminf(fminf(d_head, d_acc), d_glow);
            float d_total = fminf(d_body, d_bust);
            float head_cov = smoothf((0.014f - d_body) / 0.026f);
            float bust_cov = smoothf((0.012f - d_bust) / 0.024f) * bust_fade;
            float body_cov = fmaxf(head_cov, bust_cov);

            float l = 0.0f, h = 0.55f, alpha_cov = body_cov;
            int region = 0;

            if (body_cov > 0.005f) {
                float r2 = clamp01((hx * hx + hy * hy) / 0.24f);
                float nz = sqrtf(1.0f - r2 * 0.72f);
                float key = clamp01(0.30f + 0.58f * nz + 0.22f * (-hy + 0.10f) + 0.12f * (-hx));
                float spec_band = expf(-powf((hx * 0.65f + hy * 0.95f + 0.14f) / 0.09f, 2.0f)) * 0.26f;
                float edge_bevel = expf(-powf(fabsf(d_head) / 0.022f, 2.0f)) * 0.34f;
                float scan_sh = expf(-powf((hy - scan_y) / 0.032f, 2.0f)) * 0.16f;
                float rim_g = expf(-powf(fmaxf(0.0f, -d_body) / 0.035f, 2.0f)) * (0.20f + beat_glow * 0.50f);

                float base_l = clamp01((key + spec_band + edge_bevel + scan_sh + rim_g) * (0.94f + 0.06f * grain));
                h = clamp01(0.32f + 0.30f * (1.0f - nz) - 0.22f * spec_band - 0.25f * rim_g);

                if (d_acc < d_head && d_acc < d_glow) { base_l = clamp01(base_l * 0.88f + 0.18f); if (use_regions) region = 2; h = 0.24f; }
                if (d_glow < 0.012f) {
                    float gc = smoothf((0.010f - d_glow) / 0.018f);
                    base_l = mixf(base_l, clamp01(0.80f + 0.18f * pulse_t + beat_glow * 0.24f), gc);
                    if (gc > 0.35f && use_regions) region = 1;
                    h = mixf(h, 0.08f, gc);
                }
                /* Arcade control deck buttons & joystick detail */
                if (style == 9 && hy > 0.22f && hy < 0.33f) {
                    if (hypotf(hx + 0.18f, hy - 0.27f) < 0.036f || hypotf(hx - 0.10f, hy - 0.27f) < 0.026f || hypotf(hx - 0.20f, hy - 0.27f) < 0.026f) {
                        base_l = 0.92f; if (use_regions) region = 1;
                    }
                }
                /* Armored chin vents for Gundam / Valkyrie */
                if ((style == 3 || style == 7) && head_cov > 0.2f && d_visor > 0.012f && hy > 0.11f && hy < 0.27f && ax < 0.17f) {
                    if (sinf((hy - 0.11f) * 145.0f) > 0.35f) base_l *= 0.38f;
                }
                /* Rivets around Deep-Sea Diver porthole */
                if (style == 13 && fabsf(hypotf(ix, iy + 0.01f) - 0.255f) < 0.024f) {
                    float ang = atan2f(iy + 0.01f, ix);
                    if (cosf(ang * 8.0f) > 0.78f) { base_l = 0.94f; if (use_regions) region = 2; }
                }

                l = base_l * body_cov;

                /* VISOR / SCREEN / SPEAKER / PORTHOLE INTERIOR */
                if (d_visor < 0.016f && head_cov > 0.15f) {
                    float v_in = smoothf((-d_visor) / 0.014f);
                    float v_rim = expf(-powf(d_visor / 0.013f, 2.0f));
                    float scanl = 0.84f + 0.16f * sinf((float)j * 3.14159f);
                    float screen_l = (0.10f + 0.08f * expf(-powf((ix + 0.10f) / 0.22f, 2.0f)) + 0.06f * beat_glow) * scanl;
                    l = mixf(l, screen_l, v_in * 0.92f);
                    if (v_rim > 0.35f) {
                        l = fmaxf(l, clamp01(0.62f + 0.32f * beat_glow) * v_rim);
                        if (use_regions) region = 1;
                        h = 0.12f;
                    }

                    /* Live audio equalizer bars on CRT, DJ, Byte, Arcade & Boombox! */
                    if ((style == 0 || style == 1 || style == 6 || style == 9 || style == 11) && v_in > 0.45f) {
                        float eq_y = (style == 1) ? 0.01f : ((style == 11) ? 0.02f : 0.115f);
                        float eq_w = (style == 1) ? 0.285f : ((style == 11) ? 0.082f : 0.155f);
                        bool in_eq = (style == 1) ? (fabsf(ix) > 0.205f && fabsf(ix) < eq_w) : (fabsf(ix) < eq_w);
                        if (in_eq) {
                            int bar = (int)floorf((ix + eq_w) / (2.0f * eq_w) * 9.0f);
                            float bf = fmodf((ix + eq_w) / (2.0f * eq_w) * 9.0f, 1.0f);
                            if (bf > 0.22f && bf < 0.78f) {
                                float amp = 0.014f + 0.048f * clamp01((bar % 3 == 0 ? v_bass : (bar % 3 == 1 ? v_mid : v_treb)) * sens
                                    + 0.18f * (0.5f + 0.5f * sinf((float)(t * 0.006) + (float)bar * 1.3f)) + purr * 0.35f);
                                if (fabsf(iy - eq_y) < amp) { l = clamp01(0.86f + 0.14f * beat_glow); h = 0.08f; if (use_regions) region = 1; }
                            }
                        }
                    }

                    if (v_in > 0.20f) {
                        if (style == 2 || style == 12 || style == 14) {
                            /* SINGLE CYCLOPS APERTURE / TURRET RETICLE / HOLO DIAMOND CORE */
                            float gx = ix - gaze_x * 1.15f, gy = iy - gaze_y * 1.15f;
                            float ir = (style == 14) ? (fabsf(gx) * 0.95f + fabsf(gy) * 0.85f) : hypotf(gx, gy);
                            float ia = atan2f(gy, gx);
                            float open_r = 0.125f * (1.0f - shut * 0.86f) * (1.0f - squint * 0.24f);
                            if (ir < 0.155f) {
                                float r_out = expf(-powf((ir - 0.116f) / 0.012f, 2.0f));
                                float r_in  = expf(-powf((ir - 0.068f * (1.0f + 0.18f * v_beat * sens)) / 0.010f, 2.0f));
                                float cross = (style == 12) ? (expf(-fabsf(gx) * 85.0f) + expf(-fabsf(gy) * 85.0f)) * 0.55f : 0.0f;
                                float blades = 0.5f + 0.5f * sinf(ia * 6.0f + (float)(t * 0.0018));
                                float ol = clamp01(0.32f * smoothf((open_r - ir) / 0.016f) * (0.7f + 0.3f * blades)
                                                 + r_out * (0.88f + halo_pulse * 0.65f) + r_in * 0.82f + cross + smoothf((0.038f - ir) / 0.010f) * 0.96f);
                                float cl = expf(-((gx + 0.036f)*(gx + 0.036f) + (gy + 0.036f)*(gy + 0.036f)) * 1200.0f);
                                ol = clamp01(ol + cl * 0.95f);
                                if (ol > l) { l = ol; h = cl > 0.3f ? 0.04f : 0.12f; if (use_regions) region = 1; }
                            }
                        } else if (style == 5 || style == 8) {
                            /* SENTINEL CYLON SWEEPING LASER BEAM / DAFT CONTINUOUS CURVED NEON VISOR */
                            float beam_x = (style == 5)
                                ? (sinf((float)(t * 0.0032)) * 0.22f + gaze_x * 1.4f)
                                : (gaze_x * 1.8f);
                            float beam_y = (style == 8) ? (-0.04f + gaze_y * 0.7f) : (-0.01f + gaze_y * 0.5f);
                            float bw = (style == 5) ? 0.055f : 0.26f;
                            float bh = (style == 5) ? 0.022f : 0.038f;
                            float core = expf(-(powf((ix - beam_x) / bw, 2.0f) + powf((iy - beam_y) / bh, 2.0f)));
                            float trail = (style == 5) ? 0.45f * expf(-powf((iy - beam_y) / 0.024f, 2.0f)) * expf(-powf((ix - beam_x * 0.6f) / 0.18f, 2.0f))
                                                       : 0.55f * expf(-powf((iy - beam_y) / 0.026f, 2.0f)) * (1.0f - smoothf((fabsf(ix) - 0.26f) / 0.04f));
                            float sweep_glint = (style == 8) ? 0.65f * expf(-powf((ix - sinf((float)(t * 0.0025)) * 0.22f) / 0.045f, 2.0f)) * smoothf((0.06f - fabsf(iy - beam_y)) / 0.04f) : 0.0f;
                            float ol = clamp01((core + trail + sweep_glint) * (1.0f - shut * 0.85f) * (0.85f + 0.35f * beat_glow + halo_pulse * 0.55f));
                            if (ol > l) { l = ol; h = core > 0.5f ? 0.05f : 0.14f; if (use_regions) region = 1; }
                        } else if (style == 10) {
                            /* TRI-OPTIC 3-LENS NIGHT VISION CLUSTER (dark goggle bezels + blazing lenses!) */
                            float lx[3] = { 0.0f, -0.135f, 0.135f };
                            float ly[3] = { -0.115f, 0.035f, 0.035f };
                            for (int k = 0; k < 3; k++) {
                                float dx_g = ix - lx[k], dy_g = iy - ly[k];
                                float gr = hypotf(dx_g, dy_g);
                                if (gr < 0.072f) {
                                    l = 0.07f;
                                    float gx = dx_g - gaze_x * 0.42f, gy = dy_g - gaze_y * 0.42f;
                                    float rr = hypotf(gx, gy);
                                    float cov = smoothf((0.052f * (1.0f - shut * 0.85f) - rr) / 0.010f);
                                    float ring = expf(-powf((gr - 0.058f) / 0.008f, 2.0f));
                                    float cl = expf(-((gx + 0.016f)*(gx + 0.016f) + (gy + 0.016f)*(gy + 0.016f)) * 4200.0f);
                                    float ol = clamp01(cov * 0.88f + ring * (0.92f + halo_pulse * 0.55f) + cl);
                                    if (ol > l) { l = ol; h = 0.08f; if (use_regions) region = 1; }
                                }
                            }
                        } else if (style == 11) {
                            /* BOOMBOX TWIN PULSING BASS SPEAKER CONE EYES */
                            float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                            float gx = ix - side * 0.275f - gaze_x * 0.45f, gy = iy - 0.03f - gaze_y * 0.45f;
                            float rr = hypotf(gx, gy);
                            if (rr < 0.165f) {
                                float pump = 1.0f + 0.16f * (v_bass * sens + v_beat * 0.5f);
                                float outer = expf(-powf((rr - 0.132f) / 0.012f, 2.0f));
                                float mid_r = expf(-powf((rr - 0.085f * pump) / 0.011f, 2.0f));
                                float dome  = smoothf((0.048f * pump * (1.0f - shut * 0.75f) - rr) / 0.010f);
                                float cl = expf(-((gx + 0.022f)*(gx + 0.022f) + (gy + 0.022f)*(gy + 0.022f)) * 2800.0f);
                                float ol = clamp01(outer * (0.85f + halo_pulse * 0.60f) + mid_r * 0.78f + dome * 0.90f + cl);
                                if (ol > l) { l = ol; h = 0.10f; if (use_regions) region = 1; }
                            }
                        } else {
                            /* TWIN EXPRESSIVE LED OPTICS (CRT, DJ, Gundam, Kitsune-X, Byte, Valkyrie, Arcade, Deep-Sea Diver) */
                            float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                            float sep = (style == 0 || style == 9) ? 0.135f : ((style == 13) ? 0.095f : ((style == 6) ? 0.125f : 0.135f));
                            float ey0 = (style == 0 || style == 6 || style == 9) ? -0.045f : -0.008f;
                            float tilt = (style == 3 || style == 4) ? 0.22f : ((style == 7) ? 0.13f : 0.0f);
                            float ex_l = ix - side * sep - gaze_x * 0.90f, ey_l = iy - ey0 - gaze_y * 0.90f;
                            float tc = cosf(tilt * side), ts = sinf(tilt * side);
                            float rx = ex_l * tc + ey_l * ts, ry = -ex_l * ts + ey_l * tc;

                            float ew = (style == 0 || style == 6 || style == 9) ? 0.068f : ((style == 13) ? 0.058f : 0.088f);
                            float eh_b = (style == 0 || style == 6 || style == 9) ? 0.074f : ((style == 13) ? 0.058f : 0.052f);
                            float eye_shut = ((side > 0.0f && e->wink_side == 1) || (side < 0.0f && e->wink_side == 0)) ? fmaxf(shut, wink_amt) : shut;
                            float eh = fmaxf(0.009f, eh_b * (1.0f - 0.85f * eye_shut) * (1.0f - 0.30f * squint));

                            if (happy > 0.48f && (style == 0 || style == 1 || style == 6 || style == 9) && fabsf(rx) < ew * 1.05f) {
                                float d_arc = fabsf(ry - (-0.025f + 0.055f * (rx / ew) * (rx / ew)));
                                if (d_arc < 0.018f) { l = clamp01(0.78f + 0.22f * (1.0f - d_arc / 0.018f)); h = 0.06f; if (use_regions) region = 1; }
                            } else {
                                float round_r = (style == 0 || style == 6 || style == 13) ? fminf(ew, eh) * 0.88f : fminf(ew, eh) * 0.36f;
                                float d_led = gd_sd_rbox(rx, ry, ew, eh, round_r);
                                if (d_led < 0.032f) {
                                    float led_cov = smoothf((0.008f - d_led) / 0.016f);
                                    float led_bloom = expf(-fmaxf(0.0f, d_led) * 56.0f) * (0.44f + 0.28f * beat_glow);
                                    float pupil_cut = 0.0f;
                                    if ((style == 0 || style == 6 || style == 9) && eye_shut < 0.4f) {
                                        float pd = hypotf((rx - gaze_x * 0.28f) / 0.028f, (ry - gaze_y * 0.28f) / 0.036f);
                                        pupil_cut = (1.0f - smoothf((pd - 0.85f) / 0.22f)) * 0.72f;
                                    }
                                    float glint = expf(-((rx + ew * 0.32f)*(rx + ew * 0.32f) + (ry + eh * 0.34f)*(ry + eh * 0.34f)) * 3200.0f);
                                    float ol = clamp01((0.84f + 0.20f * beat_glow + halo_pulse) * (1.0f - pupil_cut) + glint);
                                    float merged = fmaxf(l + led_bloom * 0.55f, mixf(l, ol, led_cov));
                                    if (merged > l) { l = clamp01(merged); h = (glint > 0.25f) ? 0.04f : 0.12f; if (use_regions) region = 1; }
                                }
                            }
                        }
                    }

                    /* Heavy brass cross-bars over Deep-Sea Diving Mech porthole! */
                    if (style == 13 && (fabsf(ix) < 0.018f || fabsf(iy + 0.01f) < 0.018f)) {
                        l = 0.66f; h = 0.28f; if (use_regions) region = 2;
                    }
                }
            }

            if (ring_sin > 0.0f && body_cov > 0.1f) {
                float rc = 1.0f - fabsf(hypotf(hx, hy) - ring_age * 0.42f) / 0.028f;
                if (rc > 0.0f) { l = clamp01(l + 0.45f * rc * ring_sin); if (use_regions) region = 1; }
            }
            if (sweep_sin > 0.0f && body_cov > 0.1f) l = clamp01(l + sweep_sin * expf(-fabsf(hx + 0.34f * hy - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            if (beat_glow > 0.04f && d_total > -0.014f && d_total < 0.085f) {
                float aura = expf(-powf((d_total - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.68f * (raw_py > 0.24f ? bust_fade : 1.0f);
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_total > 0.0f && d_total < 0.34f) {
                float r1 = aura_wave * 0.30f, r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
                float a_val = (expf(-powf((d_total - r1) / 0.018f, 2.0f)) * (1.0f - aura_wave)
                             + expf(-powf((d_total - r2) / 0.018f, 2.0f)) * (1.0f - fmodf(aura_wave + 0.5f, 1.0f)))
                             * clamp01((v_bass * 0.7f + v_beat * 0.6f + v_treb * 0.4f) * sens) * 0.72f;
                if (a_val > l) { l = a_val; h = 0.22f; if (use_regions) region = 1; }
                if (a_val > alpha_cov) alpha_cov = a_val;
            }
            if ((cfg->sparkles || (vs == 2 && v_treb > 0.28f)) && d_total > 0.02f && d_total < 0.26f) {
                float sp_h = hash2((float)i * 0.73f + floorf((float)(t * 0.0045)), (float)j * 0.91f);
                if (sp_h > (vs == 2 ? (0.988f - 0.022f * v_treb * sens) : (0.991f - 0.014f * v_treb * sens))) {
                    float sp_l = clamp01(0.55f + 0.45f * sinf((float)(t * 0.012) + sp_h * 90.0f)) * (0.45f + 0.55f * v_treb);
                    if (sp_l > l) { l = sp_l; h = 0.08f; if (use_regions) region = 1; }
                    if (sp_l > alpha_cov) alpha_cov = sp_l;
                }
            }
            gd_emit_cell(e, row_off, i, row_dst_base, l, h, alpha_cov, region, use_regions, grain);
        }
    }
}

/* ============================================================================
 * COLLECTION 3: COSMIC (30..44 — 15 Celestial, Elemental & Supernatural Icons!)
 *   0: Astral Ghost         1: Oni Guardian Mask     2: Ringed Saturn Entity
 *   3: Crescent Moon        4: Solar Eclipse Crown   5: Ophanim Seraph Rings
 *   6: Ember Flame Wisp     7: Storm Cloud Spirit    8: Crystal Geode Spire
 *   9: Void Singularity    10: Phantom Masquerade   11: Harvest Lantern
 *  12: Arcane Wizard Hat   13: Crowned Jelly Slime  14: Spectral Ember Skull
 * ============================================================================ */
static void render_cosmic_frame(Engine *e, double t, int style) {
    const Config *cfg = &e->cfg;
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
    float breath = 0.008f * sinf((float)(t * 0.0018)) + (vs == 2 ? 0.026f : 0.011f) * v_bass * sens;

    float sway_mul = (vs == 1) ? 1.65f : ((vs == 2) ? 1.35f : ((vs == 3) ? 0.55f : ((vs == 4) ? 0.35f : 1.0f)));
    float roll = e->yaw * 0.135f + 0.015f * sinf((float)(t * 0.00095))
               + sinf(v_ph) * (0.115f * v_lvl + 0.095f * v_beat) * sens * sway_mul
               + purr * 0.065f * sinf((float)(t * 0.0046)) + e->idle_tilt;
    float rcos = cosf(roll), rsin = sinf(roll);
    float hx_off = e->yaw * 0.125f + cosf(v_ph) * 0.035f * v_lvl * sens * sway_mul;
    float hy_off = e->pitch * 0.095f + breath * 0.65f + e->bob_y + 0.016f * sinf((float)(t * 0.0020));
    float gaze_x = e->yaw * 0.055f, gaze_y = e->pitch * 0.040f - e->bob_y * 0.16f;
    float beat_glow = cfg->music_glow ? clamp01((v_beat * (vs == 2 ? 0.72f : 0.48f) + v_bass * 0.24f + v_treb * 0.30f) * sens + purr * 0.22f) : (purr * 0.16f);
    float wink_amt = (t < e->wink_until) ? sinf(clamp01((float)((e->wink_until - t) / 680.0)) * (float)M_PI) : 0.0f;
    float aura_wave = (vs == 4 && v_lvl > 0.04f) ? fmodf(v_ph * 0.28f, 1.0f) : -1.0f;
    float pupil_open = clamp01((e->pupil - 0.175f) / 0.145f + v_beat * 0.24f * sens + purr * 0.16f);
    float ring_age = (float)((t - e->ring_t) / 1180.0);
    float ring_sin = (ring_age > 0.0f && ring_age < 1.0f) ? sinf((float)M_PI * ring_age) : 0.0f;
    float sweep_age = (float)((t - e->sweep_t) / 1300.0);
    float sweep_sin = (sweep_age >= 0.0f && sweep_age < 1.0f) ? sinf((float)M_PI * sweep_age) * 0.48f : 0.0f;
    float halo_pulse = cfg->halo ? (0.18f + 0.08f * sinf((float)(t * 0.0022))) : 0.0f;
    float orbit_a = (float)(t * 0.0020);
    float orb_x = cfg->orbit ? 0.040f * cosf(orbit_a) : 0.0f;
    float orb_y = cfg->orbit ? 0.030f * sinf(orbit_a) : 0.0f;
    float tf = (float)(t * 0.0030);

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float raw_py = (v - 0.50f) * 1.26f; /* extra headroom prevents invisible ceiling/floor clip */
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f * 1.26f;
            float grain = e->grid[row_off + i].grain;

            float rx0 = raw_px, ry0 = raw_py - 0.01f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.01f;

            float hx = px - hx_off * 0.90f, hy = py - hy_off * 0.90f;
            float ix = px - hx_off * 1.18f, iy = py - hy_off * 1.18f;
            float ax = fabsf(hx);

            float d_head = 1.0f, d_acc = 1.0f, d_glow = 1.0f;
            bool single_eye = (style == 5 || style == 3);
            bool dark_core = (style == 4 || style == 9 || style == 12);

            if (style == 0) { /* 0. ASTRAL GHOST */
                float wave = 0.042f * sinf(hx * 19.0f + tf * 1.5f);
                d_head = (hy < -0.02f) ? gd_sd_ellipse(hx, hy + 0.04f, 0.32f, 0.30f)
                                       : cat_smin(gd_sd_ellipse(hx, hy + 0.04f, 0.32f, 0.30f),
                                                  gd_sd_rbox(hx, hy - 0.13f, 0.32f + 0.05f * clamp01((hy - 0.04f) / 0.35f), 0.24f + wave, 0.05f), 0.04f);
                float h_ang = 0.08f * sinf(tf * 0.7f);
                float rhx = hx * cosf(h_ang) + (hy + 0.37f) * sinf(h_ang);
                float rhy = -hx * sinf(h_ang) + (hy + 0.37f) * cosf(h_ang);
                d_glow = fminf(fabsf(hypotf(rhx / 0.25f, rhy / 0.055f) - 1.0f) * 0.075f - 0.013f,
                               hypotf(ax - 0.45f, hy + 0.06f * sinf(tf + (hx > 0 ? 0.0f : 3.14f))) - 0.024f);
            } else if (style == 1) { /* 1. ONI GUARDIAN MASK */
                float w_oni = 0.34f + 0.06f * expf(-powf((hy - 0.04f) / 0.12f, 2.0f)) - 0.14f * clamp01((hy - 0.06f) / 0.24f);
                d_head = cat_smin(cat_smin(gd_sd_ellipse(hx, hy - 0.01f, fmaxf(0.16f, w_oni), 0.28f),
                                           cat_sd_triangle(ax, hy, 0.20f, -0.02f, 0.42f, 0.05f, 0.22f, 0.18f) - 0.020f, 0.035f),
                                  gd_sd_capsule(ax, hy, 0.05f, -0.08f, 0.28f, -0.17f, 0.036f), 0.025f);
                d_acc = cat_smin(gd_sd_capsule(ax, hy, 0.15f, -0.21f, 0.34f, -0.34f, 0.048f),
                                 gd_sd_capsule(ax, hy, 0.34f, -0.34f, 0.29f, -0.46f, 0.026f), 0.025f);
                d_glow = fminf((fabsf(hx) * 1.5f + fabsf(hy + 0.18f)) - 0.064f, hypotf(ax - 0.29f, hy + 0.46f) - 0.030f);
            } else if (style == 2) { /* 2. RINGED SATURN ENTITY */
                d_head = hypotf(hx, hy) - 0.295f;
                /* Sweeping tilted planetary ring + orbiting moon! */
                float ca = cosf(-0.28f), sa = sinf(-0.28f);
                float rrx = hx * ca + hy * sa, rry = -hx * sa + hy * ca;
                float ring = fabsf(hypotf(rrx / 0.56f, rry / 0.125f) - 1.0f) * 0.14f - 0.022f;
                /* Ring passes behind upper half of planet, in front of lower half! */
                if (rry < 0.0f && d_head < 0.02f) ring = 1.0f;
                float mx = 0.48f * cosf(tf * 0.5f), my = -0.28f + 0.08f * sinf(tf * 0.5f);
                d_glow = fminf(ring, hypotf(hx - mx, hy - my) - 0.044f);
            } else if (style == 3) { /* 3. CRESCENT MOON SPIRIT */
                float m_out = hypotf(hx + 0.05f, hy) - 0.365f;
                float m_cut = hypotf(hx - 0.16f, hy + 0.05f) - 0.275f;
                d_head = fmaxf(m_out, -m_cut);
                /* Floating 4-point star nestled inside the crescent! */
                float sx_c = hx - 0.20f, sy_c = hy + 0.05f + 0.018f * sinf(tf);
                float star = fminf(gd_sd_rbox(sx_c, sy_c, 0.095f, 0.018f, 0.008f),
                                   gd_sd_rbox(sx_c, sy_c, 0.018f, 0.095f, 0.008f));
                d_glow = star;
            } else if (style == 4) { /* 4. SOLAR ECLIPSE CROWN */
                float rad = hypotf(hx, hy), ang = atan2f(hy, hx);
                float rays = 0.075f * (0.5f + 0.5f * sinf(ang * 12.0f + tf * 0.6f)) * (1.0f + 0.4f * v_beat * sens);
                d_head = rad - 0.285f;
                d_glow = fmaxf(rad - (0.375f + rays), -(rad - 0.265f));
            } else if (style == 5) { /* 5. OPHANIM SERAPH (BIBLICAL RINGS + WINGS + RADIANT EYE) */
                float c1 = cosf(0.45f + tf * 0.35f), s1 = sinf(0.45f + tf * 0.35f);
                float rx1 = hx * c1 + hy * s1, ry1 = -hx * s1 + hy * c1;
                float rx2 = hx * c1 - hy * s1, ry2 = hx * s1 + hy * c1;
                float ring1 = fabsf(hypotf(rx1 / 0.44f, ry1 / 0.18f) - 1.0f) * 0.20f - 0.022f;
                float ring2 = fabsf(hypotf(rx2 / 0.44f, ry2 / 0.18f) - 1.0f) * 0.20f - 0.022f;
                float ring3 = fabsf(hypotf(hx, hy) - 0.275f) - 0.020f;
                d_glow = fminf(fminf(ring1, ring2), ring3);
                /* Twin graceful feathered wings */
                float w1 = cat_sd_triangle(ax, hy, 0.26f, -0.02f, 0.62f, -0.34f, 0.48f, 0.06f) - 0.018f;
                float w2 = cat_sd_triangle(ax, hy, 0.26f,  0.08f, 0.58f,  0.04f, 0.42f, 0.26f) - 0.016f;
                d_acc = fminf(w1, w2);
                d_head = hypotf(hx, hy) - 0.185f;
            } else if (style == 6) { /* 6. EMBER FLAME WISP */
                float flick = 0.032f * sinf(hy * 14.0f - tf * 2.4f) * clamp01((-hy + 0.15f) / 0.45f);
                float w_f = 0.34f * smoothf((0.46f + hy) / 0.68f) + 0.04f;
                float main_f = gd_sd_ellipse(hx - flick, hy - 0.08f, fmaxf(0.06f, w_f), 0.36f);
                float tip_c = cat_sd_triangle(hx - flick, hy, -0.22f, -0.02f, 0.22f, -0.02f, 0.0f, -0.46f - v_beat * 0.06f) - 0.025f;
                float side_f = cat_sd_triangle(ax, hy, 0.14f, 0.18f, 0.40f, 0.14f, 0.30f + flick * 0.6f, -0.26f) - 0.018f;
                d_head = cat_smin(cat_smin(main_f, tip_c, 0.05f), side_f, 0.04f);
                d_glow = hypotf(ax - 0.36f, hy + 0.32f + 0.04f * sinf(tf * 1.8f + (hx > 0 ? 0.0f : 2.1f))) - 0.024f;
            } else if (style == 7) { /* 7. STORM CLOUD SPIRIT */
                float p0 = gd_sd_ellipse(hx, hy + 0.03f, 0.36f, 0.19f);
                float p1 = hypotf(ax - 0.26f, hy - 0.04f) - 0.17f;
                float p2 = hypotf(ax - 0.16f, hy + 0.15f) - 0.16f;
                float p3 = hypotf(hx, hy + 0.21f) - 0.16f;
                d_head = cat_smin(fminf(p0, p1), fminf(p2, p3), 0.04f);
                /* Glowing animated zig-zag lightning bolt underneath! */
                float b1 = gd_sd_capsule(hx, hy,  0.02f, 0.20f, -0.06f, 0.33f, 0.022f);
                float b2 = gd_sd_capsule(hx, hy, -0.06f, 0.33f,  0.05f, 0.34f, 0.020f);
                float b3 = gd_sd_capsule(hx, hy,  0.05f, 0.34f, -0.03f, 0.46f, 0.018f);
                d_glow = fminf(fminf(b1, b2), b3);
            } else if (style == 8) { /* 8. CRYSTAL GEODE SPIRE */
                float c_mid = fmaxf(gd_sd_rbox(hx, hy - 0.02f, 0.22f, 0.30f, 0.02f), (fabsf(hx) * 1.15f + (hy + 0.44f) * -0.55f) - 0.26f);
                float tip_m = cat_sd_triangle(hx, hy, -0.22f, -0.24f, 0.22f, -0.24f, 0.0f, -0.46f);
                float sp_l  = cat_sd_triangle(ax, hy, 0.16f, 0.26f, 0.42f, 0.14f, 0.44f, -0.34f) - 0.015f;
                float base  = cat_sd_triangle(hx, hy, -0.34f, 0.24f, 0.34f, 0.24f, 0.0f, 0.43f);
                d_head = fminf(fminf(fminf(c_mid, tip_m), sp_l), base);
                d_glow = hypotf(ax - 0.44f, hy + 0.34f) - 0.026f;
            } else if (style == 9) { /* 9. VOID BLACK HOLE SINGULARITY */
                float rad = hypotf(hx, hy), ang = atan2f(hy, hx);
                d_head = rad - 0.245f;
                float disk = fabsf(hypotf(hx / 0.56f, hy / 0.165f) - 1.0f) * 0.18f - 0.032f;
                float photon = fabsf(rad - 0.265f) - 0.022f;
                float swirl = 0.5f + 0.5f * sinf(ang * 3.0f - rad * 18.0f + tf * 1.4f);
                d_glow = fminf(disk + (1.0f - swirl) * 0.016f, photon);
            } else if (style == 10) { /* 10. PHANTOM MASQUERADE MASK */
                float base = gd_sd_ellipse(hx, hy, 0.36f, 0.23f);
                float wing = cat_sd_triangle(ax, hy, 0.22f, -0.14f, 0.56f, -0.32f, 0.40f, 0.10f) - 0.022f;
                float chin = cat_sd_triangle(hx, hy, -0.26f, 0.12f, 0.26f, 0.12f, 0.0f, 0.34f) - 0.025f;
                d_head = cat_smin(fminf(base, wing), chin, 0.035f);
                d_glow = fminf(gd_sd_capsule(ax, hy, 0.0f, -0.22f, 0.18f, -0.14f, 0.012f),
                               (fabsf(hx) * 1.6f + fabsf(hy + 0.20f)) - 0.056f);
            } else if (style == 11) { /* 11. HARVEST LANTERN (JACK-O'-LANTERN) */
                float p_mid = gd_sd_ellipse(hx, hy - 0.04f, 0.24f, 0.295f);
                float p_sid = gd_sd_ellipse(ax - 0.17f, hy - 0.04f, 0.22f, 0.275f);
                d_head = cat_smin(p_mid, p_sid, 0.04f);
                d_acc = cat_smin(gd_sd_capsule(hx, hy, 0.0f, -0.30f, 0.05f, -0.43f, 0.036f),
                                 gd_sd_capsule(hx, hy, 0.05f, -0.43f, 0.14f, -0.41f, 0.024f), 0.02f);
            } else if (style == 12) { /* 12. ARCANE WIZARD HAT SPIRIT */
                /* Crooked tall pointed mage hat + wide sweeping brim + dark shadowed face below! */
                float brim = gd_sd_ellipse(hx, hy + 0.04f, 0.54f, 0.115f);
                float cone = cat_sd_triangle(hx, hy, -0.27f, -0.02f, 0.27f, -0.02f, 0.08f, -0.47f) - 0.022f;
                float tip  = gd_sd_capsule(hx, hy, 0.06f, -0.45f, 0.24f, -0.38f, 0.032f);
                d_acc = cat_smin(cat_smin(brim, cone, 0.035f), tip, 0.025f);
                d_glow = gd_sd_rbox(hx, hy + 0.08f, 0.27f, 0.032f, 0.012f); /* Glowing hat band! */
                d_head = gd_sd_ellipse(hx, hy - 0.13f, 0.28f, 0.21f);      /* Shadowed face under brim */
            } else if (style == 13) { /* 13. CROWNED JELLY SLIME */
                float squish = 1.0f + 0.08f * sinf(tf * 1.4f) + 0.10f * v_beat * sens;
                float w_sl = (0.34f + 0.12f * clamp01((hy + 0.14f) / 0.48f)) * squish;
                d_head = gd_sd_ellipse(hx, hy - 0.08f, w_sl, 0.28f / squish);
                /* Tiny floating golden crown overhead */
                float cb = gd_sd_rbox(hx, hy + 0.28f, 0.15f, 0.042f, 0.012f);
                float cp1 = cat_sd_triangle(hx, hy, -0.15f, -0.28f, -0.12f, -0.42f, -0.04f, -0.28f);
                float cp2 = cat_sd_triangle(hx, hy, -0.06f, -0.28f,  0.00f, -0.45f,  0.06f, -0.28f);
                float cp3 = cat_sd_triangle(hx, hy,  0.04f, -0.28f,  0.12f, -0.42f,  0.15f, -0.28f);
                d_glow = fminf(fminf(cb, cp1), fminf(cp2, cp3));
            } else { /* 14. SPECTRAL EMBER SKULL */
                float cr = gd_sd_ellipse(hx, hy + 0.05f, 0.34f, 0.285f);
                float jaw = gd_sd_rbox(hx, hy - 0.19f, 0.20f, 0.145f, 0.055f);
                d_head = cat_smin(cr, jaw, 0.04f);
                /* Forehead rune crack + floating side embers */
                d_glow = fminf(gd_sd_capsule(hx, hy, 0.0f, -0.28f, 0.04f, -0.16f, 0.011f),
                               hypotf(ax - 0.44f, hy + 0.10f * sinf(tf + (hx > 0 ? 0.0f : 3.14f))) - 0.026f);
            }

            float d_body = fminf(fminf(d_head, d_acc), d_glow);
            float body_cov = smoothf((0.016f - d_body) / 0.028f);

            float l = 0.0f, h = 0.50f, alpha_cov = body_cov;
            int region = 0;

            if (body_cov > 0.005f) {
                float r2 = clamp01((hx * hx + hy * hy) / 0.26f);
                float nz = sqrtf(1.0f - r2 * 0.70f);
                float base_l = clamp01(0.32f + 0.58f * nz + 0.18f * (-hy + 0.12f));
                float rim_g = expf(-powf(fmaxf(0.0f, -d_body) / 0.042f, 2.0f)) * (0.18f + beat_glow * 0.48f);
                base_l = clamp01(base_l + rim_g);
                h = clamp01(0.24f + 0.32f * (1.0f - nz) - 0.24f * rim_g);

                if (dark_core && d_head < d_acc && d_head < d_glow) {
                    /* Dark eclipse / black hole / shadowed wizard face so glowing eyes POP dramatically! */
                    base_l = clamp01(0.10f + 0.14f * rim_g);
                    h = 0.65f;
                }
                if (style == 0) base_l = clamp01((base_l + 0.16f) * (1.0f - 0.40f * smoothf((hy - 0.14f) / 0.26f)));
                else if (style == 6) {
                    /* Flame core glows intensely brighter near bottom-center */
                    float fcore = smoothf(1.0f - hypotf(hx / 0.24f, (hy - 0.12f) / 0.24f));
                    base_l = clamp01(base_l + 0.34f * fcore);
                    if (fcore > 0.4f && use_regions) region = 1;
                } else if (style == 8) {
                    /* Sharp crystal facet shading */
                    base_l = clamp01(base_l * ((hx > 0.0f) ? 1.15f : 0.78f) + (fabsf(hx) < 0.015f ? 0.32f : 0.0f));
                } else if (style == 11) {
                    /* Pumpkin vertical ribs */
                    base_l *= (0.76f + 0.24f * fabsf(cosf(hx * 16.0f)));
                } else if (style == 13) {
                    /* Slime glossy specular drop highlight */
                    float gloss = expf(-((hx + 0.14f)*(hx + 0.14f) + (hy + 0.06f)*(hy + 0.06f)) * 75.0f);
                    base_l = clamp01(base_l + 0.42f * gloss);
                    if (gloss > 0.45f && use_regions) region = 2;
                }

                if (d_acc < d_head && d_acc < d_glow) {
                    base_l = clamp01(base_l * 0.92f + 0.16f);
                    if (use_regions) region = (style == 12) ? 0 : 2;
                }
                if (d_glow < 0.014f) {
                    float gc = smoothf((0.012f - d_glow) / 0.020f);
                    base_l = mixf(base_l, clamp01(0.86f + 0.14f * beat_glow), gc);
                    if (gc > 0.30f && use_regions) region = 1;
                    h = mixf(h, 0.08f, gc);
                }

                l = base_l * body_cov;

                /* SPECIAL FACIAL DETAILS (ONI FANGS, LANTERN GRIN, SKULL TEETH & NOSE) */
                if (style == 1) {
                    if (hy > 0.13f && hy < 0.23f && ax < 0.16f) l *= (1.0f - 0.72f * expf(-powf((hy - (0.175f + 0.022f * (ax / 0.16f))) / 0.010f, 2.0f)));
                    if (cat_sd_triangle(ax, hy, 0.065f, 0.185f, 0.125f, 0.185f, 0.095f, 0.105f) < 0.0f) { l = 0.95f; if (use_regions) region = 2; }
                } else if (style == 11) {
                    /* Jagged carved blazing Jack-o'-Lantern grin! */
                    float zig = 0.026f * sinf(hx * 38.0f);
                    if (ax < 0.22f && fabsf(hy - (0.155f + zig - 0.03f * (ax / 0.22f))) < 0.024f) {
                        l = clamp01(0.92f + 0.08f * beat_glow); h = 0.06f; if (use_regions) region = 1;
                    }
                } else if (style == 14) {
                    /* Spectral skull inverted-heart nasal cavity + stylized teeth bars */
                    if (cat_sd_triangle(hx, hy, -0.040f, 0.125f, 0.040f, 0.125f, 0.0f, 0.055f) < 0.0f) l = 0.06f;
                    if (hy > 0.185f && hy < 0.285f && ax < 0.145f && fabsf(fmodf(ax + 0.022f, 0.052f) - 0.026f) < 0.010f) l = 0.10f;
                }

                /* EXPRESSIVE COSMIC EYES */
                if (single_eye) {
                    if (style == 3) {
                        /* CRESCENT MOON SPIRIT: Single serene luminous eye nestled on the moon curve */
                        gd_shade_eye(e, ix + 0.215f, iy - 0.015f, 0.088f, 0.084f * (1.0f - 0.30f * squint), 0.52f,
                                     gaze_x, gaze_y, shut, happy, pupil_open, 2,
                                     beat_glow, halo_pulse, ring_sin, ring_age, orb_x, orb_y, grain, &l, &h, &region, use_regions);
                    } else {
                        /* OPHANIM SERAPH: Giant radiant central all-seeing eye */
                        gd_shade_eye(e, ix, iy, 0.155f, 0.125f * (1.0f - 0.30f * squint), 0.56f,
                                     gaze_x, gaze_y, shut, happy, pupil_open, 2,
                                     beat_glow, halo_pulse, ring_sin, ring_age, orb_x, orb_y, grain, &l, &h, &region, use_regions);
                    }
                } else {
                    float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                    float sep = (style == 3) ? 0.095f : ((style == 12) ? 0.115f : 0.140f);
                    float ey0 = (style == 12) ? 0.105f : ((style == 13) ? 0.065f : ((style == 6) ? 0.085f : -0.010f));
                    float ex_c = (style == 3) ? (-0.165f + side * sep) : (side * sep);
                    float tilt_k = (style == 1 || style == 10 || style == 11) ? 0.22f : ((style == 4 || style == 9 || style == 14) ? 0.12f : 0.03f);
                    float ex_l = ix - ex_c, ey_l = iy - ey0;
                    float tc = sqrtf(1.0f - tilt_k * tilt_k), ts = tilt_k * side;
                    float rx = ex_l * tc + ey_l * ts, ry = -ex_l * ts + ey_l * tc;

                    float ew = (style == 3) ? 0.072f : ((style == 12) ? 0.084f : 0.102f);
                    float eh = ((style == 1 || style == 10) ? 0.068f : ((style == 3) ? 0.066f : 0.094f)) * (1.0f - 0.34f * squint) * (1.0f + breath);
                    float eye_shut = ((side > 0.0f && e->wink_side == 1) || (side < 0.0f && e->wink_side == 0)) ? fmaxf(shut, wink_amt) : shut;
                    int psty = (style == 1 || style == 11) ? 1 : ((style == 0 || style == 2 || style == 3 || style == 13) ? 2 : 0);
                    gd_shade_eye(e, rx, ry, ew, eh, (style == 0 || style == 7 || style == 13) ? 0.50f : 0.64f,
                                 gaze_x, gaze_y, eye_shut, happy, pupil_open, psty,
                                 beat_glow, halo_pulse, ring_sin, ring_age, orb_x, orb_y, grain, &l, &h, &region, use_regions);
                }
            }

            if (sweep_sin > 0.0f && body_cov > 0.1f) l = clamp01(l + sweep_sin * expf(-fabsf(hx + 0.34f * hy - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            if (beat_glow > 0.04f && d_body > -0.015f && d_body < 0.085f) {
                float aura = expf(-powf((d_body - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.68f;
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_body > 0.0f && d_body < 0.34f) {
                float r1 = aura_wave * 0.30f, r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
                float a_val = (expf(-powf((d_body - r1) / 0.018f, 2.0f)) * (1.0f - aura_wave)
                             + expf(-powf((d_body - r2) / 0.018f, 2.0f)) * (1.0f - fmodf(aura_wave + 0.5f, 1.0f)))
                             * clamp01((v_bass * 0.7f + v_beat * 0.6f + v_treb * 0.4f) * sens) * 0.72f;
                if (a_val > l) { l = a_val; h = 0.22f; if (use_regions) region = 1; }
                if (a_val > alpha_cov) alpha_cov = a_val;
            }
            if ((cfg->sparkles || (vs == 2 && v_treb > 0.28f)) && d_body > 0.02f && d_body < 0.26f) {
                float sp_h = hash2((float)i * 0.73f + floorf((float)(t * 0.0045)), (float)j * 0.91f);
                if (sp_h > (vs == 2 ? (0.988f - 0.022f * v_treb * sens) : (0.991f - 0.014f * v_treb * sens))) {
                    float sp_l = clamp01(0.55f + 0.45f * sinf((float)(t * 0.012) + sp_h * 90.0f)) * (0.45f + 0.55f * v_treb);
                    if (sp_l > l) { l = sp_l; h = 0.08f; if (use_regions) region = 1; }
                    if (sp_l > alpha_cov) alpha_cov = sp_l;
                }
            }
            gd_emit_cell(e, row_off, i, row_dst_base, l, h, alpha_cov, region, use_regions, grain);
        }
    }
}

#endif /* GLIMDESK_COLLECTIONS_H */
