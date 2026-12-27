/*
 * GazeDesk Built-in Character Collections — Mecha (10..19) & Mythic (20..29)
 * Pure C11 procedural SDF + ASCII tile-atlas renderers sharing the core Engine animation,
 * cursor gaze, standing animations (idle_anim), 3-band music reactivity, and palette system.
 */

#ifndef GAZEDESK_COLLECTIONS_H
#define GAZEDESK_COLLECTIONS_H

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

/* ============================================================================
 * COLLECTION 2: MECHA (10..19)
 *   0: Unit-01 Android       1: Retro CRT Bot       2: Pulse DJ Synth-Bot
 *   3: Nova AI Core (Orb)    4: Aegis V-Fin Helm    5: Kitsune-X Cyber
 *   6: Sentinel Drone        7: Pocket Byte Bot     8: Valkyrie Winged Helm
 *   9: Phantom Stealth Visor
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
    float gaze_x = e->yaw * 0.055f;
    float gaze_y = e->pitch * 0.040f - e->bob_y * 0.14f;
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

    for (int j = 0; j < ROWS; j++) {
        float v = ((float)j + 0.5f) / (float)ROWS;
        float raw_py = v - 0.50f;
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f;
            float grain = e->grid[row_off + i].grain;

            /* Subtle collar/shoulder base (except Nova floating orb) */
            float bx = raw_px - hx_off * 0.26f;
            float by = raw_py - 0.36f - breath * 0.7f - e->bob_y * 0.22f;
            float d_bust = (style == 3) ? 1.0f : gd_sd_rbox(bx, by - 0.11f, (style == 4 || style == 6) ? 0.38f : 0.30f, 0.19f, 0.08f);
            float bust_fade = 1.0f - smoothf((raw_py - 0.31f) / 0.19f);

            float rx0 = raw_px, ry0 = raw_py - 0.01f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.01f;

            float hx = px - hx_off * 0.90f;
            float hy = py - hy_off * 0.90f;
            float ix = px - hx_off * 1.18f;
            float iy = py - hy_off * 1.16f;
            float ax = fabsf(hx);

            float d_head = 1.0f, d_acc = 1.0f, d_glow = 1.0f, d_visor = 1.0f;

            if (style == 0) {
                /* 0. UNIT-01 ANDROID: Sleek sculpted hex helmet + ear pods + forehead crystal */
                float top = gd_sd_rbox(hx, hy + 0.02f, 0.33f - 0.08f * clamp01((hy - 0.04f) / 0.32f), 0.28f, 0.11f);
                float chin = gd_sd_rbox(hx, hy - 0.18f, 0.19f, 0.13f, 0.06f);
                d_head = cat_smin(top, chin, 0.05f);
                float pod = gd_sd_rbox(ax - 0.355f, hy + 0.01f, 0.052f, 0.125f, 0.028f);
                float fin = gd_sd_capsule(ax, hy, 0.365f, -0.05f, 0.395f, -0.26f - ant_bounce * 0.4f, 0.014f);
                d_acc = fminf(pod, fin);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.275f, 0.092f, 0.036f);
                d_glow = gd_sd_rbox(hx, hy + 0.20f, 0.045f, 0.020f, 0.008f);
            } else if (style == 1) {
                /* 1. RETRO CRT BOT: Classic rounded monitor + twin rabbit-ear antennas */
                d_head = gd_sd_rbox(hx, hy - 0.02f, 0.39f, 0.275f, 0.085f);
                float stem = gd_sd_capsule(ax, hy, 0.11f, -0.28f, 0.24f, -0.44f - ant_bounce * 0.5f, 0.014f);
                float orb  = hypotf(ax - 0.24f, hy + 0.44f + ant_bounce * 0.5f) - 0.036f;
                float knob = gd_sd_rbox(ax - 0.41f, hy - 0.02f, 0.032f, 0.095f, 0.016f);
                d_acc = fminf(stem, knob);
                d_glow = orb;
                d_visor = gd_sd_rbox(ix, iy - 0.02f, 0.325f, 0.215f, 0.058f);
            } else if (style == 2) {
                /* 2. PULSE DJ SYNTH-BOT: Sleek dome + glowing studio headphones + wide wrap visor */
                d_head = gd_sd_ellipse(hx, hy - 0.02f, 0.34f, 0.30f);
                float band_r = fabsf(hypotf(hx / 0.405f, (hy + 0.02f) / 0.375f) - 1.0f) * 0.36f - 0.024f;
                if (hy > 0.04f) band_r = 1.0f;
                float cup = gd_sd_rbox(ax - 0.395f, hy - 0.01f, 0.068f, 0.145f, 0.042f);
                d_acc = fminf(band_r, cup);
                d_glow = gd_sd_rbox(ax - 0.435f, hy - 0.01f, 0.020f, 0.105f, 0.012f);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.31f, 0.105f, 0.075f);
            } else if (style == 3) {
                /* 3. NOVA AI CORE: Floating spherical drone + twin tilted orbital gyro rings */
                d_head = hypotf(hx, hy) - 0.285f;
                float ang1 = 0.34f + 0.12f * sinf((float)(t * 0.0014));
                float c1 = cosf(ang1), s1 = sinf(ang1);
                float rx1 = hx * c1 + hy * s1, ry1 = -hx * s1 + hy * c1;
                float ring1 = fabsf(hypotf(rx1 / 0.47f, ry1 / 0.16f) - 1.0f) * 0.17f - 0.014f;
                float rx2 = hx * c1 - hy * s1, ry2 = hx * s1 + hy * c1;
                float ring2 = fabsf(hypotf(rx2 / 0.45f, ry2 / 0.15f) - 1.0f) * 0.16f - 0.012f;
                d_glow = fminf(ring1, ring2);
                /* Four armored winglet fins around sphere */
                float fin = gd_sd_rbox(ax - 0.32f, hy, 0.045f, 0.075f, 0.020f);
                d_acc = fin;
                d_visor = hypotf(ix, iy) - 0.175f;
            } else if (style == 4) {
                /* 4. AEGIS GUNDAM HELM: Angular mecha warrior + iconic sweeping V-fin crest */
                float cr = gd_sd_rbox(hx, hy + 0.03f, 0.33f, 0.24f, 0.06f);
                float jaw = cat_sd_triangle(ax, hy, 0.0f, 0.34f, 0.28f, 0.12f, 0.0f, 0.08f) - 0.02f;
                d_head = cat_smin(cr, jaw, 0.03f);
                float vfin = gd_sd_capsule(ax, hy, 0.02f, -0.15f, 0.44f, -0.37f - ant_bounce * 0.4f, 0.022f);
                float vfin2 = gd_sd_capsule(ax, hy, 0.03f, -0.18f, 0.27f, -0.39f - ant_bounce * 0.4f, 0.015f);
                float crest = gd_sd_rbox(hx, hy + 0.24f, 0.048f, 0.105f, 0.015f);
                d_glow = fminf(vfin, vfin2);
                d_acc = fminf(crest, gd_sd_rbox(ax - 0.35f, hy + 0.02f, 0.045f, 0.12f, 0.016f));
                d_visor = gd_sd_rbox(ix, iy + 0.02f, 0.27f, 0.072f, 0.020f);
            } else if (style == 5) {
                /* 5. KITSUNE-X CYBER: Faceted cyber-fox android with tall segmented antenna-ears */
                float w = 0.36f + 0.06f * expf(-powf((hy - 0.05f) / 0.14f, 2.0f)) - 0.18f * clamp01((hy - 0.06f) / 0.28f);
                d_head = gd_sd_ellipse(hx, hy - 0.01f, fmaxf(0.14f, w), 0.29f);
                float ear = cat_sd_triangle(ax, hy, 0.11f, -0.20f, 0.33f, -0.06f, 0.37f, -0.45f - ant_bounce * 0.5f) - 0.012f;
                d_acc = ear;
                /* Glowing cyber-ear inner core + cheek energy lines */
                float iear = cat_sd_triangle(ax, hy, 0.17f, -0.22f, 0.29f, -0.12f, 0.33f, -0.37f - ant_bounce * 0.5f);
                float ch_line = gd_sd_capsule(ax, hy, 0.22f, 0.12f, 0.44f, 0.08f, 0.010f);
                d_glow = fminf(iear, ch_line);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.28f, 0.088f, 0.032f);
            } else if (style == 6) {
                /* 6. SENTINEL STEALTH DRONE: Wide diamond stealth fuselage + swept radar wings */
                float d1 = cat_sd_triangle(ax, hy, 0.0f, -0.30f, 0.44f, -0.02f, 0.0f, 0.29f) - 0.045f;
                d_head = d1;
                float wing1 = cat_sd_triangle(ax, hy, 0.34f, -0.06f, 0.58f, -0.24f - ant_bounce * 0.3f, 0.48f, 0.10f) - 0.012f;
                float wing2 = gd_sd_capsule(ax, hy, 0.32f, 0.12f, 0.50f, 0.24f, 0.016f);
                d_acc = fminf(wing1, wing2);
                d_glow = gd_sd_capsule(ax, hy, 0.04f, -0.21f, 0.20f, -0.15f, 0.011f);
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.31f, 0.068f, 0.022f);
            } else if (style == 7) {
                /* 7. POCKET BYTE BOT: Compact cute rounded cube + bouncy center beacon antenna */
                d_head = gd_sd_rbox(hx, hy - 0.04f, 0.335f, 0.27f, 0.115f);
                float stem = gd_sd_capsule(hx, hy, 0.0f, -0.30f, sinf((float)(t * 0.004)) * 0.04f, -0.43f - ant_bounce * 0.6f, 0.015f);
                float bulb = hypotf(hx - sinf((float)(t * 0.004)) * 0.04f, hy + 0.44f + ant_bounce * 0.6f) - 0.045f;
                float side_ear = gd_sd_rbox(ax - 0.355f, hy - 0.04f, 0.036f, 0.088f, 0.022f);
                d_acc = fminf(stem, side_ear);
                d_glow = bulb;
                d_visor = gd_sd_rbox(ix, iy - 0.04f, 0.275f, 0.205f, 0.075f);
            } else if (style == 8) {
                /* 8. VALKYRIE WINGED HELM: Regal cyber-helm + sweeping twin winged ear-crests */
                float cr = gd_sd_ellipse(hx, hy + 0.01f, 0.30f, 0.29f);
                float jaw = gd_sd_rbox(hx, hy - 0.15f, 0.20f, 0.15f, 0.065f);
                d_head = cat_smin(cr, jaw, 0.05f);
                float w1 = cat_sd_triangle(ax, hy, 0.26f, -0.02f, 0.56f, -0.38f - ant_bounce * 0.5f, 0.40f, -0.02f) - 0.014f;
                float w2 = cat_sd_triangle(ax, hy, 0.28f, 0.06f, 0.54f, -0.16f - ant_bounce * 0.3f, 0.44f, 0.12f) - 0.012f;
                d_acc = fminf(w1, w2);
                /* Forehead crown diamond */
                float dia = (fabsf(hx) * 1.4f + fabsf(hy + 0.19f) * 1.0f) - 0.072f;
                d_glow = dia;
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.255f, 0.084f, 0.034f);
            } else {
                /* 9. PHANTOM STEALTH VISOR: Hooded cyber-cowl + sharp jaw respirator vents */
                float hood = gd_sd_ellipse(hx, hy + 0.02f, 0.36f, 0.33f);
                float cowl = cat_sd_triangle(ax, hy, 0.0f, -0.39f, 0.37f, -0.08f, 0.30f, 0.28f) - 0.035f;
                d_head = cat_smin(hood, cowl, 0.05f);
                float jaw = gd_sd_rbox(hx, hy - 0.19f, 0.185f, 0.135f, 0.045f);
                d_acc = jaw;
                /* Forehead HUD chevrons */
                float chv = gd_sd_capsule(ax, hy, 0.0f, -0.24f, 0.14f, -0.18f, 0.010f);
                d_glow = chv;
                d_visor = gd_sd_rbox(ix, iy + 0.01f, 0.265f, 0.092f, 0.035f);
            }

            float d_body = fminf(fminf(d_head, d_acc), d_glow);
            float d_total = fminf(d_body, d_bust);
            float head_cov = smoothf((0.014f - d_body) / 0.026f);
            float bust_cov = smoothf((0.012f - d_bust) / 0.024f) * bust_fade;
            float body_cov = fmaxf(head_cov, bust_cov);

            float l = 0.0f, h = 0.55f, alpha_cov = body_cov;
            int region = 0;

            if (body_cov > 0.005f) {
                /* Crisp brushed-metal / cyber-armor 3D bevel lighting */
                float r2 = clamp01((hx * hx + hy * hy) / 0.24f);
                float nz = sqrtf(1.0f - r2 * 0.72f);
                float key = clamp01(0.28f + 0.58f * nz + 0.22f * (-hy + 0.10f) + 0.12f * (-hx));
                float spec_band = expf(-powf((hx * 0.65f + hy * 0.95f + 0.14f) / 0.09f, 2.0f)) * 0.26f;
                float edge_bevel = expf(-powf(fabsf(d_head) / 0.022f, 2.0f)) * 0.34f;
                float panel_seam = (fabsf(ax - 0.22f) < 0.0065f && hy > -0.22f && hy < 0.22f && d_visor > 0.012f) ? 0.22f : 0.0f;
                float scan_shimmer = expf(-powf((hy - scan_y) / 0.032f, 2.0f)) * 0.16f;
                float rim_g = expf(-powf(fmaxf(0.0f, -d_body) / 0.035f, 2.0f)) * (0.20f + beat_glow * 0.50f);

                float base_l = clamp01((key + spec_band + edge_bevel - panel_seam + scan_shimmer + rim_g) * (0.94f + 0.06f * grain));
                h = clamp01(0.32f + 0.30f * (1.0f - nz) - 0.22f * spec_band - 0.25f * rim_g);

                /* Secondary armor trim (acc) */
                if (d_acc < d_head && d_acc < d_glow) {
                    base_l = clamp01(base_l * 0.88f + 0.16f);
                    if (use_regions) region = 2;
                    h = 0.26f;
                }
                /* Luminous energy elements (antennas, V-fins, orbital rings, DJ glow) */
                if (d_glow < 0.012f) {
                    float g_cov = smoothf((0.010f - d_glow) / 0.018f);
                    float gl = clamp01(0.76f + 0.20f * pulse_t + beat_glow * 0.26f);
                    base_l = mixf(base_l, gl, g_cov);
                    if (g_cov > 0.35f && use_regions) region = 1;
                    h = mixf(h, 0.10f, g_cov);
                }

                /* Chin vents / armor grille below visor on mechanical helmets */
                if (head_cov > 0.2f && d_visor > 0.012f && hy > 0.11f && hy < 0.27f && ax < 0.17f) {
                    if (style == 0 || style == 4 || style == 8 || style == 9) {
                        float vent = sinf((hy - 0.11f) * 145.0f);
                        if (vent > 0.35f) {
                            base_l = (style == 9) ? clamp01(0.58f + beat_glow * 0.34f) : (base_l * 0.38f);
                            if (style == 9 && use_regions) region = 1;
                        }
                    }
                }

                l = base_l * body_cov;

                /* DARK GLASS VISOR / CRT SCREEN INTERIOR */
                if (d_visor < 0.016f && head_cov > 0.15f) {
                    float v_in = smoothf((-d_visor) / 0.014f);
                    float v_rim = expf(-powf(d_visor / 0.013f, 2.0f));
                    float scanl = 0.84f + 0.16f * sinf((float)j * 3.14159f);
                    float screen_l = (0.11f + 0.08f * expf(-powf((ix + 0.10f) / 0.22f, 2.0f)) + 0.06f * beat_glow) * scanl;
                    l = mixf(l, screen_l, v_in * 0.92f);
                    if (v_rim > 0.35f) {
                        l = fmaxf(l, clamp01(0.58f + 0.32f * beat_glow) * v_rim);
                        if (use_regions) region = 1;
                        h = 0.14f;
                    }

                    /* LIVE MUSIC EQUALIZER / WAVEFORM MOUTH INSIDE CRT / DJ / BYTE SCREENS */
                    if ((style == 1 || style == 2 || style == 7) && v_in > 0.45f) {
                        float eq_y = (style == 2) ? 0.01f : 0.115f;
                        float eq_w = (style == 2) ? 0.285f : 0.155f;
                        float eq_x = ix;
                        if (style == 2 ? (fabsf(eq_x) > 0.205f && fabsf(eq_x) < eq_w) : (fabsf(eq_x) < eq_w)) {
                            int bar = (int)floorf((eq_x + eq_w) / (2.0f * eq_w) * 9.0f);
                            float bar_f = fmodf((eq_x + eq_w) / (2.0f * eq_w) * 9.0f, 1.0f);
                            if (bar_f > 0.22f && bar_f < 0.78f) {
                                float amp = 0.014f + 0.046f * clamp01(
                                    (bar % 3 == 0 ? v_bass : (bar % 3 == 1 ? v_mid : v_treb)) * sens
                                    + 0.18f * (0.5f + 0.5f * sinf((float)(t * 0.006) + (float)bar * 1.3f))
                                    + purr * 0.35f);
                                if (fabsf(iy - eq_y) < amp) {
                                    l = clamp01(0.84f + 0.16f * beat_glow);
                                    h = 0.08f;
                                    if (use_regions) region = 1;
                                }
                            }
                        }
                    }

                    /* EXPRESSIVE LIVING OPTICS (CYCLOPS APERTURE FOR NOVA #3, TWIN LED OPTICS FOR OTHERS) */
                    if (v_in > 0.20f) {
                        if (style == 3) {
                            /* NOVA AI CORE: Huge mechanical iris lens tracking cursor */
                            float gx = ix - gaze_x * 1.15f;
                            float gy = iy - gaze_y * 1.15f;
                            float ir = hypotf(gx, gy);
                            float ia = atan2f(gy, gx);
                            float open_r = 0.122f * (1.0f - shut * 0.88f) * (1.0f - squint * 0.25f);
                            if (ir < 0.145f) {
                                float outer_ring = expf(-powf((ir - 0.118f) / 0.012f, 2.0f));
                                float inner_ring = expf(-powf((ir - 0.068f * (1.0f + 0.18f * v_beat * sens)) / 0.010f, 2.0f));
                                float blades = 0.5f + 0.5f * sinf(ia * 6.0f + (float)(t * 0.0018));
                                float iris_cov = smoothf((open_r - ir) / 0.016f);
                                float core_cov = smoothf((0.036f - ir) / 0.010f);
                                float ol = clamp01(0.32f * iris_cov * (0.7f + 0.3f * blades) + outer_ring * 0.88f + inner_ring * 0.78f + core_cov * 0.96f);
                                /* Crisp optical specular glint */
                                float cl = expf(-((gx + 0.038f)*(gx + 0.038f) + (gy + 0.038f)*(gy + 0.038f)) * 1200.0f);
                                ol = clamp01(ol + cl * 0.95f);
                                if (ol > l) { l = ol; h = cl > 0.3f ? 0.04f : 0.12f; if (use_regions) region = 1; }
                            }
                        } else {
                            /* TWIN EXPRESSIVE LED OPTICS */
                            float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                            float sep = (style == 1) ? 0.145f : ((style == 7) ? 0.125f : ((style == 6) ? 0.150f : 0.135f));
                            float ey0 = (style == 1 || style == 7) ? -0.045f : -0.008f;
                            float tilt = (style == 4 || style == 5 || style == 6) ? 0.22f : ((style == 0 || style == 8 || style == 9) ? 0.13f : 0.0f);
                            float ex_l = ix - side * sep - gaze_x * 0.92f;
                            float ey_l = iy - ey0 - gaze_y * 0.92f;
                            float tc = cosf(tilt * side), ts = sinf(tilt * side);
                            float rx = ex_l * tc + ey_l * ts;
                            float ry = -ex_l * ts + ey_l * tc;

                            float ew = (style == 1 || style == 7) ? 0.072f : ((style == 6) ? 0.095f : 0.088f);
                            float eh_b = (style == 1 || style == 7) ? 0.078f : ((style == 6) ? 0.036f : 0.052f);
                            float eye_shut = ((side > 0.0f && e->wink_side == 1) || (side < 0.0f && e->wink_side == 0))
                                           ? fmaxf(shut, wink_amt) : shut;
                            float eh = fmaxf(0.009f, eh_b * (1.0f - 0.85f * eye_shut) * (1.0f - 0.30f * squint));

                            /* Joyful '^ ^' LED arc when purring or grooving hard! */
                            if (happy > 0.48f && (style == 1 || style == 2 || style == 7) && fabsf(rx) < ew * 1.05f) {
                                float arc_y = -0.025f + 0.055f * (rx / ew) * (rx / ew);
                                float d_arc = fabsf(ry - arc_y);
                                if (d_arc < 0.018f) {
                                    float ac = 1.0f - d_arc / 0.018f;
                                    l = clamp01(0.75f + 0.25f * ac);
                                    h = 0.06f;
                                    if (use_regions) region = 1;
                                }
                            } else {
                                float round_r = (style == 1 || style == 7) ? fminf(ew, eh) * 0.88f : fminf(ew, eh) * 0.42f;
                                float d_led = gd_sd_rbox(rx, ry, ew, eh, round_r);
                                if (d_led < 0.032f) {
                                    float led_cov = smoothf((0.008f - d_led) / 0.016f);
                                    float led_bloom = expf(-fmaxf(0.0f, d_led) * 58.0f) * (0.42f + 0.28f * beat_glow);
                                    /* Subtle inner pupil / tactical crosshair on optical lenses */
                                    float pupil_cut = 0.0f;
                                    if ((style == 1 || style == 7) && eye_shut < 0.4f) {
                                        float pd = hypotf((rx - gaze_x * 0.28f) / 0.028f, (ry - gaze_y * 0.28f) / 0.036f);
                                        pupil_cut = (1.0f - smoothf((pd - 0.85f) / 0.22f)) * 0.72f;
                                    }
                                    float glint = expf(-((rx + ew * 0.32f)*(rx + ew * 0.32f) + (ry + eh * 0.34f)*(ry + eh * 0.34f)) * 3200.0f);
                                    float ol = clamp01((0.84f + 0.22f * beat_glow + halo_pulse) * (1.0f - pupil_cut) + glint * 1.0f);
                                    float merged = fmaxf(l + led_bloom * 0.55f, mixf(l, ol, led_cov));
                                    if (merged > l) {
                                        l = clamp01(merged);
                                        h = (glint > 0.25f) ? 0.04f : 0.12f;
                                        if (use_regions) region = 1;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (ring_sin > 0.0f && body_cov > 0.1f) {
                float rc = 1.0f - fabsf(hypotf(hx, hy) - ring_age * 0.42f) / 0.028f;
                if (rc > 0.0f) { l = clamp01(l + 0.45f * rc * ring_sin); if (use_regions) region = 1; }
            }
            if (sweep_sin > 0.0f && body_cov > 0.1f) {
                l = clamp01(l + sweep_sin * expf(-fabsf(hx + 0.34f * hy - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            }
            if (beat_glow > 0.04f && d_total > -0.014f && d_total < 0.085f) {
                float aura = expf(-powf((d_total - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.68f * (raw_py > 0.24f ? bust_fade : 1.0f);
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_total > 0.0f && d_total < 0.34f) {
                float r1 = aura_wave * 0.30f, r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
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
    }
}

/* ============================================================================
 * COLLECTION 3: MYTHIC (20..29)
 *   0: Spirit Kitsune        1: Night Owl             2: Ember Dragon
 *   3: Frost Wolf            4: Astral Ghost          5: Moon Bunny
 *   6: Shadow Bat            7: Oni Guardian          8: Cosmic Panda/Bear
 *   9: Lunar Moth
 * ============================================================================ */
static void render_mythic_frame(Engine *e, double t, int style) {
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
    float hx_off = e->yaw * 0.125f + cosf(v_ph) * 0.035f * v_lvl * sens * sway_mul + purr * 0.004f * sinf((float)(t * 0.048));
    float hy_off = e->pitch * 0.095f + breath * 0.65f + e->bob_y + (vs == 3 ? 0.020f * sinf(v_ph * 0.6f) * v_lvl : 0.0f);
    if (style == 4) hy_off += 0.018f * sinf((float)(t * 0.0022)); /* Astral Ghost natural hover */
    float gaze_x = e->yaw * 0.052f;
    float gaze_y = e->pitch * 0.038f - e->bob_y * 0.16f;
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
        float raw_py = v - 0.50f;
        int row_off = j * COLS;
        uint32_t *row_dst_base = e->eye_buf + (size_t)(j * VE_GH) * EYE_W;

        for (int i = 0; i < COLS; i++) {
            float u = ((float)i + 0.5f) / (float)COLS;
            float raw_px = (u - 0.50f) * 1.646f;
            float grain = e->grid[row_off + i].grain;

            float bx = raw_px - hx_off * 0.28f;
            float by = raw_py - 0.34f - breath * 0.8f - e->bob_y * 0.25f;
            float bust_w = (style == 1 || style == 8) ? 0.42f : ((style == 3 || style == 9) ? 0.40f : 0.32f);
            float d_bust = (style == 4) ? 1.0f : (hypotf(bx / bust_w, (by - 0.14f) / 0.28f) - 1.0f) * 0.26f;
            float bust_fade = 1.0f - smoothf((raw_py - 0.30f) / 0.20f);

            float rx0 = raw_px, ry0 = raw_py - 0.02f;
            float px = rx0 * rcos + ry0 * rsin;
            float py = -rx0 * rsin + ry0 * rcos + 0.02f;

            float ex = px - hx_off * 0.58f, ey = py - hy_off * 0.58f;
            float hx = px - hx_off * 0.90f, hy = py - hy_off * 0.90f;
            float ix = px - hx_off * 1.18f, iy = py - hy_off * 1.18f;
            float sx = px - hx_off * 1.44f, sy = py - hy_off * 1.40f;
            float ax_e = fabsf(ex), ax_h = fabsf(hx), ax_s = fabsf(sx);

            float d_head = 1.0f, d_ear = 1.0f, d_in_ear = 1.0f, d_glow = 1.0f;

            if (style == 0) {
                /* 0. SPIRIT KITSUNE: Wide lush cheek tufts + sweeping fox ears + floating spirit wisps */
                float w = 0.34f + 0.08f * expf(-powf((hy - 0.06f) / 0.13f, 2.0f)) - 0.19f * clamp01((hy - 0.07f) / 0.25f);
                float base_h = gd_sd_ellipse(hx, hy + 0.01f, fmaxf(0.11f, w), 0.28f);
                float tuft1 = cat_sd_triangle(ax_h, hy, 0.22f, 0.04f, 0.48f, 0.06f, 0.25f, 0.17f) - 0.018f;
                float tuft2 = cat_sd_triangle(ax_h, hy, 0.18f, 0.11f, 0.43f, 0.18f, 0.20f, 0.23f) - 0.016f;
                d_head = cat_smin(base_h, fminf(tuft1, tuft2), 0.035f);
                d_ear = cat_sd_triangle(ax_e, ey, 0.10f, -0.20f, 0.34f, -0.05f, 0.40f + ear_beat * 0.4f, -0.45f - ear_beat * 0.4f) - 0.018f;
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.16f, -0.20f, 0.29f, -0.10f, 0.34f + ear_beat * 0.3f, -0.37f - ear_beat * 0.3f);
                /* Floating spirit fire orbs beside head + forehead flame mark */
                float wy = -0.18f + 0.032f * sinf((float)(t * 0.0032) + (ex > 0 ? 0.0f : 2.2f));
                float wisp = hypotf(ax_e - 0.50f, ey - wy) - 0.036f;
                float mark = (fabsf(hx) * 1.6f + fabsf(hy + 0.16f) * 0.9f) - 0.056f;
                d_glow = fminf(wisp, mark);
            } else if (style == 1) {
                /* 1. NIGHT OWL: Plush rounded head + feathered V ear-tufts + facial discs */
                d_head = gd_sd_ellipse(hx, hy - 0.01f, 0.365f, 0.315f);
                float tuft = cat_sd_triangle(ax_e, ey, 0.08f, -0.22f, 0.32f, -0.14f, 0.43f + ear_beat * 0.5f, -0.39f - ear_beat * 0.4f) - 0.016f;
                d_ear = tuft;
            } else if (style == 2) {
                /* 2. EMBER DRAGON: Majestic curved swept horns + spiked jaw crests + ridged snout */
                float cr = gd_sd_ellipse(hx, hy + 0.03f, 0.32f, 0.25f);
                float snout = gd_sd_rbox(hx, hy - 0.17f, 0.19f - 0.06f * clamp01((hy - 0.12f) / 0.20f), 0.15f, 0.065f);
                float jaw_sp = cat_sd_triangle(ax_h, hy, 0.24f, 0.04f, 0.44f, 0.12f, 0.24f, 0.21f) - 0.014f;
                d_head = cat_smin(cat_smin(cr, snout, 0.04f), jaw_sp, 0.025f);
                /* Sweeping curved double-segment dragon horns */
                float h1 = gd_sd_capsule(ax_e, ey, 0.13f, -0.19f, 0.34f, -0.34f, 0.042f);
                float h2 = gd_sd_capsule(ax_e, ey, 0.34f, -0.34f, 0.52f, -0.42f - ear_beat * 0.4f, 0.024f);
                float h3 = gd_sd_capsule(ax_e, ey, 0.26f, -0.10f, 0.46f, -0.18f, 0.022f);
                d_ear = cat_smin(fminf(h1, h2), h3, 0.02f);
                /* Glowing horn tips + brow crest */
                d_glow = hypotf(ax_e - 0.52f, ey + 0.42f + ear_beat * 0.4f) - 0.030f;
            } else if (style == 3) {
                /* 3. FROST WOLF: Noble angular wolf head + thick jagged cheek mane + strong snout */
                float cr = gd_sd_ellipse(hx, hy + 0.03f, 0.33f, 0.26f);
                float sn = gd_sd_rbox(hx, hy - 0.17f, 0.175f, 0.145f, 0.065f);
                float mane1 = cat_sd_triangle(ax_h, hy, 0.22f, -0.02f, 0.47f, 0.05f, 0.24f, 0.18f) - 0.022f;
                float mane2 = cat_sd_triangle(ax_h, hy, 0.18f, 0.10f, 0.44f, 0.22f, 0.16f, 0.28f) - 0.020f;
                d_head = cat_smin(cat_smin(cr, sn, 0.045f), fminf(mane1, mane2), 0.03f);
                d_ear = cat_sd_triangle(ax_e, ey, 0.11f, -0.19f, 0.32f, -0.08f, 0.33f + ear_beat * 0.3f, -0.44f - ear_beat * 0.4f) - 0.018f;
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.17f, -0.20f, 0.28f, -0.12f, 0.29f + ear_beat * 0.2f, -0.36f - ear_beat * 0.3f);
            } else if (style == 4) {
                /* 4. ASTRAL GHOST: Ethereal floating cloak with animated wavy tail + halo overhead */
                float wave = 0.042f * sinf(hx * 19.0f + (float)(t * 0.0045));
                float dome = gd_sd_ellipse(hx, hy + 0.04f, 0.32f, 0.30f);
                float cloak = gd_sd_rbox(hx, hy - 0.13f, 0.32f + 0.05f * clamp01((hy - 0.04f) / 0.35f), 0.24f + wave, 0.05f);
                d_head = (hy < -0.02f) ? dome : cat_smin(dome, cloak, 0.04f);
                /* Floating tilted glowing halo ring */
                float h_ang = 0.08f * sinf((float)(t * 0.002));
                float rhx = hx * cosf(h_ang) + (hy + 0.37f) * sinf(h_ang);
                float rhy = -hx * sinf(h_ang) + (hy + 0.37f) * cosf(h_ang);
                float halo_r = fabsf(hypotf(rhx / 0.25f, rhy / 0.055f) - 1.0f) * 0.075f - 0.013f;
                /* Tiny orbiting spirit sparks */
                float sp = hypotf(ax_e - 0.45f, ey + 0.06f * sinf((float)(t * 0.003) + (ex > 0 ? 0.0f : 3.14f))) - 0.024f;
                d_glow = fminf(halo_r, sp);
            } else if (style == 5) {
                /* 5. MOON BUNNY: Tall charming rabbit ears (one playfully tilted!) + plush cheeks */
                float cr = gd_sd_ellipse(hx, hy - 0.05f, 0.32f, 0.265f);
                float ch = gd_sd_ellipse(ax_h - 0.14f, hy - 0.12f, 0.20f, 0.16f);
                d_head = cat_smin(cr, ch, 0.05f);
                /* Left ear tall upright, right ear gently bent at top for extra personality! */
                float le = gd_sd_capsule(ex, ey, -0.15f, -0.18f, -0.22f, -0.44f - ear_beat * 0.5f, 0.072f);
                float re1 = gd_sd_capsule(ex, ey, 0.15f, -0.18f, 0.23f, -0.39f - ear_beat * 0.4f, 0.070f);
                float re2 = gd_sd_capsule(ex, ey, 0.23f, -0.39f - ear_beat * 0.4f, 0.34f, -0.34f - ear_beat * 0.2f, 0.058f);
                d_ear = fminf(le, cat_smin(re1, re2, 0.03f));
                float ile = gd_sd_capsule(ex, ey, -0.15f, -0.20f, -0.21f, -0.40f - ear_beat * 0.4f, 0.036f);
                float ire = gd_sd_capsule(ex, ey, 0.16f, -0.20f, 0.23f, -0.36f - ear_beat * 0.3f, 0.034f);
                d_in_ear = fminf(ile, ire);
            } else if (style == 6) {
                /* 6. SHADOW BAT: Huge scalloped gothic bat ears + wing cheek flares */
                float cr = gd_sd_ellipse(hx, hy - 0.02f, 0.31f, 0.255f);
                float fl = cat_sd_triangle(ax_h, hy, 0.22f, 0.02f, 0.46f, 0.12f, 0.24f, 0.20f) - 0.015f;
                d_head = cat_smin(cr, fl, 0.03f);
                float e_main = cat_sd_triangle(ax_e, ey, 0.09f, -0.18f, 0.36f, -0.02f, 0.42f + ear_beat * 0.5f, -0.46f - ear_beat * 0.5f) - 0.018f;
                float e_notch = hypotf(ax_e - 0.40f, ey + 0.14f) - 0.075f;
                d_ear = fmaxf(e_main, -e_notch);
                d_in_ear = cat_sd_triangle(ax_e, ey, 0.15f, -0.18f, 0.31f, -0.08f, 0.36f + ear_beat * 0.4f, -0.37f - ear_beat * 0.4f);
            } else if (style == 7) {
                /* 7. ONI GUARDIAN: Sculpted tapered mask + flared cheekbones + bold curved Oni horns */
                float w_oni = 0.34f + 0.06f * expf(-powf((hy - 0.04f) / 0.12f, 2.0f)) - 0.14f * clamp01((hy - 0.06f) / 0.24f);
                float cr = gd_sd_ellipse(hx, hy - 0.01f, fmaxf(0.16f, w_oni), 0.28f);
                float cheek = cat_sd_triangle(ax_h, hy, 0.20f, -0.02f, 0.42f, 0.05f, 0.22f, 0.18f) - 0.020f;
                float brow = gd_sd_capsule(ax_h, hy, 0.05f, -0.08f, 0.28f, -0.17f, 0.036f);
                d_head = cat_smin(cat_smin(cr, cheek, 0.035f), brow, 0.025f);
                float horn1 = gd_sd_capsule(ax_e, ey, 0.15f, -0.21f, 0.34f, -0.34f, 0.048f);
                float horn2 = gd_sd_capsule(ax_e, ey, 0.34f, -0.34f, 0.29f, -0.46f - ear_beat * 0.4f, 0.026f);
                d_ear = cat_smin(horn1, horn2, 0.025f);
                /* Glowing forehead third-eye diamond + horn tip glow */
                float gem = (fabsf(hx) * 1.5f + fabsf(hy + 0.18f) * 1.0f) - 0.064f;
                float htip = hypotf(ax_e - 0.29f, ey + 0.46f + ear_beat * 0.4f) - 0.030f;
                d_glow = fminf(gem, htip);
            } else if (style == 8) {
                /* 8. COSMIC PANDA / BEAR: Wide super cozy round head + iconic round fuzzy ears */
                float cr = gd_sd_ellipse(hx, hy - 0.02f, 0.38f, 0.305f);
                d_head = cr;
                d_ear = hypotf(ax_e - 0.285f, ey + 0.255f + ear_beat * 0.35f) - 0.115f;
                d_in_ear = hypotf(ax_e - 0.285f, ey + 0.255f + ear_beat * 0.35f) - 0.062f;
            } else {
                /* 9. LUNAR MOTH: Fluffy moth head + grand arching feathered plumed antennae + crescent moon */
                float cr = gd_sd_ellipse(hx, hy - 0.02f, 0.31f, 0.255f);
                /* Plush fluffy moth neck ruff collar */
                float ruff = gd_sd_ellipse(hx, hy - 0.24f, 0.39f, 0.13f);
                d_head = cat_smin(cr, ruff, 0.04f);
                /* Arched feathery antennae with plume barbs */
                float a1 = gd_sd_capsule(ax_e, ey, 0.11f, -0.22f, 0.26f, -0.37f, 0.020f);
                float a2 = gd_sd_capsule(ax_e, ey, 0.26f, -0.37f, 0.48f, -0.33f - ear_beat * 0.4f, 0.018f);
                float plume = gd_sd_ellipse(ax_e - 0.33f, ey + 0.35f + ear_beat * 0.3f, 0.18f, 0.085f);
                float plume_ribs = sinf((ax_e * 55.0f + ey * 35.0f));
                d_ear = fminf(fminf(a1, a2), plume + (plume_ribs < 0.0f ? 0.022f : 0.0f));
                /* Glowing crescent moon on forehead */
                float m_out = hypotf(hx, hy + 0.16f) - 0.060f;
                float m_cut = hypotf(hx, hy + 0.19f) - 0.052f;
                d_glow = fmaxf(m_out, -m_cut);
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

                /* Style-specific markings & textures */
                if (style == 0) {
                    /* Kitsune white cheek & muzzle mask + darker ear tips */
                    float mask = smoothf(1.0f - hypotf(hx / 0.28f, (hy - 0.12f) / 0.18f));
                    base_l = clamp01(base_l + 0.26f * mask);
                    if (mask > 0.4f && use_regions) region = 2;
                    if (d_ear < d_head && ey < -0.32f) base_l *= 0.52f;
                } else if (style == 1) {
                    /* Night Owl iconic twin bright facial feather discs + scalloped chest plumage */
                    float disc = smoothf(1.0f - hypotf((ax_h - 0.155f) / 0.175f, (hy + 0.02f) / 0.165f));
                    float disc_ring = expf(-powf(fabsf(hypotf((ax_h - 0.155f) / 0.175f, (hy + 0.02f) / 0.165f) - 0.92f) / 0.09f, 2.0f));
                    base_l = clamp01(base_l + 0.24f * disc - 0.28f * disc_ring);
                    if (disc > 0.35f && use_regions) region = 2;
                    if (hy > 0.16f) {
                        float scal = 0.5f + 0.5f * sinf(hx * 38.0f) * sinf(hy * 42.0f);
                        base_l *= (0.76f + 0.24f * scal);
                    }
                } else if (style == 2) {
                    /* Ember Dragon ridged horns + fiery scale texture */
                    if (d_ear < d_head) {
                        float ridge = 0.72f + 0.28f * sinf((ax_e + fabsf(ey)) * 68.0f);
                        base_l = clamp01(base_l * ridge + 0.16f);
                        if (use_regions) region = 2;
                    } else {
                        float scale = 0.84f + 0.16f * sinf(hx * 42.0f + sinf(hy * 24.0f));
                        base_l *= scale;
                    }
                } else if (style == 3) {
                    /* Frost Wolf light under-muzzle & cheek fur + darker brow stripe */
                    float muz = smoothf(1.0f - hypotf(hx / 0.26f, (hy - 0.14f) / 0.18f));
                    float stripe = expf(-powf(ax_h / 0.075f, 2.0f)) * smoothf((-0.04f - hy) / 0.20f);
                    base_l = clamp01(base_l + 0.26f * muz - 0.22f * stripe);
                    if (muz > 0.40f && use_regions) region = 2;
                } else if (style == 4) {
                    /* Astral Ghost translucent glowing spirit fade toward wavy bottom */
                    float ghost_fade = 1.0f - 0.42f * smoothf((hy - 0.14f) / 0.26f);
                    base_l = clamp01((base_l + 0.16f) * ghost_fade);
                    h = 0.16f;
                } else if (style == 8) {
                    /* Cosmic Panda/Bear soft eye patches + bright cozy snout */
                    float patch = smoothf(1.0f - hypotf((ax_h - 0.15f) / 0.125f, (hy - 0.00f) / 0.105f));
                    float snout = smoothf(1.0f - hypotf(hx / 0.18f, (hy - 0.14f) / 0.13f));
                    base_l = clamp01(base_l * (1.0f - 0.48f * patch) + 0.28f * snout);
                    if (snout > 0.4f && use_regions) region = 2;
                    if (d_ear < d_head) base_l *= 0.56f;
                } else if (style == 9) {
                    /* Lunar Moth fluffy pale ruff + feathery antennae */
                    if (hy > 0.14f) { base_l = clamp01(base_l + 0.22f); if (use_regions) region = 2; }
                    if (d_ear < d_head) { base_l = clamp01(base_l + 0.20f); if (use_regions) region = 2; }
                }

                /* Inner ear hollows */
                if (d_in_ear < 0.0f && d_ear < 0.012f) {
                    float ic = smoothf((-d_in_ear) / 0.020f);
                    base_l = mixf(base_l, 0.58f, ic * 0.72f);
                    if (ic > 0.35f && use_regions) region = 2;
                }
                /* Glowing mythic marks (wisps, halo, third eye, crescent moon, horn tips) */
                if (d_glow < 0.012f) {
                    float gc = smoothf((0.010f - d_glow) / 0.018f);
                    base_l = mixf(base_l, clamp01(0.84f + 0.16f * beat_glow), gc);
                    if (gc > 0.3f && use_regions) region = 1;
                    h = mixf(h, 0.08f, gc);
                }

                l = base_l * body_cov;

                /* FACIAL FEATURES (BEAK / SNOUT / FANGS / SMILE) */
                if (head_cov > 0.15f) {
                    if (style == 1) {
                        /* Night Owl sculpted curved beak */
                        float d_bk = cat_sd_triangle(sx, sy, -0.055f, 0.055f, 0.055f, 0.055f, 0.0f, 0.175f) - 0.008f;
                        if (d_bk < 0.010f) {
                            float bc = smoothf((0.005f - d_bk) / 0.010f);
                            float b_hl = expf(-powf((sx + 0.012f) / 0.024f, 2.0f));
                            l = mixf(l, clamp01(0.55f + 0.38f * b_hl), bc);
                            if (bc > 0.35f && use_regions) region = 1;
                            h = mixf(h, 0.14f, bc);
                        }
                    } else if (style == 2) {
                        /* Ember Dragon glowing nostrils + fierce fang smile */
                        float nost = hypotf(ax_s - 0.055f, sy - 0.125f) - 0.018f;
                        if (nost < 0.006f) { l = clamp01(0.82f + beat_glow * 0.18f); if (use_regions) region = 1; h = 0.08f; }
                        if (sy > 0.18f && sy < 0.25f && ax_s < 0.15f) {
                            float curve = expf(-powf((sy - (0.205f - 0.018f * cosf(ax_s * 18.0f))) / 0.009f, 2.0f));
                            l *= (1.0f - 0.68f * curve);
                        }
                        if (cat_sd_triangle(ax_s, sy, 0.06f, 0.19f, 0.105f, 0.19f, 0.082f, 0.255f) < 0.0f) {
                            l = 0.94f; h = 0.06f; if (use_regions) region = 2;
                        }
                    } else if (style == 7) {
                        /* Oni Guardian stylized grin + twin upturned fangs */
                        if (sy > 0.13f && sy < 0.23f && ax_s < 0.16f) {
                            float arc = expf(-powf((sy - (0.175f + 0.022f * (ax_s / 0.16f))) / 0.010f, 2.0f));
                            l *= (1.0f - 0.72f * arc);
                        }
                        if (cat_sd_triangle(ax_s, sy, 0.065f, 0.185f, 0.125f, 0.185f, 0.095f, 0.105f) < 0.0f) {
                            l = 0.95f; h = 0.06f; if (use_regions) region = 2;
                        }
                    } else if (style != 4 && style != 9) {
                        /* Nose & friendly mouth for Kitsune, Wolf, Bunny, Bat, Panda */
                        float nw = (style == 3 || style == 8) ? 0.056f : 0.036f;
                        float ny0 = (style == 3) ? 0.120f : 0.098f;
                        float d_nose = cat_sd_triangle(sx, sy, -nw, ny0, nw, ny0, 0.0f, ny0 + 0.042f) - 0.012f;
                        if (d_nose < 0.010f) {
                            float nc = smoothf((0.005f - d_nose) / 0.010f);
                            float ng = expf(-(powf((sx + 0.010f) / 0.020f, 2.0f) + powf((sy - ny0 - 0.006f) / 0.012f, 2.0f)));
                            l = mixf(l, clamp01(0.24f + 0.56f * ng), nc);
                        }
                        if (sy > ny0 + 0.038f && sy < ny0 + 0.115f && ax_s < 0.11f) {
                            float mw = (style == 8) ? 0.095f : 0.085f;
                            float tm = clamp01(ax_s / mw);
                            float my_c = ny0 + 0.082f - 0.020f * cosf(tm * (float)M_PI * 1.3f);
                            float mc = expf(-powf((sy - my_c) / 0.008f, 2.0f)) * smoothf((mw + 0.01f - ax_s) / 0.02f);
                            l *= (1.0f - 0.66f * mc);
                        }
                        if (style == 6 && cat_sd_triangle(ax_s, sy, 0.045f, 0.165f, 0.078f, 0.165f, 0.062f, 0.215f) < 0.0f) {
                            l = 0.95f; h = 0.05f; if (use_regions) region = 2; /* Bat cute twin fangs */
                        }
                    }

                    /* EXPRESSIVE LUMINOUS EYES (TAILORED PER MYTHIC SPECIES!) */
                    float side = (ix >= 0.0f) ? 1.0f : -1.0f;
                    float sep = (style == 1) ? 0.155f : ((style == 4 || style == 9) ? 0.135f : 0.152f);
                    float ey0 = (style == 1) ? -0.025f : ((style == 4) ? -0.020f : -0.015f);
                    float tilt_k = (style == 0 || style == 2 || style == 7) ? 0.22f
                                 : ((style == 3 || style == 6) ? 0.15f
                                 : ((style == 1 || style == 4 || style == 5 || style == 8 || style == 9) ? 0.04f : 0.10f));
                    float ex_l = ix - side * sep;
                    float ey_l = iy - ey0;
                    float tc = sqrtf(1.0f - tilt_k * tilt_k), ts = tilt_k * side;
                    float rx = ex_l * tc + ey_l * ts;
                    float ry = -ex_l * ts + ey_l * tc;

                    float ew = (style == 1) ? 0.126f : ((style == 4 || style == 9) ? 0.102f : 0.108f);
                    float eh_b = (style == 1) ? 0.118f : ((style == 4 || style == 5 || style == 9) ? 0.098f : ((style == 2 || style == 7) ? 0.064f : 0.082f));
                    float eh = eh_b * (1.0f - 0.34f * squint) * (1.0f + breath * 1.1f);
                    float nx_e = rx / ew;
                    if (fabsf(nx_e) < 1.18f && fabsf(ry) < 0.150f) {
                        float arch_x = clamp01(1.0f - nx_e * nx_e);
                        float eye_shut = ((side > 0.0f && e->wink_side == 1) || (side < 0.0f && e->wink_side == 0))
                                       ? fmaxf(shut, wink_amt) : shut;
                        float open_h = eh * powf(arch_x, (style == 1 || style == 4 || style == 9) ? 0.50f : 0.66f) * (1.0f - eye_shut);
                        float lid_top = -open_h;
                        float smile_lift = happy * 0.052f * powf(arch_x, 0.78f);
                        float lid_bot = open_h * 0.90f - 0.006f * (1.0f - arch_x) - smile_lift;

                        if (fabsf(nx_e) < 1.0f && ry >= lid_top && ry <= lid_bot && open_h > 0.002f) {
                            if (use_regions) region = 1;
                            float gx = rx - gaze_x;
                            float gy = ry - gaze_y;
                            float ir = hypotf(gx, gy);
                            float ia = atan2f(gy, gx);

                            float i_fine = noise2(cosf(ia) * 30.0f + ir * 14.0f, sinf(ia) * 30.0f + ir * 14.0f);
                            float spokes = 0.5f + 0.5f * sinf(32.0f * ia + ir * 20.0f);
                            float v_ep = (ry - lid_top) / (lid_bot - lid_top + 0.001f);
                            float upper_c = 0.50f + 0.50f * smoothf(v_ep / 0.40f);
                            float caustic = expf(-powf((v_ep - 0.78f) / 0.24f, 2.0f)) * expf(-powf(gx / 0.078f, 2.0f)) * (0.42f + beat_glow * 0.44f);
                            float limbal = smoothf((ir - (style == 1 ? 0.105f : 0.078f)) / 0.022f);

                            l = clamp01(((0.46f + 0.26f * i_fine + 0.22f * spokes + 0.06f * grain) * upper_c + caustic) * (1.0f - 0.46f * limbal));
                            h = clamp01(0.14f + 0.42f * (1.0f - i_fine) + 0.26f * limbal - 0.36f * caustic);

                            if (halo_pulse > 0.0f) l = clamp01(l + halo_pulse * expf(-fabsf(ir - 0.062f) * 85.0f));
                            if (ring_sin > 0.0f) {
                                float rc = 1.0f - fabsf(ir - ring_age * 0.11f - 0.008f) / 0.010f;
                                if (rc > 0.0f) l = clamp01(l + 0.45f * rc * ring_sin);
                            }
                            if (cfg->orbit) {
                                float od = hypotf(gx - orb_x, gy - orb_y);
                                l = clamp01(l + 0.80f * expf(-od * od * 4500.0f));
                            }

                            /* Species-specific pupil shape! */
                            float sw, sh, spw;
                            if (style == 2 || style == 0 || style == 7) {
                                /* Dragon, Kitsune, Oni: fierce sharp slit pupil */
                                sw = mixf(0.018f, 0.046f, pupil_open); sh = 0.064f; spw = mixf(0.75f, 1.55f, pupil_open);
                            } else if (style == 1) {
                                /* Night Owl: big expressive round nocturnal pupil */
                                sw = mixf(0.056f, 0.078f, pupil_open); sh = sw; spw = 2.0f;
                            } else {
                                /* Ghost, Bunny, Wolf, Bat, Panda, Moth: lush round-oval pupil */
                                sw = mixf(0.044f, 0.066f, pupil_open); sh = mixf(0.056f, 0.072f, pupil_open); spw = 1.92f;
                            }
                            float p_d = sqrtf(powf(fabsf(gx) / sw, spw) + powf(fabsf(gy) / sh, 2.0f));
                            if (p_d < 1.10f) {
                                float p_cov = smoothf((p_d - 0.90f) / 0.20f);
                                l = mixf(0.025f, l, p_cov);
                                h = mixf(0.14f, h, p_cov);
                            }

                            /* Starry / glossy catchlights */
                            float g1 = expf(-((gx + 0.028f)*(gx + 0.028f) + (gy + 0.026f)*(gy + 0.026f)) * ((style == 4 || style == 5 || style == 9) ? 1300.0f : 2300.0f));
                            float g2 = 0.72f * expf(-((gx - 0.028f)*(gx - 0.028f) + (gy - 0.024f)*(gy - 0.024f)) * 4200.0f);
                            float star_glint = (style == 4 || style == 9)
                                ? 0.65f * expf(-fabsf(gx + 0.025f) * 85.0f - fabsf(gy + 0.022f) * 16.0f)
                                + 0.65f * expf(-fabsf(gy + 0.022f) * 85.0f - fabsf(gx + 0.025f) * 16.0f)
                                : 0.0f;
                            l = clamp01(l + g1 + g2 + star_glint);
                            if (g1 > 0.22f || g2 > 0.22f || star_glint > 0.25f) h *= 0.10f;
                        } else {
                            if (ry < lid_top) {
                                float ex_e = (fabsf(nx_e) > 1.0f) ? ((fabsf(nx_e) - 1.0f) * ew) : 0.0f;
                                float liner = 1.0f - smoothf(hypotf(ex_e, lid_top - ry) / 0.013f);
                                l *= (1.0f - 0.68f * liner);
                            }
                        }
                    }
                }
            }

            if (sweep_sin > 0.0f && body_cov > 0.1f) {
                l = clamp01(l + sweep_sin * expf(-fabsf(hx + 0.34f * hy - (sweep_age * 1.8f - 0.9f)) * 9.0f));
            }
            if (beat_glow > 0.04f && d_total > -0.015f && d_total < 0.085f) {
                float aura = expf(-powf((d_total - 0.014f) / 0.036f, 2.0f)) * beat_glow * 0.65f * (raw_py > 0.24f ? bust_fade : 1.0f);
                if (aura > l) { l = aura; h = 0.14f; if (use_regions) region = 1; }
                if (aura > alpha_cov) alpha_cov = aura;
            }
            if (aura_wave >= 0.0f && d_total > 0.0f && d_total < 0.34f) {
                float r1 = aura_wave * 0.30f, r2 = fmodf(aura_wave + 0.5f, 1.0f) * 0.30f;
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
            for (int y = 0; y < VE_GH; y++, dst += EYE_W) memcpy(dst, tile + y * VE_GW, VE_GW * sizeof(uint32_t));
        }
    }
}

#endif /* GAZEDESK_COLLECTIONS_H */
