/*
 * GazeDesk Cross-Platform System Audio Loopback Analyzer
 * Captures live desktop audio (music, YouTube, Spotify, games) at ~0.1% CPU
 * so the desktop cat vibes, head-bobs, bounces ears, and pulses on every beat.
 *   - Windows 10/11: Native WASAPI Loopback (IAudioClient + IAudioCaptureClient)
 *   - Linux:         PipeWire / PulseAudio monitor stream via parec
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
    volatile float level;   /* 0..1 smoothed overall energy */
    volatile float bass;    /* 0..1 smoothed low-frequency bass energy */
    volatile float beat;    /* 0..1 punchy beat/kick onset pulse */
    volatile float phase;   /* continuous groove phase for side-to-side head sway */
    volatile int active;    /* 1 if loopback capture stream is connected */
    volatile int running;
    /* Internal DSP state (audio thread only) */
    float lp_state;
    float peak_env;
    float bass_avg;
    float cur_level;
    float cur_bass;
    float cur_beat;
    float cur_phase;
    float groove_dir;
#ifdef _WIN32
    HANDLE thread;
#else
    pthread_t thread;
    volatile pid_t child_pid;
#endif
} AudioVibe;

static AudioVibe g_audio_vibe;

static void audio_vibe_reset_dsp(AudioVibe *a) {
    a->lp_state = 0.0f;
    a->peak_env = 0.05f;
    a->bass_avg = 0.05f;
    a->cur_level = 0.0f;
    a->cur_bass = 0.0f;
    a->cur_beat = 0.0f;
    a->groove_dir = 1.0f;
}

static void audio_vibe_decay_silent(AudioVibe *a) {
    a->cur_level *= 0.80f;
    a->cur_bass *= 0.78f;
    a->cur_beat *= 0.72f;
    if (a->cur_level < 0.002f) a->cur_level = 0.0f;
    if (a->cur_bass < 0.002f) a->cur_bass = 0.0f;
    if (a->cur_beat < 0.002f) a->cur_beat = 0.0f;
    a->level = a->cur_level;
    a->bass = a->cur_bass;
    a->beat = a->cur_beat;
}

static void audio_vibe_process_block(AudioVibe *a, const float *mono, int n, int sample_rate) {
    if (n <= 0 || sample_rate <= 0) return;

    float alpha_lp = (2.0f * 3.14159265f * 185.0f) / (float)sample_rate;
    if (alpha_lp > 0.65f) alpha_lp = 0.65f;

    float sum_sq = 0.0f;
    float sum_bass_sq = 0.0f;
    float lp = a->lp_state;

    for (int i = 0; i < n; i++) {
        float s = mono[i];
        lp += alpha_lp * (s - lp);
        sum_sq += s * s;
        sum_bass_sq += lp * lp;
    }
    a->lp_state = lp;

    float rms = sqrtf(sum_sq / (float)n);
    float bass_rms = sqrtf(sum_bass_sq / (float)n);

    if (rms < 0.0035f) {
        a->peak_env = a->peak_env * 0.995f + 0.04f * 0.005f;
        audio_vibe_decay_silent(a);
        return;
    }

    /* Adaptive peak tracking so both quiet lo-fi and loud tracks vibe naturally */
    float dt_scale = (float)n / (float)sample_rate / 0.020f;
    if (dt_scale < 0.25f) dt_scale = 0.25f;
    if (dt_scale > 3.0f) dt_scale = 3.0f;

    a->peak_env *= powf(0.990f, dt_scale);
    if (rms > a->peak_env) a->peak_env = rms;
    float denom = a->peak_env > 0.025f ? a->peak_env : 0.025f;

    float norm_lvl = (rms / denom) * 0.88f;
    float norm_bass = (bass_rms / (denom * 0.78f)) * 0.96f;
    if (norm_lvl > 1.0f) norm_lvl = 1.0f;
    if (norm_bass > 1.0f) norm_bass = 1.0f;

    /* Beat / kick transient detector */
    float prev_avg = a->bass_avg;
    a->bass_avg = a->bass_avg * 0.88f + norm_bass * 0.12f;
    float punch = norm_bass - prev_avg * 1.18f;
    if (punch > 0.055f && norm_bass > 0.16f) {
        float hit = punch * 3.1f + 0.34f;
        if (hit > 1.0f) hit = 1.0f;
        if (hit > a->cur_beat) a->cur_beat = hit;
    } else {
        a->cur_beat *= powf(0.76f, dt_scale);
    }

    float atk_l = norm_lvl > a->cur_level ? 0.42f : 0.15f;
    float atk_b = norm_bass > a->cur_bass ? 0.52f : 0.18f;
    a->cur_level += (norm_lvl - a->cur_level) * atk_l;
    a->cur_bass += (norm_bass - a->cur_bass) * atk_b;

    /* Advance musical groove phase smoothly with energy + beat kicks */
    a->cur_phase += (0.045f + 0.145f * a->cur_level + 0.20f * a->cur_beat) * dt_scale;
    if (a->cur_phase > 6283.185f) a->cur_phase -= 6283.185f;

    a->level = a->cur_level;
    a->bass = a->cur_bass;
    a->beat = a->cur_beat;
    a->phase = a->cur_phase;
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

        HRESULT hr = CoCreateInstance(&GD_CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                                      &GD_IID_IMMDeviceEnumerator, (void **)&en);
        if (SUCCEEDED(hr) && en) {
            hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &dev);
        }
        if (SUCCEEDED(hr) && dev) {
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
            bool is_pcm16 = (!is_float && wf->wBitsPerSample == 16);

            while (a->running) {
                Sleep(15);
                UINT32 pkt_len = 0;
                hr = IAudioCaptureClient_GetNextPacketSize(cap, &pkt_len);
                if (FAILED(hr)) break;
                if (pkt_len == 0) {
                    audio_vibe_decay_silent(a);
                    continue;
                }
                while (pkt_len > 0 && a->running) {
                    BYTE *data = NULL;
                    UINT32 frames = 0;
                    DWORD flags = 0;
                    hr = IAudioCaptureClient_GetBuffer(cap, &data, &frames, &flags, NULL, NULL);
                    if (FAILED(hr)) { pkt_len = 0; break; }

                    if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                        audio_vibe_decay_silent(a);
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
                        } else if (is_pcm16) {
                            const int16_t *ip = (const int16_t *)data;
                            for (int i = 0; i < n; i++) {
                                float s = 0.0f;
                                for (int c = 0; c < channels; c++) s += (float)ip[i * channels + c] * (1.0f / 32768.0f);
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
            audio_vibe_decay_silent(a);
            Sleep(1200);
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

#else /* LINUX (PipeWire / PulseAudio monitor via parec) */

static void *audio_vibe_thread_linux(void *arg) {
    AudioVibe *a = (AudioVibe *)arg;
    int16_t raw[320];
    float mono[320];

    while (a->running) {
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
            char *argv[] = {
                (char *)"parec", (char *)"--format=s16le", (char *)"--rate=16000",
                (char *)"--channels=1", (char *)"--raw", (char *)"--latency-msec=25",
                (char *)"--device=@DEFAULT_MONITOR@", NULL
            };
            execvp("parec", argv);
            _exit(127);
        }
        close(fds[1]);
        a->child_pid = pid;
        a->active = 1;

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
            audio_vibe_process_block(a, mono, 320, 16000);
        }

        a->active = 0;
        close(fds[0]);
        if (a->child_pid > 0) {
            kill(a->child_pid, SIGTERM);
            int st = 0;
            waitpid(a->child_pid, &st, 0);
            a->child_pid = 0;
        }
        audio_vibe_decay_silent(a);
        if (a->running) sleep_ms(2000.0);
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
