/*
 * GazeDesk Cross-Platform System Audio Loopback & Music Intelligence Engine
 * Captures live desktop audio (Spotify, YouTube, browsers, players, games) at ~0.2% CPU
 * and extracts 3-band spectrum (bass / mid / treble), spectral-flux beat onsets,
 * real-time BPM tempo locking, musical mood, and active media track title.
 *
 *   - Windows 10/11: Native WASAPI Loopback (with automatic default-device hot-switch)
 *   - Linux:         PulseAudio / PipeWire monitor via pactl + parec (with pw-record fallback)
 *
 * Licensed under the GNU General Public License v3.0 (GPL-3.0).
 */

#ifndef GAZEDESK_AUDIO_H
#define GAZEDESK_AUDIO_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    volatile float level;    /* 0..1 smoothed overall musical energy */
    volatile float bass;     /* 0..1 sub/kick bass energy (20-185 Hz) */
    volatile float mid;      /* 0..1 melody/vocals energy (185-2200 Hz) */
    volatile float treble;   /* 0..1 hi-hat/sparkle energy (2200+ Hz) */
    volatile float beat;     /* 0..1 punchy kick/onset impulse */
    volatile float phase;    /* tempo-locked continuous groove phase (radians) */
    volatile float bpm;      /* estimated tempo in BPM (0 when quiet) */
    volatile int mood;       /* 0=quiet, 1=chill, 2=groove, 3=hype, 4=drop */
    volatile int active;     /* 1 if loopback capture stream is connected */
    volatile int running;
    char track[160];         /* best-effort "Artist - Title" or app name */

    /* Internal DSP state (audio thread only) */
    float lp1_state;         /* 2-pole low-pass stage 1 (185 Hz) */
    float lp2_state;         /* 2-pole low-pass stage 2 (185 Hz) */
    float mid_lp1;           /* 2-pole mid-cutoff stage 1 (2200 Hz) */
    float mid_lp2;           /* 2-pole mid-cutoff stage 2 (2200 Hz) */
    float peak_env;
    float bass_avg;
    float mid_avg;
    float flux_avg;
    float prev_bass_e;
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
    float ibi_hist[8];
    int ibi_count;
    int ibi_idx;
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
    a->lp1_state = 0.0f;
    a->lp2_state = 0.0f;
    a->mid_lp1 = 0.0f;
    a->mid_lp2 = 0.0f;
    a->peak_env = 0.04f;
    a->bass_avg = 0.05f;
    a->mid_avg = 0.05f;
    a->flux_avg = 0.02f;
    a->prev_bass_e = 0.0f;
    a->cur_level = 0.0f;
    a->cur_bass = 0.0f;
    a->cur_mid = 0.0f;
    a->cur_treble = 0.0f;
    a->cur_beat = 0.0f;
    a->cur_bpm = 0.0f;
    a->last_beat_sec = -10.0;
    a->silent_sec = 0.0;
    a->ibi_count = 0;
    a->ibi_idx = 0;
}

static void audio_vibe_decay_silent(AudioVibe *a, float dt_sec) {
    float k = powf(0.18f, dt_sec * 4.0f);
    a->cur_level *= k;
    a->cur_bass *= k;
    a->cur_mid *= k;
    a->cur_treble *= k;
    a->cur_beat *= powf(0.08f, dt_sec * 5.0f);
    if (a->cur_level < 0.003f) a->cur_level = 0.0f;
    if (a->cur_bass < 0.003f) a->cur_bass = 0.0f;
    if (a->cur_mid < 0.003f) a->cur_mid = 0.0f;
    if (a->cur_treble < 0.003f) a->cur_treble = 0.0f;
    if (a->cur_beat < 0.003f) a->cur_beat = 0.0f;
    a->silent_sec += dt_sec;
    if (a->silent_sec > 2.8) {
        a->cur_bpm = 0.0f;
        a->ibi_count = 0;
        a->mood = 0;
    }
    a->level = a->cur_level;
    a->bass = a->cur_bass;
    a->mid = a->cur_mid;
    a->treble = a->cur_treble;
    a->beat = a->cur_beat;
    a->bpm = a->cur_bpm;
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

static void audio_vibe_process_block(AudioVibe *a, const float *mono, int n, int sample_rate) {
    if (n <= 0 || sample_rate <= 0) return;

    float dt_sec = (float)n / (float)sample_rate;
    a->elapsed_sec += (double)dt_sec;

    /* 2-pole crossover filters: Bass (<185 Hz), Mid (185-2200 Hz), Treble (>2200 Hz) */
    float a_bass = 1.0f - expf(-2.0f * 3.14159265f * 185.0f / (float)sample_rate);
    float a_mid  = 1.0f - expf(-2.0f * 3.14159265f * 2200.0f / (float)sample_rate);
    if (a_bass > 0.75f) a_bass = 0.75f;
    if (a_mid > 0.92f) a_mid = 0.92f;

    float sum_sq = 0.0f, sum_bass = 0.0f, sum_mid = 0.0f, sum_treb = 0.0f;
    float lp1 = a->lp1_state, lp2 = a->lp2_state;
    float mp1 = a->mid_lp1, mp2 = a->mid_lp2;

    for (int i = 0; i < n; i++) {
        float s = mono[i];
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
    a->lp1_state = lp1; a->lp2_state = lp2;
    a->mid_lp1 = mp1;   a->mid_lp2 = mp2;

    float inv_n = 1.0f / (float)n;
    float rms = sqrtf(sum_sq * inv_n);
    float bass_rms = sqrtf(sum_bass * inv_n);
    float mid_rms  = sqrtf(sum_mid * inv_n);
    float treb_rms = sqrtf(sum_treb * inv_n);

    if (rms < 0.0018f) {
        a->peak_env = a->peak_env * 0.994f + 0.025f * 0.006f;
        audio_vibe_decay_silent(a, dt_sec);
        return;
    }
    a->silent_sec = 0.0;

    /* Smooth Automatic Gain Control (AGC) so quiet lo-fi and loud tracks both hit 0..1 */
    float dt_scale = dt_sec / 0.020f;
    if (dt_scale < 0.25f) dt_scale = 0.25f;
    if (dt_scale > 3.5f) dt_scale = 3.5f;

    a->peak_env *= powf(0.992f, dt_scale);
    if (rms > a->peak_env) a->peak_env = a->peak_env * 0.35f + rms * 0.65f;
    float denom = a->peak_env > 0.012f ? a->peak_env : 0.012f;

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
    float punch = (norm_bass - prev_bavg * 1.14f) + flux * 0.85f;
    bool is_beat = (punch > 0.085f && norm_bass > 0.18f && since_beat > 0.24);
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

    /* Fast attack, musical release per band */
    a->cur_level  += (norm_lvl  - a->cur_level)  * (norm_lvl  > a->cur_level  ? 0.48f : 0.16f);
    a->cur_bass   += (norm_bass - a->cur_bass)   * (norm_bass > a->cur_bass   ? 0.58f : 0.19f);
    a->cur_mid    += (norm_mid  - a->cur_mid)    * (norm_mid  > a->cur_mid    ? 0.46f : 0.16f);
    a->cur_treble += (norm_treb - a->cur_treble) * (norm_treb > a->cur_treble ? 0.52f : 0.20f);

    /* Tempo-locked groove phase: advances at real song BPM (half-note sway = pi rad/beat) */
    float eff_bpm = a->cur_bpm >= 60.0f ? a->cur_bpm : (92.0f + 42.0f * a->cur_level);
    float rad_per_sec = (eff_bpm / 60.0f) * 3.14159265f;
    a->cur_phase += rad_per_sec * dt_sec * (0.45f + 0.55f * a->cur_level + 0.25f * a->cur_beat);
    if (a->cur_phase > 6283.185f) a->cur_phase -= 6283.185f;

    /* Classify current musical mood so companion adapts its energy */
    int next_mood = 1; /* chill */
    if (a->cur_level < 0.04f) {
        next_mood = 0;
    } else if (a->cur_bass > 0.72f && a->cur_beat > 0.55f && a->cur_level > 0.65f) {
        next_mood = 4; /* drop */
    } else if (a->cur_level > 0.52f && (a->cur_treble > 0.42f || a->cur_bpm > 122.0f)) {
        next_mood = 3; /* hype */
    } else if (a->cur_bass > 0.26f || a->cur_bpm > 75.0f) {
        next_mood = 2; /* groove */
    }

    a->level  = a->cur_level;
    a->bass   = a->cur_bass;
    a->mid    = a->cur_mid;
    a->treble = a->cur_treble;
    a->beat   = a->cur_beat;
    a->phase  = a->cur_phase;
    a->bpm    = a->cur_bpm;
    a->mood   = next_mood;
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

typedef struct {
    char found[160];
} WinTrackScan;

static BOOL CALLBACK audio_enum_media_win(HWND hwnd, LPARAM lp) {
    WinTrackScan *sc = (WinTrackScan *)lp;
    if (sc->found[0]) return FALSE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t wt[256];
    int len = GetWindowTextW(hwnd, wt, 255);
    if (len < 3) return TRUE;
    wt[len] = 0;
    char utf8[384];
    int n = WideCharToMultiByte(CP_UTF8, 0, wt, -1, utf8, sizeof(utf8), NULL, NULL);
    if (n <= 1) return TRUE;
    /* Match well-known music/video players without touching unrelated windows */
    const char *tags[] = {
        " - YouTube", " - Spotify", " - SoundCloud", " - Apple Music",
        " - VLC media player", " - MusicBee", " - foobar2000", " - Tidal", " - Deezer", NULL
    };
    for (int i = 0; tags[i]; i++) {
        char *hit = strstr(utf8, tags[i]);
        if (hit && hit > utf8) {
            *hit = '\0';
            /* Trim leading notification badge like "(2) " */
            char *s = utf8;
            if (*s == '(') {
                char *c = strchr(s, ')');
                if (c && c - s < 6) { s = c + 1; while (*s == ' ') s++; }
            }
            snprintf(sc->found, sizeof(sc->found), "%.155s", s);
            return FALSE;
        }
    }
    return TRUE;
}

static void audio_poll_track_win(AudioVibe *a) {
    if (a->cur_level < 0.02f) {
        a->track[0] = '\0';
        return;
    }
    WinTrackScan sc;
    memset(&sc, 0, sizeof(sc));
    EnumWindows(audio_enum_media_win, (LPARAM)&sc);
    snprintf(a->track, sizeof(a->track), "%.155s", sc.found);
}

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
            int track_ticks = 0;

            while (a->running) {
                Sleep(15);
                UINT32 pkt_len = 0;
                hr = IAudioCaptureClient_GetNextPacketSize(cap, &pkt_len);
                if (FAILED(hr)) break;

                if (++track_ticks >= 140) {
                    track_ticks = 0;
                    audio_poll_track_win(a);
                }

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

static void audio_poll_track_linux(AudioVibe *a) {
    if (a->cur_level < 0.02f) {
        a->track[0] = '\0';
        return;
    }
    /* Fast check: playerctl if installed, else active sink-input app name via pactl */
    FILE *p = popen("playerctl metadata --format '{{artist}} - {{title}}' 2>/dev/null", "r");
    if (p) {
        char buf[192] = {0};
        if (fgets(buf, sizeof(buf), p)) {
            size_t len = strlen(buf);
            while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' || buf[len - 1] == ' '))
                buf[--len] = '\0';
            if (len > 3 && strcmp(buf, " - ") != 0) {
                snprintf(a->track, sizeof(a->track), "%.155s", buf);
                pclose(p);
                return;
            }
        }
        pclose(p);
    }
    FILE *p2 = popen("pactl list sink-inputs 2>/dev/null | grep -m1 -E 'media\\.name|application\\.name' | cut -d'\"' -f2", "r");
    if (p2) {
        char buf[192] = {0};
        if (fgets(buf, sizeof(buf), p2)) {
            size_t len = strlen(buf);
            while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' || buf[len - 1] == ' '))
                buf[--len] = '\0';
            if (len > 1 && strcmp(buf, "AudioStream") != 0) {
                snprintf(a->track, sizeof(a->track), "%.155s", buf);
                pclose(p2);
                return;
            }
        }
        pclose(p2);
    }
}

static void *audio_vibe_thread_linux(void *arg) {
    AudioVibe *a = (AudioVibe *)arg;
    int16_t raw[320];
    float mono[320];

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

        while (a->running) {
            size_t need = sizeof(raw), got = 0;
            uint8_t *dst = (uint8_t *)raw;
            while (got < need && a->running) {
                ssize_t n = read(fds[0], dst + got, need - got);
                if (n <= 0) { got = 0; break; }
                got += (size_t)n;
            }
            if (got < need) break;
            for (int i = 0; i < 320; i++) mono[i] = (float)raw[i] * (1.0f / 32768.0f);
            audio_vibe_process_block(a, mono, 320, 22050);

            if (++blocks_since_check >= 160) {
                blocks_since_check = 0;
                audio_poll_track_linux(a);
                /* If default sink changed while silent (e.g. Bluetooth headphones connected), reconnect! */
                if (a->silent_sec > 2.5) {
                    char check_dev[300];
                    audio_resolve_linux_monitor(check_dev, sizeof(check_dev));
                    if (strcmp(check_dev, mon_dev) != 0) break;
                }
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

#endif /* GAZEDESK_AUDIO_H */
