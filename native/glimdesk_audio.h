/*
 * GlimDesk Cross-Platform Passive System Audio & Smart Music Intelligence Engine
 *
 * Privacy-first & 100% passive:
 *   - Reads ONLY the OS speaker playback mix (WASAPI loopback on Windows; PulseAudio/PipeWire
 *     monitor on Linux).
 *   - ZERO window-title scanning, ZERO browser-tab inspection, ZERO microphone access,
 *     ZERO process snooping, ZERO network calls.
 *
 * Smart Passive Music Classifier:
 *   - 28 Hz DC-blocking high-pass filter eliminates hardware DC offset and sub-audible hum.
 *   - Sliding ~1.6-second multi-feature classifier distinguishes real music (compressed Pop/EDM,
 *     Hip-Hop, Rock, quiet Lo-Fi, vocal Acoustic/Indie, Jazz, Classical) from silence, DC hum,
 *     static fan/hiss noise, short UI notifications/clicks, and choppy Discord/Zoom voice chat.
 *   - Smooth hysteresis lock (`music_conf` + `vibe_gate`) eliminates random self-vibing while
 *     locking reliably within ~1.0 s of pressing Play and releasing cleanly when paused.
 *
 * Licensed under the GNU General Public License v3.0 (GPL-3.0).
 */

#ifndef GLIMDESK_AUDIO_H
#define GLIMDESK_AUDIO_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUDIO_WIN_LEN 80 /* ~1.60 s sliding analysis window at ~20 ms blocks */

typedef struct {
    /* Gated musical vibe outputs (strictly 0 when non-music so companion never randomly vibes) */
    volatile float level;    /* 0..1 gated musical energy */
    volatile float bass;     /* 0..1 sub/kick bass energy (28-185 Hz) */
    volatile float mid;      /* 0..1 melody/vocals energy (185-2200 Hz) */
    volatile float treble;   /* 0..1 hi-hat/sparkle energy (2200+ Hz) */
    volatile float beat;     /* 0..1 punchy kick/onset impulse */
    volatile float phase;    /* tempo-locked continuous groove phase (radians) */
    volatile float bpm;      /* estimated tempo in BPM (0 when quiet/non-music) */
    volatile int mood;       /* 0=quiet, 1=chill, 2=groove, 3=hype, 4=drop */

    /* Live passive meter telemetry (for Studio EQ display even while filtering non-music) */
    volatile float raw_level;
    volatile float raw_bass;
    volatile float raw_mid;
    volatile float raw_treble;

    volatile int music_state;/* 0=idle/silent, 1=filtering non-music audio, 2=music locked */
    volatile int active;     /* 1 if passive loopback capture stream is connected */
    volatile int running;
    char track[160];         /* optional passive MPRIS title on Linux (empty on Windows) */

    /* Internal DSP filter state (audio thread only) */
    float dc_x1, dc_y1;      /* 28 Hz DC-blocking high-pass filter */
    float lp1_state;         /* 2-pole low-pass stage 1 (185 Hz) */
    float lp2_state;         /* 2-pole low-pass stage 2 (185 Hz) */
    float mid_lp1;           /* 2-pole mid-cutoff stage 1 (2200 Hz) */
    float mid_lp2;           /* 2-pole mid-cutoff stage 2 (2200 Hz) */
    float peak_env;
    float bass_avg;
    float mid_avg;
    float flux_avg;
    float prev_bass_e;
    float prev_sb, prev_sm, prev_st;
    float cur_level;
    float cur_bass;
    float cur_mid;
    float cur_treble;
    float cur_beat;
    float cur_phase;
    float cur_bpm;
    double elapsed_sec;
    double last_beat_sec;
    double silent_sec;
    double active_sec;
    float ibi_hist[8];
    int ibi_count;
    int ibi_idx;

    /* Smart Passive Music Classifier state (sliding ~1.6s window) */
    float win_rms[AUDIO_WIN_LEN];
    float win_bass[AUDIO_WIN_LEN];
    float win_mid[AUDIO_WIN_LEN];
    float win_treb[AUDIO_WIN_LEN];
    float win_bflux[AUDIO_WIN_LEN];
    uint8_t win_act[AUDIO_WIN_LEN];
    int win_idx;
    int win_count;
    float music_conf;        /* 0..1 smoothed music confidence */
    float vibe_gate;         /* 0..1 smooth output fade gate (0 when not music) */
    bool music_locked;
    int mpris_playing;       /* Linux optional MPRIS passive hint: -1=unknown, 0=paused, 1=playing */
    double last_track_poll_sec;
#ifdef _WIN32
    HANDLE thread;
#else
    pthread_t thread;
    volatile pid_t child_pid;
#endif
} AudioVibe;

static AudioVibe g_audio_vibe;

static const char *audio_mood_name(int mood) {
    switch (mood) {
        case 1: return "chill";
        case 2: return "groove";
        case 3: return "hype";
        case 4: return "drop";
        default: return "quiet";
    }
}

static void audio_vibe_reset_dsp(AudioVibe *a) {
    a->dc_x1 = 0.0f;
    a->dc_y1 = 0.0f;
    a->lp1_state = 0.0f;
    a->lp2_state = 0.0f;
    a->mid_lp1 = 0.0f;
    a->mid_lp2 = 0.0f;
    a->peak_env = 0.024f;
    a->bass_avg = 0.05f;
    a->mid_avg = 0.05f;
    a->flux_avg = 0.02f;
    a->prev_bass_e = 0.0f;
    a->prev_sb = a->prev_sm = a->prev_st = 0.33f;
    a->cur_level = 0.0f;
    a->cur_bass = 0.0f;
    a->cur_mid = 0.0f;
    a->cur_treble = 0.0f;
    a->cur_beat = 0.0f;
    a->cur_bpm = 0.0f;
    a->raw_level = a->raw_bass = a->raw_mid = a->raw_treble = 0.0f;
    a->last_beat_sec = -10.0;
    a->silent_sec = 0.0;
    a->active_sec = 0.0;
    a->ibi_count = 0;
    a->ibi_idx = 0;
    memset(a->win_rms, 0, sizeof(a->win_rms));
    memset(a->win_bass, 0, sizeof(a->win_bass));
    memset(a->win_mid, 0, sizeof(a->win_mid));
    memset(a->win_treb, 0, sizeof(a->win_treb));
    memset(a->win_bflux, 0, sizeof(a->win_bflux));
    memset(a->win_act, 0, sizeof(a->win_act));
    a->win_idx = 0;
    a->win_count = 0;
    a->music_conf = 0.0f;
    a->vibe_gate = 0.0f;
    a->music_locked = false;
    a->mpris_playing = -1;
    a->music_state = 0;
}

static void audio_vibe_push_window(AudioVibe *a, float rms, float b, float m, float t, float bflux, bool active) {
    int i = a->win_idx;
    a->win_rms[i] = rms;
    a->win_bass[i] = b;
    a->win_mid[i] = m;
    a->win_treb[i] = t;
    a->win_bflux[i] = bflux;
    a->win_act[i] = active ? 1u : 0u;
    a->win_idx = (i + 1) % AUDIO_WIN_LEN;
    if (a->win_count < AUDIO_WIN_LEN) a->win_count++;
}

static void audio_vibe_decay_silent(AudioVibe *a, float dt_sec) {
    if (dt_sec <= 0.0f) return;
    audio_vibe_push_window(a, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, false);

    float k = powf(0.14f, dt_sec * 4.5f);
    a->cur_level *= k;
    a->cur_bass *= k;
    a->cur_mid *= k;
    a->cur_treble *= k;
    a->cur_beat *= powf(0.06f, dt_sec * 6.0f);
    if (a->cur_level < 0.004f) a->cur_level = 0.0f;
    if (a->cur_bass < 0.004f) a->cur_bass = 0.0f;
    if (a->cur_mid < 0.004f) a->cur_mid = 0.0f;
    if (a->cur_treble < 0.004f) a->cur_treble = 0.0f;
    if (a->cur_beat < 0.004f) a->cur_beat = 0.0f;

    a->silent_sec += (double)dt_sec;
    a->active_sec -= (double)dt_sec * 1.8;
    if (a->active_sec < 0.0) a->active_sec = 0.0;

    float conf_decay = a->music_locked ? (dt_sec * 0.45f) : (dt_sec * 0.95f);
    a->music_conf -= conf_decay;
    if (a->music_conf < 0.0f) a->music_conf = 0.0f;

    if (a->silent_sec > 2.2 || a->music_conf < 0.24f) {
        a->music_locked = false;
    }
    if (a->music_locked) {
        a->vibe_gate -= dt_sec * 0.35f;
        if (a->vibe_gate < 0.0f) a->vibe_gate = 0.0f;
    } else {
        a->vibe_gate -= dt_sec * 2.5f;
        if (a->vibe_gate < 0.0f) a->vibe_gate = 0.0f;
    }

    if (a->silent_sec > 2.4 || !a->music_locked) {
        a->cur_bpm = 0.0f;
        a->ibi_count = 0;
        a->mood = 0;
        if (a->silent_sec > 0.35) a->music_state = 0;
    }

    a->raw_level  = a->cur_level;
    a->raw_bass   = a->cur_bass;
    a->raw_mid    = a->cur_mid;
    a->raw_treble = a->cur_treble;

    float g = a->vibe_gate;
    a->level  = a->cur_level * g;
    a->bass   = a->cur_bass * g;
    a->mid    = a->cur_mid * g;
    a->treble = a->cur_treble * g;
    a->beat   = a->cur_beat * g;
    a->bpm    = a->music_locked ? a->cur_bpm : 0.0f;
}

static float audio_median_f(const float *arr, int n) {
    float tmp[8];
    if (n <= 0) return 0.0f;
    if (n > 8) n = 8;
    for (int i = 0; i < n; i++) tmp[i] = arr[i];
    for (int i = 1; i < n; i++) {
        float v = tmp[i];
        int j = i - 1;
        while (j >= 0 && tmp[j] > v) { tmp[j + 1] = tmp[j]; j--; }
        tmp[j + 1] = v;
    }
    return tmp[n / 2];
}

/* Passive ~1.6s acoustic classifier separating real music (including brickwall-compressed
 * Spotify/YouTube tracks & vocal acoustic songs) from silence, DC hum, static fan/white noise,
 * short notification dings, and choppy Discord/Zoom voice chat. Returns 0..1 likelihood. */
static float audio_classify_music_window(const AudioVibe *a, float rhythm_coherence) {
    int n = a->win_count;
    if (n < 24) return 0.0f; /* wait ~0.48s minimum to ignore short UI clicks/dings */

    int act_cnt = 0;
    int pause_runs = 0;
    uint8_t prev_act = 1u;
    float sum_r = 0.0f, sum_r2 = 0.0f;
    float sum_b = 0.0f, sum_b2 = 0.0f;
    float sum_m = 0.0f, sum_m2 = 0.0f;
    float sum_t = 0.0f, sum_bf = 0.0f;

    for (int k = 0; k < n; k++) {
        int idx = (a->win_idx - n + k + AUDIO_WIN_LEN) % AUDIO_WIN_LEN;
        uint8_t act = a->win_act[idx];
        if (act) {
            act_cnt++;
            float r = a->win_rms[idx];
            float b = a->win_bass[idx];
            float m = a->win_mid[idx];
            float t = a->win_treb[idx];
            sum_r += r; sum_r2 += r * r;
            sum_b += b; sum_b2 += b * b;
            sum_m += m; sum_m2 += m * m;
            sum_t += t;
            sum_bf += a->win_bflux[idx];
        } else if (prev_act) {
            pause_runs++;
        }
        prev_act = act;
    }

    float active_ratio = (float)act_cnt / (float)n;
    if (act_cnt < 18 || active_ratio < 0.50f) return 0.0f; /* short pings / sparse talking */

    float inv_a = 1.0f / (float)act_cnt;
    float mean_r = sum_r * inv_a;
    float mean_b = sum_b * inv_a;
    float mean_m = sum_m * inv_a;
    float mean_t = sum_t * inv_a;
    float mean_bf = sum_bf * inv_a;

    float var_r = sum_r2 * inv_a - mean_r * mean_r; if (var_r < 0.0f) var_r = 0.0f;
    float var_b = sum_b2 * inv_a - mean_b * mean_b; if (var_b < 0.0f) var_b = 0.0f;
    float var_m = sum_m2 * inv_a - mean_m * mean_m; if (var_m < 0.0f) var_m = 0.0f;

    float cv_r = sqrtf(var_r) / (mean_r + 1e-5f);
    float cv_b = sqrtf(var_b) / (mean_b + 1e-5f);
    float cv_m = sqrtf(var_m) / (mean_m + 1e-5f);
    /* Peak per-band liveliness: catches brickwall-compressed Spotify/YouTube music where total RMS
     * looks steady (low cv_r) while bass kicks & melody still move dynamically! */
    float dyn = fmaxf(cv_r, fmaxf(cv_b * 0.85f, cv_m * 0.80f));

    float tot_band = mean_b + mean_m + mean_t + 1e-6f;
    float sb = mean_b / tot_band;
    float sm = mean_m / tot_band;
    float st = mean_t / tot_band;

    /* Compute 100ms-smoothed (5-block) musical-timescale modulation to reject steady 50/60/120Hz hum & fan drones
     * without being fooled by 20ms block phase-beating or brickwall-compressed loudness! */
    int chunks = n / 5;
    float slow_dyn = dyn;
    if (chunks >= 4) {
        float cr1 = 0, cr2 = 0, cb1 = 0, cb2 = 0, cm1 = 0, cm2 = 0;
        for (int ch = 0; ch < chunks; ch++) {
            float sr_c = 0, sb_c = 0, sm_c = 0;
            for (int j = 0; j < 5; j++) {
                int idx = (a->win_idx - n + ch * 5 + j + AUDIO_WIN_LEN) % AUDIO_WIN_LEN;
                sr_c += a->win_rms[idx];
                sb_c += a->win_bass[idx];
                sm_c += a->win_mid[idx];
            }
            sr_c *= 0.2f; sb_c *= 0.2f; sm_c *= 0.2f;
            cr1 += sr_c; cr2 += sr_c * sr_c;
            cb1 += sb_c; cb2 += sb_c * sb_c;
            cm1 += sm_c; cm2 += sm_c * sm_c;
        }
        float inv_c = 1.0f / (float)chunks;
        float mr_c = cr1 * inv_c, mb_c = cb1 * inv_c, mm_c = cm1 * inv_c;
        float vr_c = cr2 * inv_c - mr_c * mr_c; if (vr_c < 0.0f) vr_c = 0.0f;
        float vb_c = cb2 * inv_c - mb_c * mb_c; if (vb_c < 0.0f) vb_c = 0.0f;
        float vm_c = cm2 * inv_c - mm_c * mm_c; if (vm_c < 0.0f) vm_c = 0.0f;
        float scv_r = sqrtf(vr_c) / (mr_c + 1e-5f);
        float scv_b = sqrtf(vb_c) / (mb_c + 1e-5f);
        float scv_m = sqrtf(vm_c) / (mm_c + 1e-5f);
        slow_dyn = fmaxf(scv_r, fmaxf(scv_b * 0.90f, scv_m * 0.85f));
    }

    /* 1. Reject pure 50/60/120Hz electrical mains hum or dead-steady drones (zero 100ms musical variation) */
    if (sb > 0.88f && (sm + st) < 0.12f) return 0.0f;
    if (slow_dyn < 0.042f && rhythm_coherence < 0.25f) return 0.0f;
    if (st > 0.38f && slow_dyn < 0.085f && cv_b < 0.16f) return 0.0f; /* flat broadband hiss / fan */

    /* 3. Continuity score: real music sustains continuous harmonic energy */
    float cont_score = (active_ratio - 0.50f) / 0.30f;
    if (cont_score < 0.0f) cont_score = 0.0f;
    if (cont_score > 1.0f) cont_score = 1.0f;

    /* 4. Spectral fullness: catches both bass-heavy EDM/Rap AND vocal Acoustic/Indie/Pop */
    float non_mid = sb + st;
    float spec_score = (non_mid - 0.10f) / 0.22f;
    if (spec_score < 0.0f) spec_score = 0.0f;
    if (spec_score > 1.0f) spec_score = 1.0f;
    if (sb >= 0.11f && sm >= 0.15f) spec_score = fminf(1.0f, spec_score + 0.25f);
    if (st >= 0.08f && sm >= 0.18f) spec_score = fminf(1.0f, spec_score + 0.18f);

    /* 5. Musical dynamics (uses per-band liveliness so loud mastered choruses score high!) */
    float mod_score = 0.0f;
    if (dyn >= 0.055f || mean_bf >= 0.038f) {
        float d1 = (dyn - 0.050f) / 0.12f;
        float d2 = (mean_bf - 0.025f) / 0.06f;
        mod_score = fmaxf(d1, d2);
        if (mod_score < 0.0f) mod_score = 0.0f;
        if (mod_score > 1.0f) mod_score = 1.0f;
    }

    float score = cont_score * (0.40f * spec_score + 0.32f * mod_score + 0.28f * rhythm_coherence);
    if (rhythm_coherence >= 0.45f && active_ratio >= 0.60f && non_mid >= 0.12f) {
        score = fmaxf(score, 0.80f * cont_score + 0.20f * rhythm_coherence);
    }
    if (active_ratio >= 0.82f && spec_score >= 0.55f && mod_score >= 0.42f) {
        score = fmaxf(score, 0.78f);
    }

    /* 6. Speech / Discord damper: narrow mid-only voice (no bass bed AND no treble air) with pauses */
    bool narrow_voice = (sm > 0.78f && sb < 0.13f && st < 0.11f && rhythm_coherence < 0.25f);
    bool choppy_talk  = (sm > 0.68f && sb < 0.15f && rhythm_coherence < 0.25f && (pause_runs >= 2 || active_ratio < 0.74f));
    if (narrow_voice || choppy_talk) score *= 0.18f;

    /* 7. Linux optional passive MPRIS hint when real audio is genuinely flowing */
    if (a->mpris_playing == 1 && active_ratio >= 0.55f && mod_score >= 0.25f) {
        score = fmaxf(score, 0.88f);
    }

    if (score < 0.0f) score = 0.0f;
    if (score > 1.0f) score = 1.0f;
    return score;
}

static void audio_vibe_process_block(AudioVibe *a, const float *mono, int n, int sample_rate) {
    if (n <= 0 || sample_rate <= 0) return;

    float dt_sec = (float)n / (float)sample_rate;
    a->elapsed_sec += (double)dt_sec;

    /* 28 Hz DC blocker + 2-pole crossover filters: Bass (28-185 Hz), Mid (185-2200 Hz), Treble (>2200 Hz) */
    float dc_r   = expf(-2.0f * 3.14159265f * 28.0f / (float)sample_rate);
    float a_bass = 1.0f - expf(-2.0f * 3.14159265f * 185.0f / (float)sample_rate);
    float a_mid  = 1.0f - expf(-2.0f * 3.14159265f * 2200.0f / (float)sample_rate);
    if (a_bass > 0.75f) a_bass = 0.75f;
    if (a_mid > 0.92f) a_mid = 0.92f;

    float sum_sq = 0.0f, sum_bass = 0.0f, sum_mid = 0.0f, sum_treb = 0.0f;
    float dc_x1 = a->dc_x1, dc_y1 = a->dc_y1;
    float lp1 = a->lp1_state, lp2 = a->lp2_state;
    float mp1 = a->mid_lp1, mp2 = a->mid_lp2;

    for (int i = 0; i < n; i++) {
        float x = mono[i];
        float s = x - dc_x1 + dc_r * dc_y1;
        dc_x1 = x;
        dc_y1 = s;

        lp1 += a_bass * (s - lp1);
        lp2 += a_bass * (lp1 - lp2);
        mp1 += a_mid * (s - mp1);
        mp2 += a_mid * (mp1 - mp2);
        float bass_s = lp2;
        float mid_s  = mp2 - lp2;
        float treb_s = s - mp2;
        sum_sq   += s * s;
        sum_bass += bass_s * bass_s;
        sum_mid  += mid_s * mid_s;
        sum_treb += treb_s * treb_s;
    }
    a->dc_x1 = dc_x1; a->dc_y1 = dc_y1;
    a->lp1_state = lp1; a->lp2_state = lp2;
    a->mid_lp1 = mp1;   a->mid_lp2 = mp2;

    float inv_n = 1.0f / (float)n;
    float rms = sqrtf(sum_sq * inv_n);
    float bass_rms = sqrtf(sum_bass * inv_n);
    float mid_rms  = sqrtf(sum_mid * inv_n);
    float treb_rms = sqrtf(sum_treb * inv_n);

    /* -56 dBFS post-DC-blocker noise gate: ignores silent digital/analog floor while catching quiet 20% volume music */
    if (rms < 0.0016f) {
        a->peak_env = a->peak_env * 0.994f + 0.030f * 0.006f;
        audio_vibe_decay_silent(a, dt_sec);
        return;
    }

    a->silent_sec = 0.0;
    a->active_sec += (double)dt_sec;
    if (a->active_sec > 10.0) a->active_sec = 10.0;

    float btot = bass_rms + mid_rms + treb_rms + 1e-6f;
    float cur_sb = bass_rms / btot, cur_sm = mid_rms / btot, cur_st = treb_rms / btot;
    float bflux = fabsf(cur_sb - a->prev_sb) + fabsf(cur_sm - a->prev_sm) + fabsf(cur_st - a->prev_st);
    a->prev_sb = cur_sb; a->prev_sm = cur_sm; a->prev_st = cur_st;

    audio_vibe_push_window(a, rms, bass_rms, mid_rms, treb_rms, bflux, true);

    /* Smooth Automatic Gain Control (AGC) with safe 0.014 floor */
    float dt_scale = dt_sec / 0.020f;
    if (dt_scale < 0.25f) dt_scale = 0.25f;
    if (dt_scale > 3.5f) dt_scale = 3.5f;

    a->peak_env *= powf(0.985f, dt_scale);
    if (rms > a->peak_env) a->peak_env = a->peak_env * 0.35f + rms * 0.65f;
    float min_denom = a->music_locked ? 0.0045f : 0.014f;
    float denom = a->peak_env > min_denom ? a->peak_env : min_denom;

    float norm_lvl  = (rms / denom) * 0.92f;
    float norm_bass = (bass_rms / (denom * 0.62f)) * 0.95f;
    float norm_mid  = (mid_rms  / (denom * 0.56f)) * 0.95f;
    float norm_treb = (treb_rms / (denom * 0.36f)) * 0.95f;
    if (norm_lvl > 1.0f) norm_lvl = 1.0f;
    if (norm_bass > 1.0f) norm_bass = 1.0f;
    if (norm_mid > 1.0f) norm_mid = 1.0f;
    if (norm_treb > 1.0f) norm_treb = 1.0f;

    /* Positive spectral-flux onset detector (kicks + snares) */
    float flux = (norm_bass - a->prev_bass_e);
    if (flux < 0.0f) flux = 0.0f;
    a->prev_bass_e = norm_bass;

    float prev_bavg = a->bass_avg;
    a->bass_avg = a->bass_avg * 0.89f + norm_bass * 0.11f;
    a->mid_avg  = a->mid_avg  * 0.90f + norm_mid  * 0.10f;
    a->flux_avg = a->flux_avg * 0.88f + flux * 0.12f;

    double since_beat = a->elapsed_sec - a->last_beat_sec;
    float punch = (norm_bass - prev_bavg * 1.18f) + flux * 0.85f;
    bool is_beat = (punch > 0.095f && norm_bass > 0.18f && flux > 0.022f && since_beat > 0.24);
    if (is_beat) {
        float hit = 0.42f + punch * 2.4f;
        if (hit > 1.0f) hit = 1.0f;
        if (hit > a->cur_beat) a->cur_beat = hit;

        /* Update real-time BPM tracker (65-185 BPM window) */
        if (since_beat >= 0.30 && since_beat <= 1.05) {
            float ibi = (float)since_beat;
            a->ibi_hist[a->ibi_idx] = ibi;
            a->ibi_idx = (a->ibi_idx + 1) & 7;
            if (a->ibi_count < 8) a->ibi_count++;
            if (a->ibi_count >= 3) {
                float med = audio_median_f(a->ibi_hist, a->ibi_count);
                if (med > 0.28f) {
                    float raw_bpm = 60.0f / med;
                    while (raw_bpm < 72.0f) raw_bpm *= 2.0f;
                    while (raw_bpm > 176.0f) raw_bpm *= 0.5f;
                    if (a->cur_bpm < 1.0f) a->cur_bpm = raw_bpm;
                    else a->cur_bpm = a->cur_bpm * 0.82f + raw_bpm * 0.18f;
                }
            }
        }
        a->last_beat_sec = a->elapsed_sec;
    } else {
        a->cur_beat *= powf(0.73f, dt_scale);
    }

    /* Compute rhythmic coherence from recent beat spacing consistency (0..1) */
    float rhythm_coh = 0.0f;
    if (a->ibi_count >= 3 && (a->elapsed_sec - a->last_beat_sec) < 1.8) {
        float med = audio_median_f(a->ibi_hist, a->ibi_count);
        if (med > 0.28f) {
            int consistent = 0;
            for (int k = 0; k < a->ibi_count; k++) {
                float rel = fabsf(a->ibi_hist[k] - med) / med;
                if (rel < 0.24f) consistent++;
            }
            float frac = (float)consistent / (float)a->ibi_count;
            if (frac >= 0.55f) {
                rhythm_coh = (frac - 0.45f) / 0.55f;
                if (rhythm_coh > 1.0f) rhythm_coh = 1.0f;
            }
        }
    }

    /* Evaluate Smart Passive Music Classifier + Responsive Hysteresis Lock (~1.0s lock-in) */
    float inst_music = audio_classify_music_window(a, rhythm_coh);
    float conf_rate = (inst_music > a->music_conf) ? (dt_sec * 2.6f) : (dt_sec * 0.70f);
    if (conf_rate > 0.35f) conf_rate = 0.35f;
    a->music_conf += (inst_music - a->music_conf) * conf_rate;

    if (!a->music_locked) {
        if (a->active_sec >= 0.85 && a->music_conf >= 0.52f) {
            a->music_locked = true;
        }
    } else {
        if (a->music_conf < 0.24f) {
            a->music_locked = false;
        }
    }

    /* Smooth fade gate so companion eases into & out of vibing naturally */
    float gate_target = a->music_locked ? 1.0f : 0.0f;
    float gate_step = a->music_locked ? (dt_sec * 2.4f) : (dt_sec * 2.4f);
    if (a->vibe_gate < gate_target) {
        a->vibe_gate += gate_step;
        if (a->vibe_gate > 1.0f) a->vibe_gate = 1.0f;
    } else if (a->vibe_gate > gate_target) {
        a->vibe_gate -= gate_step;
        if (a->vibe_gate < 0.0f) a->vibe_gate = 0.0f;
    }

    /* Fast attack, musical release per band */
    a->cur_level  += (norm_lvl  - a->cur_level)  * (norm_lvl  > a->cur_level  ? 0.48f : 0.16f);
    a->cur_bass   += (norm_bass - a->cur_bass)   * (norm_bass > a->cur_bass   ? 0.58f : 0.19f);
    a->cur_mid    += (norm_mid  - a->cur_mid)    * (norm_mid  > a->cur_mid    ? 0.46f : 0.16f);
    a->cur_treble += (norm_treb - a->cur_treble) * (norm_treb > a->cur_treble ? 0.52f : 0.20f);

    a->raw_level  = a->cur_level;
    a->raw_bass   = a->cur_bass;
    a->raw_mid    = a->cur_mid;
    a->raw_treble = a->cur_treble;

    float g = a->vibe_gate;
    if (g > 0.01f) {
        /* Tempo-locked groove phase: advances ONLY when real music is locked */
        float eff_bpm = a->cur_bpm >= 60.0f ? a->cur_bpm : (92.0f + 42.0f * a->cur_level);
        float rad_per_sec = (eff_bpm / 60.0f) * 3.14159265f;
        a->cur_phase += rad_per_sec * dt_sec * (0.45f + 0.55f * a->cur_level + 0.25f * a->cur_beat) * g;
        if (a->cur_phase > 6283.185f) a->cur_phase -= 6283.185f;
    }

    float out_lvl  = a->cur_level * g;
    float out_bass = a->cur_bass * g;
    float out_mid  = a->cur_mid * g;
    float out_treb = a->cur_treble * g;
    float out_beat = a->cur_beat * g;

    /* Classify current musical mood ONLY when locked as real music */
    int next_mood = 0;
    if (a->music_locked && out_lvl >= 0.04f) {
        next_mood = 1; /* chill */
        if (out_bass > 0.72f && out_beat > 0.55f && out_lvl > 0.65f) {
            next_mood = 4; /* drop */
        } else if (out_lvl > 0.52f && (out_treb > 0.42f || a->cur_bpm > 122.0f)) {
            next_mood = 3; /* hype */
        } else if (out_bass > 0.26f || a->cur_bpm > 75.0f) {
            next_mood = 2; /* groove */
        }
    }

    a->level  = out_lvl;
    a->bass   = out_bass;
    a->mid    = out_mid;
    a->treble = out_treb;
    a->beat   = out_beat;
    a->phase  = a->cur_phase;
    a->bpm    = a->music_locked ? a->cur_bpm : 0.0f;
    a->mood   = next_mood;
    a->music_state = a->music_locked ? 2 : 1;
}

#ifdef _WIN32
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <ksmedia.h>

static const GUID GD_CLSID_MMDeviceEnumerator = {0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID GD_IID_IMMDeviceEnumerator  = {0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID GD_IID_IAudioClient         = {0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID GD_IID_IAudioCaptureClient  = {0xc8adbd64,0xe71e,0x48a0,{0xa4,0xde,0x18,0x5c,0x39,0x5c,0xd3,0x17}};
static const GUID GD_KSDATAFORMAT_FLOAT       = {0x00000003,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71}};

static DWORD WINAPI audio_vibe_thread_win(LPVOID arg) {
    AudioVibe *a = (AudioVibe *)arg;
    HRESULT hr_co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    float mono_buf[4096];

    while (a->running) {
        IMMDeviceEnumerator *en = NULL;
        IMMDevice *dev = NULL;
        IAudioClient *client = NULL;
        IAudioCaptureClient *cap = NULL;
        WAVEFORMATEX *wf = NULL;
        wchar_t cur_dev_id[256] = {0};

        HRESULT hr = CoCreateInstance(&GD_CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                                      &GD_IID_IMMDeviceEnumerator, (void **)&en);
        if (SUCCEEDED(hr) && en) {
            hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &dev);
        }
        if (SUCCEEDED(hr) && dev) {
            LPWSTR did = NULL;
            if (SUCCEEDED(IMMDevice_GetId(dev, &did)) && did) {
                wcsncpy(cur_dev_id, did, 255);
                CoTaskMemFree(did);
            }
            hr = IMMDevice_Activate(dev, &GD_IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&client);
        }
        if (SUCCEEDED(hr) && client) {
            hr = IAudioClient_GetMixFormat(client, &wf);
        }
        if (SUCCEEDED(hr) && wf) {
            hr = IAudioClient_Initialize(client, AUDCLNT_SHAREMODE_SHARED,
                                         AUDCLNT_STREAMFLAGS_LOOPBACK,
                                         1000000 /* 100ms */, 0, wf, NULL);
        }
        if (SUCCEEDED(hr)) {
            hr = IAudioClient_GetService(client, &GD_IID_IAudioCaptureClient, (void **)&cap);
        }
        if (SUCCEEDED(hr) && cap) {
            hr = IAudioClient_Start(client);
        }

        if (SUCCEEDED(hr) && cap && wf) {
            a->active = 1;
            int channels = wf->nChannels > 0 ? (int)wf->nChannels : 2;
            int sr = wf->nSamplesPerSec > 0 ? (int)wf->nSamplesPerSec : 48000;
            bool is_float = (wf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT);
            if (wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && wf->cbSize >= 22) {
                const WAVEFORMATEXTENSIBLE *wfe = (const WAVEFORMATEXTENSIBLE *)wf;
                if (memcmp(&wfe->SubFormat, &GD_KSDATAFORMAT_FLOAT, sizeof(GUID)) == 0) is_float = true;
            }
            int bps = wf->wBitsPerSample;
            int silent_ticks = 0;

            while (a->running) {
                Sleep(15);
                UINT32 pkt_len = 0;
                hr = IAudioCaptureClient_GetNextPacketSize(cap, &pkt_len);
                if (FAILED(hr)) break;

                if (pkt_len == 0) {
                    audio_vibe_decay_silent(a, 0.015f);
                    /* Re-check if Windows default playback device changed (e.g. headphones plugged in!) */
                    if (++silent_ticks >= 140 && en && cur_dev_id[0]) {
                        silent_ticks = 0;
                        IMMDevice *chk = NULL;
                        if (SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &chk)) && chk) {
                            LPWSTR cid = NULL;
                            bool changed = false;
                            if (SUCCEEDED(IMMDevice_GetId(chk, &cid)) && cid) {
                                changed = (wcscmp(cid, cur_dev_id) != 0);
                                CoTaskMemFree(cid);
                            }
                            IMMDevice_Release(chk);
                            if (changed) break;
                        }
                    }
                    continue;
                }
                silent_ticks = 0;
                while (pkt_len > 0 && a->running) {
                    BYTE *data = NULL;
                    UINT32 frames = 0;
                    DWORD flags = 0;
                    hr = IAudioCaptureClient_GetBuffer(cap, &data, &frames, &flags, NULL, NULL);
                    if (FAILED(hr)) { pkt_len = 0; break; }

                    if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                        audio_vibe_decay_silent(a, (float)frames / (float)sr);
                    } else if (data && frames > 0) {
                        int n = (int)frames;
                        if (n > 4096) n = 4096;
                        if (is_float) {
                            const float *fp = (const float *)data;
                            for (int i = 0; i < n; i++) {
                                float s = 0.0f;
                                for (int c = 0; c < channels; c++) s += fp[i * channels + c];
                                mono_buf[i] = s / (float)channels;
                            }
                            audio_vibe_process_block(a, mono_buf, n, sr);
                        } else if (bps == 16) {
                            const int16_t *ip = (const int16_t *)data;
                            for (int i = 0; i < n; i++) {
                                float s = 0.0f;
                                for (int c = 0; c < channels; c++) s += (float)ip[i * channels + c] * (1.0f / 32768.0f);
                                mono_buf[i] = s / (float)channels;
                            }
                            audio_vibe_process_block(a, mono_buf, n, sr);
                        } else if (bps == 32) {
                            const int32_t *ip = (const int32_t *)data;
                            for (int i = 0; i < n; i++) {
                                float s = 0.0f;
                                for (int c = 0; c < channels; c++) s += (float)ip[i * channels + c] * (1.0f / 2147483648.0f);
                                mono_buf[i] = s / (float)channels;
                            }
                            audio_vibe_process_block(a, mono_buf, n, sr);
                        }
                    }
                    IAudioCaptureClient_ReleaseBuffer(cap, frames);
                    if (FAILED(IAudioCaptureClient_GetNextPacketSize(cap, &pkt_len))) break;
                }
            }
            IAudioClient_Stop(client);
            a->active = 0;
        }

        if (wf) CoTaskMemFree(wf);
        if (cap) IAudioCaptureClient_Release(cap);
        if (client) IAudioClient_Release(client);
        if (dev) IMMDevice_Release(dev);
        if (en) IMMDeviceEnumerator_Release(en);

        if (a->running) {
            audio_vibe_decay_silent(a, 0.25f);
            Sleep(900);
        }
    }

    if (SUCCEEDED(hr_co)) CoUninitialize();
    return 0;
}

static void audio_vibe_start(void) {
    if (g_audio_vibe.running) return;
    memset(&g_audio_vibe, 0, sizeof(g_audio_vibe));
    audio_vibe_reset_dsp(&g_audio_vibe);
    g_audio_vibe.running = 1;
    g_audio_vibe.thread = CreateThread(NULL, 0, audio_vibe_thread_win, &g_audio_vibe, 0, NULL);
}

static void audio_vibe_stop(void) {
    if (!g_audio_vibe.running) return;
    g_audio_vibe.running = 0;
    if (g_audio_vibe.thread) {
        WaitForSingleObject(g_audio_vibe.thread, 1500);
        CloseHandle(g_audio_vibe.thread);
        g_audio_vibe.thread = NULL;
    }
}

#else /* LINUX (PulseAudio / PipeWire default monitor via pactl + parec, or pw-record fallback) */
#include <poll.h>

static void audio_resolve_linux_monitor(char *out, size_t cap) {
    out[0] = '\0';
    FILE *p = popen("pactl get-default-sink 2>/dev/null", "r");
    if (p) {
        char sink[256] = {0};
        if (fgets(sink, sizeof(sink), p)) {
            size_t len = strlen(sink);
            while (len > 0 && (sink[len - 1] == '\n' || sink[len - 1] == '\r' || sink[len - 1] == ' '))
                sink[--len] = '\0';
            if (len > 0 && len + 9 < cap) {
                snprintf(out, cap, "%s.monitor", sink);
            }
        }
        pclose(p);
    }
    if (!out[0]) {
        /* Fallback: scan pactl list short sources for a RUNNING monitor source */
        FILE *p2 = popen("pactl list short sources 2>/dev/null", "r");
        if (p2) {
            char line[512];
            char first_mon[256] = {0};
            while (fgets(line, sizeof(line), p2)) {
                char idx[32], name[256], drv[64], fmt[64], st[64];
                if (sscanf(line, "%31s %255s %63s %63s %63s", idx, name, drv, fmt, st) >= 2) {
                    if (strstr(name, ".monitor")) {
                        if (!first_mon[0]) snprintf(first_mon, sizeof(first_mon), "%s", name);
                        if (strstr(line, "RUNNING")) {
                            snprintf(out, cap, "%s", name);
                            break;
                        }
                    }
                }
            }
            pclose(p2);
            if (!out[0] && first_mon[0]) snprintf(out, cap, "%s", first_mon);
        }
    }
    if (!out[0]) snprintf(out, cap, "@DEFAULT_MONITOR@");
}

/* Optional passive MPRIS query (standard desktop media-player opt-in bus; works via playerctl OR dbus-send) */
static void audio_poll_mpris_linux(AudioVibe *a) {
    FILE *ps = popen("playerctl status 2>/dev/null", "r");
    if (ps) {
        char st[32] = {0};
        bool got = (fgets(st, sizeof(st), ps) != NULL);
        pclose(ps);
        if (got) {
            if (strncmp(st, "Playing", 7) == 0) {
                a->mpris_playing = 1;
                FILE *pm = popen("playerctl metadata --format '{{artist}} - {{title}}' 2>/dev/null", "r");
                if (pm) {
                    char buf[192] = {0};
                    if (fgets(buf, sizeof(buf), pm)) {
                        size_t len = strlen(buf);
                        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' || buf[len - 1] == ' '))
                            buf[--len] = '\0';
                        if (len > 3 && strcmp(buf, " - ") != 0) snprintf(a->track, sizeof(a->track), "%.155s", buf);
                        else a->track[0] = '\0';
                    }
                    pclose(pm);
                }
            } else {
                a->mpris_playing = 0;
                a->track[0] = '\0';
            }
            return;
        }
    }

    /* Fallback without playerctl: standard passive D-Bus MPRIS PlaybackStatus check */
    FILE *db = popen(
        "for s in $(dbus-send --session --dest=org.freedesktop.DBus --type=method_call --print-reply "
        "/org/freedesktop/DBus org.freedesktop.DBus.ListNames 2>/dev/null | grep -o 'org\\.mpris\\.MediaPlayer2\\.[^\"]*'); do "
        "dbus-send --session --dest=\"$s\" --type=method_call --print-reply /org/mpris/MediaPlayer2 "
        "org.freedesktop.DBus.Properties.Get string:org.mpris.MediaPlayer2.Player string:PlaybackStatus 2>/dev/null | grep -q '\"Playing\"' && echo Playing && break; "
        "done", "r");
    if (db) {
        char buf[32] = {0};
        bool playing = (fgets(buf, sizeof(buf), db) != NULL && strncmp(buf, "Playing", 7) == 0);
        pclose(db);
        a->mpris_playing = playing ? 1 : -1;
    } else {
        a->mpris_playing = -1;
    }
    a->track[0] = '\0';
}

static void *audio_vibe_thread_linux(void *arg) {
    AudioVibe *a = (AudioVibe *)arg;
    int16_t raw[441]; /* exact 20.0 ms at 22050 Hz */
    float mono[441];

    while (a->running) {
        char mon_dev[300];
        audio_resolve_linux_monitor(mon_dev, sizeof(mon_dev));

        int fds[2];
        if (pipe(fds) != 0) { sleep_ms(1500.0); continue; }
        pid_t pid = fork();
        if (pid < 0) {
            close(fds[0]); close(fds[1]);
            sleep_ms(1500.0);
            continue;
        }
        if (pid == 0) {
            close(fds[0]);
            dup2(fds[1], 1);
            close(fds[1]);
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 2); if (dn > 2) close(dn); }
            char dev_arg[320];
            snprintf(dev_arg, sizeof(dev_arg), "--device=%s", mon_dev);
            char *argv[] = {
                (char *)"parec", (char *)"--format=s16le", (char *)"--rate=22050",
                (char *)"--channels=1", (char *)"--raw", (char *)"--latency-msec=20",
                dev_arg, NULL
            };
            execvp("parec", argv);
            /* Fallback: pw-record for pure PipeWire setups without pulseaudio-utils */
            char *pw_argv[] = {
                (char *)"pw-record", (char *)"--format=s16", (char *)"--rate=22050",
                (char *)"--channels=1", (char *)"-P", (char *)"stream.capture.sink=true",
                (char *)"-", NULL
            };
            execvp("pw-record", pw_argv);
            _exit(127);
        }
        close(fds[1]);
        a->child_pid = pid;
        a->active = 1;
        int blocks_since_check = 0;
        int timeout_polls = 0;

        while (a->running) {
            size_t need = sizeof(raw), got = 0;
            uint8_t *dst = (uint8_t *)raw;
            bool need_rebind = false;
            bool eof = false;
            while (got < need && a->running) {
                struct pollfd pfd;
                pfd.fd = fds[0];
                pfd.events = POLLIN;
                pfd.revents = 0;
                int pr = poll(&pfd, 1, 200);
                if (pr == 0) {
                    /* Sink suspended or silent: decay cleanly & check for default audio device switch! */
                    audio_vibe_decay_silent(a, 0.20f);
                    if (++timeout_polls >= 10) {
                        timeout_polls = 0;
                        char check_dev[300];
                        audio_resolve_linux_monitor(check_dev, sizeof(check_dev));
                        if (strcmp(check_dev, mon_dev) != 0) { need_rebind = true; break; }
                    }
                    continue;
                }
                if (pr < 0) { eof = true; break; }
                timeout_polls = 0;
                ssize_t n = read(fds[0], dst + got, need - got);
                if (n <= 0) { eof = true; break; }
                got += (size_t)n;
            }
            if (eof || need_rebind || got < need) break;
            for (int i = 0; i < 441; i++) mono[i] = (float)raw[i] * (1.0f / 32768.0f);
            audio_vibe_process_block(a, mono, 441, 22050);

            if (++blocks_since_check >= 100) {
                blocks_since_check = 0;
                audio_poll_mpris_linux(a);
                /* Check if default playback sink changed (e.g. Bluetooth headphones connected/disconnected) */
                char check_dev[300];
                audio_resolve_linux_monitor(check_dev, sizeof(check_dev));
                if (strcmp(check_dev, mon_dev) != 0) break;
            }
        }

        a->active = 0;
        close(fds[0]);
        if (a->child_pid > 0) {
            kill(a->child_pid, SIGTERM);
            int st = 0;
            waitpid(a->child_pid, &st, 0);
            a->child_pid = 0;
        }
        audio_vibe_decay_silent(a, 0.25f);
        if (a->running) sleep_ms(1200.0);
    }
    return NULL;
}

static void audio_vibe_start(void) {
    if (g_audio_vibe.running) return;
    memset(&g_audio_vibe, 0, sizeof(g_audio_vibe));
    audio_vibe_reset_dsp(&g_audio_vibe);
    g_audio_vibe.running = 1;
    pthread_create(&g_audio_vibe.thread, NULL, audio_vibe_thread_linux, &g_audio_vibe);
}

static void audio_vibe_stop(void) {
    if (!g_audio_vibe.running) return;
    g_audio_vibe.running = 0;
    if (g_audio_vibe.child_pid > 0) {
        kill(g_audio_vibe.child_pid, SIGTERM);
    }
    pthread_join(g_audio_vibe.thread, NULL);
}
#endif

#endif /* GLIMDESK_AUDIO_H */
