/*
 * GazeDesk Studio — Unified Zero-Dependency Native Server & GUI Launcher
 * Embedded into gazedesk_engine.c so both Linux (AppImage) and Windows (.exe) ship as
 * a single self-contained native binary with zero Python or external runtime required.
 */

#ifndef GAZEDESK_STUDIO_H
#define GAZEDESK_STUDIO_H

#include "gazedesk_web_assets.h"

#ifdef _WIN32
typedef SOCKET ve_sock_t;
#define VE_INVALID_SOCK INVALID_SOCKET
#define ve_close_sock(s) closesocket(s)
#else
#include <netinet/tcp.h>
typedef int ve_sock_t;
#define VE_INVALID_SOCK (-1)
#define ve_close_sock(s) close(s)
#endif

static volatile int g_studio_server_running = 0;
static volatile double g_studio_last_hit_ms = 0.0;
static ve_sock_t g_studio_listen_sock = VE_INVALID_SOCK;

#ifdef _WIN32
static CRITICAL_SECTION g_studio_lock;
static bool g_studio_lock_init = false;
static void studio_lock_init(void) {
    if (!g_studio_lock_init) { InitializeCriticalSection(&g_studio_lock); g_studio_lock_init = true; }
}
static void studio_lock(void) { studio_lock_init(); EnterCriticalSection(&g_studio_lock); }
static void studio_unlock(void) { LeaveCriticalSection(&g_studio_lock); }
#else
static pthread_mutex_t g_studio_lock = PTHREAD_MUTEX_INITIALIZER;
static void studio_lock_init(void) {}
static void studio_lock(void) { pthread_mutex_lock(&g_studio_lock); }
static void studio_unlock(void) { pthread_mutex_unlock(&g_studio_lock); }
#endif

#ifdef _WIN32
static wchar_t *ve_utf8_to_wide(const char *s) {
    if (!s) return NULL;
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (len <= 0) return NULL;
    wchar_t *w = (wchar_t *)malloc((size_t)len * sizeof(wchar_t));
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, len);
    return w;
}

static void ve_wide_to_utf8(const wchar_t *w, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!w) return;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)cap, NULL, NULL);
}

static FILE *ve_fopen(const char *path, const char *mode) {
    wchar_t *wp = ve_utf8_to_wide(path);
    wchar_t *wm = ve_utf8_to_wide(mode);
    FILE *f = (wp && wm) ? _wfopen(wp, wm) : NULL;
    free(wp);
    free(wm);
    return f;
}

static bool ve_file_exists(const char *path) {
    wchar_t *wp = ve_utf8_to_wide(path);
    if (!wp) return false;
    DWORD attr = GetFileAttributesW(wp);
    free(wp);
    return (attr != INVALID_FILE_ATTRIBUTES) && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

static void ve_unlink(const char *path) {
    wchar_t *wp = ve_utf8_to_wide(path);
    if (wp) { DeleteFileW(wp); free(wp); }
}

static bool ve_replace_file(const char *tmp_path, const char *dst_path) {
    wchar_t *wt = ve_utf8_to_wide(tmp_path);
    wchar_t *wd = ve_utf8_to_wide(dst_path);
    BOOL ok = (wt && wd) ? MoveFileExW(wt, wd, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) : FALSE;
    free(wt);
    free(wd);
    return ok != FALSE;
}

static void ve_mkdir_p(const char *path) {
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    size_t len = strlen(tmp);
    for (size_t i = 0; i < len; i++) {
        if ((tmp[i] == '\\' || tmp[i] == '/') && i > 0) {
            if (i == 2 && tmp[1] == ':') continue;
            char c = tmp[i];
            tmp[i] = '\0';
            wchar_t *w = ve_utf8_to_wide(tmp);
            if (w) { CreateDirectoryW(w, NULL); free(w); }
            tmp[i] = c;
        }
    }
    wchar_t *w = ve_utf8_to_wide(tmp);
    if (w) { CreateDirectoryW(w, NULL); free(w); }
}
#else
static FILE *ve_fopen(const char *path, const char *mode) { return fopen(path, mode); }
static bool ve_file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}
static void ve_unlink(const char *path) { unlink(path); }
static bool ve_replace_file(const char *tmp_path, const char *dst_path) {
    return rename(tmp_path, dst_path) == 0;
}
static void ve_mkdir_p(const char *path) {
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    size_t len = strlen(tmp);
    for (size_t i = 1; i < len; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            mkdir(tmp, 0755);
            tmp[i] = '/';
        }
    }
    mkdir(tmp, 0755);
}
#endif

static void studio_get_config_dir(char *out, size_t cap) {
#ifdef _WIN32
    wchar_t wbase[MAX_PATH] = {0};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", wbase, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        n = GetEnvironmentVariableW(L"USERPROFILE", wbase, MAX_PATH);
        char base[1024] = ".";
        if (n > 0 && n < MAX_PATH) ve_wide_to_utf8(wbase, base, sizeof(base));
        snprintf(out, cap, "%s\\AppData\\Roaming\\gazedesk", base);
    } else {
        char base[1024];
        ve_wide_to_utf8(wbase, base, sizeof(base));
        snprintf(out, cap, "%s\\gazedesk", base);
    }
#else
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) {
        snprintf(out, cap, "%s/gazedesk", xdg);
    } else {
        const char *home = getenv("HOME");
        snprintf(out, cap, "%s/.config/gazedesk", (home && home[0]) ? home : "/tmp");
    }
#endif
    ve_mkdir_p(out);
}

static void studio_get_runtime_dir(char *out, size_t cap) {
#ifdef _WIN32
    wchar_t wbase[MAX_PATH] = {0};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", wbase, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        n = GetEnvironmentVariableW(L"TEMP", wbase, MAX_PATH);
    }
    char base[1024] = ".";
    if (n > 0 && n < MAX_PATH) ve_wide_to_utf8(wbase, base, sizeof(base));
    snprintf(out, cap, "%s\\gazedesk", base);
#else
    const char *xdg = getenv("XDG_RUNTIME_DIR");
    if (xdg && xdg[0]) {
        snprintf(out, cap, "%s/gazedesk", xdg);
    } else {
        const char *state = getenv("XDG_STATE_HOME");
        if (state && state[0]) {
            snprintf(out, cap, "%s/gazedesk", state);
        } else {
            const char *home = getenv("HOME");
            snprintf(out, cap, "%s/.local/state/gazedesk", (home && home[0]) ? home : "/tmp");
        }
    }
#endif
    ve_mkdir_p(out);
}

static void studio_get_config_path(char *out, size_t cap) {
    char dir[960];
    studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\config.json", dir);
#else
    snprintf(out, cap, "%s/config.json", dir);
#endif
}

static void studio_get_bg_raw_path(char *out, size_t cap) {
    char dir[960];
    studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\bg_image.raw", dir);
#else
    snprintf(out, cap, "%s/bg_image.raw", dir);
#endif
}

static void studio_get_bg_jpg_path(char *out, size_t cap) {
    char dir[960];
    studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\bg_image.jpg", dir);
#else
    snprintf(out, cap, "%s/bg_image.jpg", dir);
#endif
}

static bool studio_safe_char_id(const char *id) {
    if (!id || !id[0]) return false;
    size_t n = 0;
    for (const char *p = id; *p; p++, n++) {
        if (n >= 48) return false;
        unsigned char c = (unsigned char)*p;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    return n > 0;
}

static void studio_query_param(const char *query, const char *key, char *out, size_t cap) {
    out[0] = '\0';
    if (!query || !key || !cap) return;
    size_t klen = strlen(key);
    const char *p = query;
    while (*p) {
        if (strncmp(p, key, klen) == 0 && p[klen] == '=') {
            p += klen + 1;
            size_t w = 0;
            while (*p && *p != '&' && w + 1 < cap) {
                if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
                    char hx[3] = { p[1], p[2], 0 };
                    out[w++] = (char)strtol(hx, NULL, 16);
                    p += 3;
                } else if (*p == '+') {
                    out[w++] = ' ';
                    p++;
                } else {
                    out[w++] = *p++;
                }
            }
            out[w] = '\0';
            return;
        }
        const char *amp = strchr(p, '&');
        if (!amp) break;
        p = amp + 1;
    }
}

static void studio_get_chars_index_path(char *out, size_t cap) {
    char dir[960];
    studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\characters.json", dir);
#else
    snprintf(out, cap, "%s/characters.json", dir);
#endif
}

static void studio_get_char_data_path(const char *id, char *out, size_t cap) {
    char dir[960], cdir[1024];
    studio_get_config_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(cdir, sizeof(cdir), "%s\\characters", dir);
    ve_mkdir_p(cdir);
    snprintf(out, cap, "%s\\%s.vgch", cdir, id);
#else
    snprintf(cdir, sizeof(cdir), "%s/characters", dir);
    ve_mkdir_p(cdir);
    snprintf(out, cap, "%s/%s.vgch", cdir, id);
#endif
}

static char *ve_read_file_alloc(const char *path, size_t *out_len);
static bool ve_write_file_atomic(const char *path, const void *data, size_t len);
static void ve_json_escape(const char *src, char *dst, size_t cap);

static void studio_upsert_char_index(const char *id, const char *name, uint8_t color_mode, uint8_t eye_count, uint8_t eye_shape) {
    char ip[1100];
    studio_get_chars_index_path(ip, sizeof(ip));
    size_t old_len = 0;
    char *old = ve_read_file_alloc(ip, &old_len);

    char ename[128];
    ve_json_escape(name, ename, sizeof(ename));
    char new_entry[320];
    snprintf(new_entry, sizeof(new_entry),
        "{\"id\":\"%s\",\"name\":\"%s\",\"color_mode\":%u,\"eye_count\":%u,\"eye_shape\":%u}",
        id, ename, (unsigned)color_mode, (unsigned)eye_count, (unsigned)eye_shape);

    size_t cap = old_len + 1024;
    char *out = (char *)malloc(cap);
    if (!out) { free(old); return; }
    size_t w = 0;
    out[w++] = '[';
    bool first = true;

    if (old) {
        const char *p = old;
        while ((p = strchr(p, '{')) != NULL) {
            const char *end = strchr(p, '}');
            if (!end) break;
            size_t elen = (size_t)(end - p + 1);
            char *tmp = (char *)malloc(elen + 1);
            if (tmp) {
                memcpy(tmp, p, elen); tmp[elen] = '\0';
                char eid[64] = {0};
                json_str(tmp, "id", eid, sizeof(eid));
                if (eid[0] && strcmp(eid, id) != 0) {
                    if (!first) out[w++] = ',';
                    memcpy(out + w, tmp, elen); w += elen;
                    first = false;
                }
                free(tmp);
            }
            p = end + 1;
        }
    }
    if (!first) out[w++] = ',';
    size_t nlen = strlen(new_entry);
    memcpy(out + w, new_entry, nlen); w += nlen;
    out[w++] = ']';
    out[w] = '\0';

    ve_write_file_atomic(ip, out, w);
    free(out);
    free(old);
}

static void studio_remove_char_index(const char *id) {
    char ip[1100];
    studio_get_chars_index_path(ip, sizeof(ip));
    size_t old_len = 0;
    char *old = ve_read_file_alloc(ip, &old_len);
    if (!old) return;

    char *out = (char *)malloc(old_len + 32);
    if (!out) { free(old); return; }
    size_t w = 0;
    out[w++] = '[';
    bool first = true;
    const char *p = old;
    while ((p = strchr(p, '{')) != NULL) {
        const char *end = strchr(p, '}');
        if (!end) break;
        size_t elen = (size_t)(end - p + 1);
        char *tmp = (char *)malloc(elen + 1);
        if (tmp) {
            memcpy(tmp, p, elen); tmp[elen] = '\0';
            char eid[64] = {0};
            json_str(tmp, "id", eid, sizeof(eid));
            if (eid[0] && strcmp(eid, id) != 0) {
                if (!first) out[w++] = ',';
                memcpy(out + w, tmp, elen); w += elen;
                first = false;
            }
            free(tmp);
        }
        p = end + 1;
    }
    out[w++] = ']';
    out[w] = '\0';
    ve_write_file_atomic(ip, out, w);
    free(out);
    free(old);
}

static void studio_get_state_path(char *out, size_t cap) {
    char dir[960];
    studio_get_runtime_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\daemon.json", dir);
#else
    snprintf(out, cap, "%s/daemon.json", dir);
#endif
}

static void studio_get_trigger_path(char *out, size_t cap) {
    char dir[960];
    studio_get_runtime_dir(dir, sizeof(dir));
#ifdef _WIN32
    snprintf(out, cap, "%s\\trigger.cmd", dir);
#else
    snprintf(out, cap, "%s/trigger.cmd", dir);
#endif
}

static void studio_get_self_exe(char *out, size_t cap) {
#ifdef _WIN32
    wchar_t wpath[1024] = {0};
    GetModuleFileNameW(NULL, wpath, 1024);
    ve_wide_to_utf8(wpath, out, cap);
#else
    const char *appimg = getenv("APPIMAGE");
    if (appimg && appimg[0] && access(appimg, X_OK) == 0) {
        snprintf(out, cap, "%s", appimg);
        return;
    }
    ssize_t n = readlink("/proc/self/exe", out, cap - 1);
    if (n > 0) out[n] = '\0';
    else snprintf(out, cap, "gazedesk");
#endif
}

static char *ve_read_file_alloc(const char *path, size_t *out_len) {
    FILE *f = ve_fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    if (sz < 0 || sz > 16 * 1024 * 1024) { fclose(f); return NULL; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);
    if (out_len) *out_len = rd;
    return buf;
}

static bool ve_write_file_atomic(const char *path, const void *data, size_t len) {
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    FILE *f = ve_fopen(tmp, "wb");
    if (!f) return false;
    bool ok = (len == 0) || (fwrite(data, 1, len, f) == len);
    fclose(f);
    if (!ok) { ve_unlink(tmp); return false; }
    if (!ve_replace_file(tmp, path)) { ve_unlink(tmp); return false; }
    return true;
}

static char *studio_ensure_config_text(size_t *out_len) {
    char cfg_path[1024];
    studio_get_config_path(cfg_path, sizeof(cfg_path));
    size_t n = 0;
    char *txt = ve_read_file_alloc(cfg_path, &n);
    if (txt && n > 2) {
        if (out_len) *out_len = n;
        return txt;
    }
    free(txt);
    ve_write_file_atomic(cfg_path, VE_DEFAULT_CONFIG_JSON, VE_DEFAULT_CONFIG_JSON_LEN);
    char *copy = (char *)malloc(VE_DEFAULT_CONFIG_JSON_LEN + 1);
    if (!copy) return NULL;
    memcpy(copy, VE_DEFAULT_CONFIG_JSON, VE_DEFAULT_CONFIG_JSON_LEN);
    copy[VE_DEFAULT_CONFIG_JSON_LEN] = '\0';
    if (out_len) *out_len = VE_DEFAULT_CONFIG_JSON_LEN;
    return copy;
}

static bool studio_pid_alive(long pid) {
    if (pid <= 0) return false;
#ifdef _WIN32
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
    if (!h) return false;
    DWORD code = 0;
    BOOL ok = GetExitCodeProcess(h, &code);
    CloseHandle(h);
    return ok && code == STILL_ACTIVE;
#else
    return kill((pid_t)pid, 0) == 0;
#endif
}

static long studio_get_daemon_pid(void) {
    char sp[1024];
    studio_get_state_path(sp, sizeof(sp));
    size_t len = 0;
    char *txt = ve_read_file_alloc(sp, &len);
    if (!txt) return 0;
    long pid = (long)json_float(txt, "pid", 0.0f);
    free(txt);
    if (pid > 0 && studio_pid_alive(pid)) return pid;
    ve_unlink(sp);
    return 0;
}

static void studio_write_daemon_state(long pid) {
    char sp[1024], cfg_path[1024];
    studio_get_state_path(sp, sizeof(sp));
    studio_get_config_path(cfg_path, sizeof(cfg_path));

    /* Escape backslashes for JSON on Windows */
    char esc[2048];
    size_t j = 0;
    for (size_t i = 0; cfg_path[i] && j + 2 < sizeof(esc); i++) {
        if (cfg_path[i] == '\\' || cfg_path[i] == '"') esc[j++] = '\\';
        esc[j++] = cfg_path[i];
    }
    esc[j] = '\0';

    char buf[2560];
#ifdef _WIN32
    const char *plat = "windows-native";
#else
    const char *plat = "linux-native";
#endif
    int n = snprintf(buf, sizeof(buf),
        "{\n  \"pid\": %ld,\n  \"engine\": \"native\",\n  \"platform\": \"%s\",\n  \"config_path\": \"%s\"\n}\n",
        pid, plat, esc);
    if (n > 0) ve_write_file_atomic(sp, buf, (size_t)n);
}

static void studio_clear_daemon_state_if_pid(long my_pid) {
    char sp[1024];
    studio_get_state_path(sp, sizeof(sp));
    size_t len = 0;
    char *txt = ve_read_file_alloc(sp, &len);
    if (!txt) return;
    long pid = (long)json_float(txt, "pid", 0.0f);
    free(txt);
    if (pid == my_pid || pid <= 0) ve_unlink(sp);
}

static bool studio_stop_wallpaper(void) {
    char sp[1024];
    studio_get_state_path(sp, sizeof(sp));
    long pid = studio_get_daemon_pid();
    if (pid <= 0) {
        ve_unlink(sp);
        return false;
    }
#ifdef _WIN32
    HANDLE hStop = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\GazeDeskStopEvent");
    if (hStop) {
        SetEvent(hStop);
        CloseHandle(hStop);
    }
    HANDLE hProc = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, (DWORD)pid);
    if (hProc) {
        if (WaitForSingleObject(hProc, 2000) == WAIT_TIMEOUT) {
            TerminateProcess(hProc, 0);
            WaitForSingleObject(hProc, 1000);
        }
        CloseHandle(hProc);
    }
    InvalidateRect(NULL, NULL, TRUE);
#else
    kill((pid_t)pid, SIGTERM);
    double deadline = now_ms() + 2500.0;
    while (now_ms() < deadline && studio_pid_alive(pid)) sleep_ms(50.0);
    if (studio_pid_alive(pid)) kill((pid_t)pid, SIGKILL);
#endif
    ve_unlink(sp);
    return true;
}

static bool studio_reload_wallpaper(void) {
    long pid = studio_get_daemon_pid();
    if (pid <= 0) return false;
#ifdef _WIN32
    HANDLE hRel = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\GazeDeskReloadEvent");
    if (hRel) {
        SetEvent(hRel);
        CloseHandle(hRel);
    }
    return true;
#else
    return kill((pid_t)pid, SIGUSR1) == 0;
#endif
}

static long studio_spawn_wallpaper(void) {
    char exe[1024], cfg[1024], trig[1024];
    studio_get_self_exe(exe, sizeof(exe));
    studio_get_config_path(cfg, sizeof(cfg));
    studio_get_trigger_path(trig, sizeof(trig));
    studio_stop_wallpaper();

#ifdef _WIN32
    (void)cfg;
    (void)trig;
    char cmd_utf8[1200];
    snprintf(cmd_utf8, sizeof(cmd_utf8), "\"%s\" --wallpaper", exe);
    wchar_t *wcmd = ve_utf8_to_wide(cmd_utf8);
    if (!wcmd) return 0;

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    BOOL ok = CreateProcessW(
        NULL, wcmd, NULL, NULL, FALSE,
        CREATE_NEW_PROCESS_GROUP,
        NULL, NULL, &si, &pi
    );
    free(wcmd);
    if (!ok) return 0;
    long pid = (long)pi.dwProcessId;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    studio_write_daemon_state(pid);
    return pid;
#else
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        setsid();
        /* Double fork so parent never needs waitpid and daemon is cleanly orphaned */
        pid_t pid2 = fork();
        if (pid2 < 0) _exit(1);
        if (pid2 > 0) _exit(0);
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, 0);
            dup2(devnull, 1);
            dup2(devnull, 2);
            if (devnull > 2) close(devnull);
        }
        /* Close listen socket if inherited */
        if (g_studio_listen_sock >= 0) close(g_studio_listen_sock);
        char *argv[] = { exe, (char *)"--wallpaper", (char *)"--config", cfg, (char *)"--trigger-file", trig, NULL };
        execv(exe, argv);
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    /* Wait briefly for grandchild to write daemon.json */
    double deadline = now_ms() + 1800.0;
    while (now_ms() < deadline) {
        long dpid = studio_get_daemon_pid();
        if (dpid > 0) return dpid;
        sleep_ms(40.0);
    }
    return studio_get_daemon_pid();
#endif
}

static bool studio_send_trigger(const char *action) {
    if (!action || !action[0]) return false;
    char trig[1024];
    studio_get_trigger_path(trig, sizeof(trig));
    char line[80];
    int n = snprintf(line, sizeof(line), "%s\n", action);
    if (n <= 0) return false;
    return ve_write_file_atomic(trig, line, (size_t)n);
}

static bool studio_get_autostart(void) {
#ifdef _WIN32
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hk) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, cb = 0;
    LONG rc = RegQueryValueExW(hk, L"GazeDesk", NULL, &type, NULL, &cb);
    RegCloseKey(hk);
    return rc == ERROR_SUCCESS && cb > 0;
#else
    char path[1024];
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) snprintf(path, sizeof(path), "%s/autostart/gazedesk.desktop", xdg);
    else {
        const char *home = getenv("HOME");
        snprintf(path, sizeof(path), "%s/.config/autostart/gazedesk.desktop", (home && home[0]) ? home : "/tmp");
    }
    return ve_file_exists(path);
#endif
}

static bool studio_set_autostart(bool enabled) {
#ifdef _WIN32
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hk) != ERROR_SUCCESS)
        return studio_get_autostart();
    if (!enabled) {
        RegDeleteValueW(hk, L"GazeDesk");
        RegCloseKey(hk);
        return false;
    }
    char exe[1024], cmd[1200];
    studio_get_self_exe(exe, sizeof(exe));
    snprintf(cmd, sizeof(cmd), "\"%s\" --wallpaper", exe);
    wchar_t *wcmd = ve_utf8_to_wide(cmd);
    if (wcmd) {
        RegSetValueExW(hk, L"GazeDesk", 0, REG_SZ, (const BYTE *)wcmd, (DWORD)((wcslen(wcmd) + 1) * sizeof(wchar_t)));
        free(wcmd);
    }
    RegCloseKey(hk);
    return true;
#else
    char dir[1024], path[1080];
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) snprintf(dir, sizeof(dir), "%s/autostart", xdg);
    else {
        const char *home = getenv("HOME");
        snprintf(dir, sizeof(dir), "%s/.config/autostart", (home && home[0]) ? home : "/tmp");
    }
    snprintf(path, sizeof(path), "%s/gazedesk.desktop", dir);
    if (!enabled) {
        ve_unlink(path);
        return false;
    }
    ve_mkdir_p(dir);
    char exe[1024];
    studio_get_self_exe(exe, sizeof(exe));
    char content[2048];
    int n = snprintf(content, sizeof(content),
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=GazeDesk\n"
        "Comment=Interactive cursor-tracking desktop wallpaper\n"
        "Exec=\"%s\" --wallpaper\n"
        "Icon=gazedesk\n"
        "X-GNOME-Autostart-enabled=true\n",
        exe);
    if (n > 0) ve_write_file_atomic(path, content, (size_t)n);
    return true;
#endif
}

static void studio_get_screen_size(int *out_w, int *out_h) {
    static int cached_w = 0, cached_h = 0;
    if (cached_w > 0 && cached_h > 0) { *out_w = cached_w; *out_h = cached_h; return; }
    int w = 1920, h = 1080;
#ifdef _WIN32
    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    if (sw >= 640 && sh >= 360) { w = sw; h = sh; }
#else
    Display *d = XOpenDisplay(NULL);
    if (d) {
        int scr = DefaultScreen(d);
        int sw = DisplayWidth(d, scr);
        int sh = DisplayHeight(d, scr);
        if (sw >= 640 && sh >= 360) { w = sw; h = sh; }
        XCloseDisplay(d);
    }
#endif
    cached_w = w; cached_h = h;
    *out_w = w; *out_h = h;
}

static void studio_format_status_json(char *out, size_t cap) {
    long pid = studio_get_daemon_pid();
    bool running = pid > 0;
    bool autostart = studio_get_autostart();
    int sw = 1920, sh = 1080;
    studio_get_screen_size(&sw, &sh);
#ifdef _WIN32
    const char *plat = "windows-native";
#else
    const char *plat = "linux-native";
#endif
    if (running) {
        snprintf(out, cap,
            "{\"running\":true,\"pid\":%ld,\"engine\":\"native\",\"platform\":\"%s\",\"autostart\":%s,\"version\":\"%s\",\"repo\":\"%s\",\"screen_w\":%d,\"screen_h\":%d}",
            pid, plat, autostart ? "true" : "false", GAZEDESK_VERSION, GAZEDESK_GITHUB_REPO, sw, sh);
    } else {
        snprintf(out, cap,
            "{\"running\":false,\"pid\":null,\"engine\":null,\"platform\":\"%s\",\"autostart\":%s,\"version\":\"%s\",\"repo\":\"%s\",\"screen_w\":%d,\"screen_h\":%d}",
            plat, autostart ? "true" : "false", GAZEDESK_VERSION, GAZEDESK_GITHUB_REPO, sw, sh);
    }
}

/* ==================== NATIVE SELF-UPDATER (GITHUB RELEASES) ==================== */

static int ve_compare_semver(const char *a, const char *b) {
    int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;
    if (a && (*a == 'v' || *a == 'V')) a++;
    if (b && (*b == 'v' || *b == 'V')) b++;
    if (a) sscanf(a, "%d.%d.%d", &a1, &a2, &a3);
    if (b) sscanf(b, "%d.%d.%d", &b1, &b2, &b3);
    if (a1 != b1) return a1 > b1 ? 1 : -1;
    if (a2 != b2) return a2 > b2 ? 1 : -1;
    if (a3 != b3) return a3 > b3 ? 1 : -1;
    return 0;
}

static bool ve_url_is_trusted_release(const char *url) {
    if (!url) return false;
    char prefix1[160];
    snprintf(prefix1, sizeof(prefix1), "https://github.com/%s/", GAZEDESK_GITHUB_REPO);
    if (strncmp(url, prefix1, strlen(prefix1)) == 0) return true;
    if (strncmp(url, "https://objects.githubusercontent.com/", 38) == 0) return true;
    if (strncmp(url, "https://release-assets.githubusercontent.com/", 45) == 0) return true;
    return false;
}

static void ve_json_escape(const char *src, char *dst, size_t cap) {
    size_t w = 0;
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    for (size_t i = 0; src[i] && w + 6 < cap; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') { dst[w++] = '\\'; dst[w++] = (char)c; }
        else if (c == '\n') { dst[w++] = '\\'; dst[w++] = 'n'; }
        else if (c == '\r') { continue; }
        else if (c == '\t') { dst[w++] = ' '; }
        else if (c < 32) { continue; }
        else { dst[w++] = (char)c; }
    }
    dst[w] = '\0';
}

#ifdef _WIN32
static bool studio_https_fetch(const char *url, char **out_mem, size_t *out_len, const char *dst_file, char *err_buf, size_t err_cap) {
    if (out_mem) *out_mem = NULL;
    if (out_len) *out_len = 0;
    wchar_t *wurl = ve_utf8_to_wide(url);
    if (!wurl) { snprintf(err_buf, err_cap, "Invalid URL"); return false; }

    URL_COMPONENTSW uc;
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {0}, path[2048] = {0};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(wurl, 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) {
        free(wurl);
        snprintf(err_buf, err_cap, "HTTPS URL parse failed");
        return false;
    }
    free(wurl);

    HINTERNET hSess = WinHttpOpen(L"GazeDesk-Updater/2.1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSess) { snprintf(err_buf, err_cap, "WinHttpOpen failed (%lu)", GetLastError()); return false; }
    WinHttpSetTimeouts(hSess, 10000, 10000, 15000, 60000);
    DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hSess, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

    HINTERNET hConn = WinHttpConnect(hSess, host, uc.nPort ? uc.nPort : INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConn) {
        snprintf(err_buf, err_cap, "Connect failed (%lu)", GetLastError());
        WinHttpCloseHandle(hSess);
        return false;
    }
    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", path[0] ? path : L"/", NULL,
                                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hReq) {
        snprintf(err_buf, err_cap, "Request open failed (%lu)", GetLastError());
        WinHttpCloseHandle(hConn); WinHttpCloseHandle(hSess);
        return false;
    }
    WinHttpAddRequestHeaders(hReq, L"Accept: application/vnd.github+json\r\n", (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

    bool ok = false;
    if (WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(hReq, NULL)) {
        DWORD status = 0, st_sz = sizeof(status);
        WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &st_sz, WINHTTP_NO_HEADER_INDEX);
        if (status == 200) {
            FILE *fp = NULL;
            char *buf = NULL;
            size_t cap = 65536, used = 0;
            size_t limit = dst_file ? (64u * 1024u * 1024u) : (512u * 1024u);
            if (dst_file) {
                fp = ve_fopen(dst_file, "wb");
                if (!fp) snprintf(err_buf, err_cap, "Cannot write staging file");
            } else {
                buf = (char *)malloc(cap);
            }
            if (fp || buf) {
                ok = true;
                BYTE chunk[16384];
                DWORD got = 0;
                while (WinHttpReadData(hReq, chunk, sizeof(chunk), &got) && got > 0) {
                    if (used + got > limit) { ok = false; snprintf(err_buf, err_cap, "Download too large"); break; }
                    if (fp) {
                        if (fwrite(chunk, 1, got, fp) != got) { ok = false; snprintf(err_buf, err_cap, "Disk write error"); break; }
                    } else {
                        if (used + got + 1 >= cap) {
                            while (used + got + 1 >= cap) cap *= 2;
                            char *nb = (char *)realloc(buf, cap);
                            if (!nb) { ok = false; break; }
                            buf = nb;
                        }
                        memcpy(buf + used, chunk, got);
                    }
                    used += got;
                }
                if (fp) {
                    fclose(fp);
                    if (!ok) ve_unlink(dst_file);
                } else {
                    if (ok) { buf[used] = '\0'; *out_mem = buf; if (out_len) *out_len = used; }
                    else free(buf);
                }
            }
        } else {
            snprintf(err_buf, err_cap, "GitHub HTTP %lu", (unsigned long)status);
        }
    } else {
        snprintf(err_buf, err_cap, "Network error (%lu)", GetLastError());
    }
    WinHttpCloseHandle(hReq);
    WinHttpCloseHandle(hConn);
    WinHttpCloseHandle(hSess);
    return ok;
}
#else
static bool studio_https_fetch(const char *url, char **out_mem, size_t *out_len, const char *dst_file, char *err_buf, size_t err_cap) {
    if (out_mem) *out_mem = NULL;
    if (out_len) *out_len = 0;
    if (dst_file) {
        pid_t pid = fork();
        if (pid < 0) { snprintf(err_buf, err_cap, "fork failed"); return false; }
        if (pid == 0) {
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
            char *argv[] = {
                (char *)"curl", (char *)"-fsSL", (char *)"--connect-timeout", (char *)"10",
                (char *)"--max-time", (char *)"90", (char *)"-A", (char *)"GazeDesk-Updater/2.1",
                (char *)"-o", (char *)dst_file, (char *)url, NULL
            };
            execvp("curl", argv);
            _exit(127);
        }
        int st = 0;
        waitpid(pid, &st, 0);
        if (WIFEXITED(st) && WEXITSTATUS(st) == 0) return true;
        ve_unlink(dst_file);
        snprintf(err_buf, err_cap, "Download failed (curl exit %d)", WIFEXITED(st) ? WEXITSTATUS(st) : -1);
        return false;
    } else {
        int fds[2];
        if (pipe(fds) != 0) { snprintf(err_buf, err_cap, "pipe failed"); return false; }
        pid_t pid = fork();
        if (pid < 0) { close(fds[0]); close(fds[1]); snprintf(err_buf, err_cap, "fork failed"); return false; }
        if (pid == 0) {
            close(fds[0]);
            dup2(fds[1], 1);
            close(fds[1]);
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 2); if (dn > 2) close(dn); }
            char *argv[] = {
                (char *)"curl", (char *)"-fsSL", (char *)"--connect-timeout", (char *)"10",
                (char *)"--max-time", (char *)"20", (char *)"-A", (char *)"GazeDesk-Updater/2.1",
                (char *)"-H", (char *)"Accept: application/vnd.github+json",
                (char *)url, NULL
            };
            execvp("curl", argv);
            _exit(127);
        }
        close(fds[1]);
        size_t cap = 65536, used = 0;
        char *buf = (char *)malloc(cap);
        bool ok = buf != NULL;
        ssize_t n;
        char chunk[4096];
        while (ok && (n = read(fds[0], chunk, sizeof(chunk))) > 0) {
            if (used + (size_t)n >= 512u * 1024u) { ok = false; break; }
            if (used + (size_t)n + 1 >= cap) {
                cap *= 2;
                char *nb = (char *)realloc(buf, cap);
                if (!nb) { ok = false; break; }
                buf = nb;
            }
            memcpy(buf + used, chunk, (size_t)n);
            used += (size_t)n;
        }
        close(fds[0]);
        int st = 0;
        waitpid(pid, &st, 0);
        if (ok && WIFEXITED(st) && WEXITSTATUS(st) == 0 && used > 2) {
            buf[used] = '\0';
            *out_mem = buf;
            if (out_len) *out_len = used;
            return true;
        }
        free(buf);
        snprintf(err_buf, err_cap, "GitHub check failed (offline or no release yet)");
        return false;
    }
}
#endif

static bool ve_ends_with_ci(const char *s, const char *suffix) {
    size_t sl = strlen(s), su = strlen(suffix);
    if (sl < su) return false;
    const char *p = s + (sl - su);
    for (size_t i = 0; i < su; i++) {
        if (tolower((unsigned char)p[i]) != tolower((unsigned char)suffix[i])) return false;
    }
    return true;
}

typedef struct {
    bool ok;
    bool update_available;
    char latest_version[64];
    char download_url[512];
    char release_url[512];
    char notes[2048];
    char error[160];
} UpdateCheckResult;

static void json_str_unescape(const char *scope, const char *key, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    const char *p = find_json_key(scope, key);
    if (!p || *p != '"') return;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\' && p[1]) {
            p++;
            if (*p == 'n') out[n++] = '\n';
            else if (*p == 'r') { /* skip CR */ }
            else if (*p == 't') out[n++] = ' ';
            else if (*p == '"' || *p == '\\' || *p == '/') out[n++] = *p;
            else out[n++] = *p;
            p++;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
}

static void studio_check_github_update(UpdateCheckResult *res) {
    memset(res, 0, sizeof(*res));
    char api_url[256];
    snprintf(api_url, sizeof(api_url), "https://api.github.com/repos/%s/releases/latest", GAZEDESK_GITHUB_REPO);

    char *json = NULL;
    size_t jlen = 0;
    if (!studio_https_fetch(api_url, &json, &jlen, NULL, res->error, sizeof(res->error))) {
        return;
    }

    char tag[64] = {0};
    json_str(json, "tag_name", tag, sizeof(tag));
    const char *ver = (tag[0] == 'v' || tag[0] == 'V') ? tag + 1 : tag;
    snprintf(res->latest_version, sizeof(res->latest_version), "%s", ver[0] ? ver : GAZEDESK_VERSION);
    json_str(json, "html_url", res->release_url, sizeof(res->release_url));
    json_str_unescape(json, "body", res->notes, sizeof(res->notes));

    /* Find matching platform asset download URL in release assets */
#ifdef _WIN32
    const char *want_suffix = "GazeDesk.exe";
#else
    const char *want_suffix = "GazeDesk-x86_64.AppImage";
#endif
    const char *scan = json;
    while ((scan = strstr(scan, "\"browser_download_url\"")) != NULL) {
        const char *val = find_json_key(scan, "browser_download_url");
        if (val && *val == '"') {
            val++;
            char candidate[512];
            size_t n = 0;
            while (*val && *val != '"' && n + 1 < sizeof(candidate)) candidate[n++] = *val++;
            candidate[n] = '\0';
            if (ve_ends_with_ci(candidate, want_suffix)) {
                snprintf(res->download_url, sizeof(res->download_url), "%s", candidate);
                break;
            }
        }
        scan += 22;
    }

    free(json);
    res->ok = true;
    res->update_available = (ve_compare_semver(res->latest_version, GAZEDESK_VERSION) > 0) && (res->download_url[0] != '\0');
}

typedef struct {
    char exe_path[1024];
    char new_path[1100];
    bool was_running;
} UpdateApplyJob;

#ifdef _WIN32
static DWORD WINAPI studio_apply_update_thread(LPVOID arg) {
    UpdateApplyJob *job = (UpdateApplyJob *)arg;
    sleep_ms(400.0);
    studio_stop_wallpaper();
    sleep_ms(250.0);

    char rdir[1024], bat[1100];
    studio_get_runtime_dir(rdir, sizeof(rdir));
    snprintf(bat, sizeof(bat), "%s\\apply_update.cmd", rdir);

    FILE *f = ve_fopen(bat, "wb");
    if (f) {
        fprintf(f,
            "@echo off\r\n"
            "chcp 65001 >nul\r\n"
            "setlocal\r\n"
            "set \"TARGET=%s\"\r\n"
            "set \"NEWFILE=%s\"\r\n"
            "timeout /t 1 /nobreak >nul\r\n"
            "for /L %%%%i in (1,1,25) do (\r\n"
            "  move /Y \"%%NEWFILE%%\" \"%%TARGET%%\" >nul 2>&1\r\n"
            "  if not exist \"%%NEWFILE%%\" goto launched\r\n"
            "  ping 127.0.0.1 -n 2 >nul\r\n"
            ")\r\n"
            ":launched\r\n"
            "%s"
            "start \"\" \"%%TARGET%%\"\r\n"
            "del \"%%~f0\" >nul 2>&1\r\n",
            job->exe_path, job->new_path,
            job->was_running ? "start \"\" \"%TARGET%\" --wallpaper\r\n" : "");
        fclose(f);

        char cmd[1300];
        snprintf(cmd, sizeof(cmd), "cmd.exe /c \"\"%s\"\"", bat);
        wchar_t *wcmd = ve_utf8_to_wide(cmd);
        if (wcmd) {
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            if (CreateProcessW(NULL, wcmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
            free(wcmd);
        }
    }
    free(job);
    ExitProcess(0);
    return 0;
}
#else
static void *studio_apply_update_thread(void *arg) {
    UpdateApplyJob *job = (UpdateApplyJob *)arg;
    sleep_ms(400.0);
    studio_stop_wallpaper();
    sleep_ms(200.0);

    chmod(job->new_path, 0755);
    if (rename(job->new_path, job->exe_path) == 0) {
        if (job->was_running) {
            pid_t p1 = fork();
            if (p1 == 0) {
                setsid();
                if (g_studio_listen_sock >= 0) close(g_studio_listen_sock);
                int dn = open("/dev/null", O_RDWR);
                if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
                char *argv[] = { job->exe_path, (char *)"--wallpaper", NULL };
                execv(job->exe_path, argv);
                _exit(127);
            }
            sleep_ms(250.0);
        }
        pid_t p2 = fork();
        if (p2 == 0) {
            setsid();
            if (g_studio_listen_sock >= 0) close(g_studio_listen_sock);
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
            char *argv[] = { job->exe_path, NULL };
            execv(job->exe_path, argv);
            _exit(127);
        }
    }
    free(job);
    _exit(0);
    return NULL;
}
#endif

static bool studio_verify_staged_binary(const char *path, char *err_buf, size_t err_cap) {
    FILE *f = ve_fopen(path, "rb");
    if (!f) { snprintf(err_buf, err_cap, "Staged file missing"); return false; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    unsigned char hdr[4] = {0};
    size_t rd = fread(hdr, 1, 4, f);
    fclose(f);
    if (sz < 150000 || rd < 4) {
        snprintf(err_buf, err_cap, "Downloaded file too small (%ld bytes)", sz);
        return false;
    }
#ifdef _WIN32
    if (hdr[0] != 'M' || hdr[1] != 'Z') {
        snprintf(err_buf, err_cap, "Invalid Windows executable header");
        return false;
    }
#else
    if (!(hdr[0] == 0x7f && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F')) {
        snprintf(err_buf, err_cap, "Invalid Linux AppImage/ELF header");
        return false;
    }
#endif
    return true;
}

/* ==================== EMBEDDED LOOPBACK HTTP SERVER ==================== */

static int ve_send_all(ve_sock_t sock, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    size_t sent = 0;
    while (sent < len) {
        int n = (int)send(sock, p + sent, (int)(len - sent), 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

static void ve_http_send(ve_sock_t sock, int status, const char *reason, const char *ctype, const void *body, size_t len) {
    char hdr[512];
    int hn = snprintf(hdr, sizeof(hdr),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        status, reason, ctype, len);
    if (hn <= 0) return;
    if (body && len > 0 && len <= 4096) {
        char combined[4608];
        memcpy(combined, hdr, (size_t)hn);
        memcpy(combined + hn, body, len);
        ve_send_all(sock, combined, (size_t)hn + len);
    } else {
        ve_send_all(sock, hdr, (size_t)hn);
        if (body && len > 0) ve_send_all(sock, body, len);
    }
}

static int ve_strncasecmp_ascii(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb || ca == 0) return ca - cb;
    }
    return 0;
}

static size_t parse_content_length(const char *hdrs) {
    const char *p = hdrs;
    while (*p) {
        if (ve_strncasecmp_ascii(p, "content-length:", 15) == 0) {
            p += 15;
            while (*p == ' ' || *p == '\t') p++;
            long v = strtol(p, NULL, 10);
            return (v > 0 && v <= 16 * 1024 * 1024) ? (size_t)v : 0;
        }
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }
    return 0;
}

static void handle_http_client(ve_sock_t sock) {
    g_studio_last_hit_ms = now_ms();

    size_t cap = 16384, used = 0;
    char *req = (char *)malloc(cap);
    if (!req) { ve_close_sock(sock); return; }

    char *hdr_end = NULL;
    size_t content_len = 0;
    size_t header_bytes = 0;

    while (used < 16 * 1024 * 1024 + 8192) {
        if (used + 4096 >= cap) {
            size_t need = hdr_end ? (header_bytes + content_len + 16) : (cap * 2);
            if (need < cap * 2) need = cap * 2;
            if (need > 16 * 1024 * 1024 + 16384) need = 16 * 1024 * 1024 + 16384;
            cap = need;
            char *nb = (char *)realloc(req, cap);
            if (!nb) { free(req); ve_close_sock(sock); return; }
            req = nb;
        }
        int r = (int)recv(sock, req + used, (int)(cap - used - 1), 0);
        if (r <= 0) break;
        used += (size_t)r;
        req[used] = '\0';

        if (!hdr_end) {
            hdr_end = strstr(req, "\r\n\r\n");
            if (hdr_end) {
                header_bytes = (size_t)(hdr_end - req) + 4;
                content_len = parse_content_length(req);
            }
        }
        if (hdr_end && used >= header_bytes + content_len) break;
    }

    if (!hdr_end) {
        free(req);
        ve_close_sock(sock);
        return;
    }

    char method[16] = {0}, raw_path[256] = {0};
    sscanf(req, "%15s %255s", method, raw_path);
    const char *query = "";
    char *q = strchr(raw_path, '?');
    if (q) { *q = '\0'; query = q + 1; }

    const char *body = req + header_bytes;
    size_t body_len = used > header_bytes ? (used - header_bytes) : 0;
    if (body_len > content_len && content_len > 0) body_len = content_len;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(raw_path, "/") == 0 || strcmp(raw_path, "/studio") == 0) {
            ve_http_send(sock, 200, "OK", "text/html; charset=utf-8", VE_STUDIO_HTML, VE_STUDIO_HTML_LEN);
        } else if (strcmp(raw_path, "/preview") == 0 || strcmp(raw_path, "/eye.html") == 0) {
            ve_http_send(sock, 200, "OK", "text/html; charset=utf-8", VE_EYE_HTML, VE_EYE_HTML_LEN);
        } else if (strcmp(raw_path, "/favicon.ico") == 0) {
            ve_http_send(sock, 204, "No Content", "image/x-icon", NULL, 0);
        } else if (strcmp(raw_path, "/api/meta") == 0) {
            ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", VE_META_JSON, VE_META_JSON_LEN);
        } else if (strcmp(raw_path, "/api/config") == 0) {
            studio_lock();
            size_t clen = 0;
            char *cfg = studio_ensure_config_text(&clen);
            studio_unlock();
            if (cfg) {
                ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", cfg, clen);
                free(cfg);
            } else {
                ve_http_send(sock, 500, "Internal Server Error", "application/json", "{\"error\":\"read failed\"}", 23);
            }
        } else if (strcmp(raw_path, "/api/status") == 0) {
            char st[512];
            studio_lock();
            studio_format_status_json(st, sizeof(st));
            studio_unlock();
            ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", st, strlen(st));
        } else if (strcmp(raw_path, "/api/audio") == 0) {
            char e_trk[256], ab[512];
            ve_json_escape(g_audio_vibe.track, e_trk, sizeof(e_trk));
            int rn = snprintf(ab, sizeof(ab),
                "{\"active\":%s,\"level\":%.4f,\"bass\":%.4f,\"mid\":%.4f,\"treble\":%.4f,"
                "\"beat\":%.4f,\"phase\":%.4f,\"bpm\":%.1f,\"mood\":\"%s\",\"track\":\"%s\"}",
                g_audio_vibe.active ? "true" : "false",
                (double)g_audio_vibe.level, (double)g_audio_vibe.bass,
                (double)g_audio_vibe.mid, (double)g_audio_vibe.treble,
                (double)g_audio_vibe.beat, (double)g_audio_vibe.phase,
                (double)g_audio_vibe.bpm, audio_mood_name(g_audio_vibe.mood), e_trk);
            ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", ab, (size_t)rn);
        } else if (strcmp(raw_path, "/api/audio/stream") == 0) {
            const char *sse_hdr =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/event-stream\r\n"
                "Cache-Control: no-cache\r\n"
                "Connection: keep-alive\r\n\r\n";
            if (ve_send_all(sock, sse_hdr, strlen(sse_hdr)) == 0) {
                while (g_studio_server_running) {
                    char e_trk[256], ab[544];
                    ve_json_escape(g_audio_vibe.track, e_trk, sizeof(e_trk));
                    int rn = snprintf(ab, sizeof(ab),
                        "data: {\"active\":%s,\"level\":%.4f,\"bass\":%.4f,\"mid\":%.4f,\"treble\":%.4f,"
                        "\"beat\":%.4f,\"phase\":%.4f,\"bpm\":%.1f,\"mood\":\"%s\",\"track\":\"%s\"}\n\n",
                        g_audio_vibe.active ? "true" : "false",
                        (double)g_audio_vibe.level, (double)g_audio_vibe.bass,
                        (double)g_audio_vibe.mid, (double)g_audio_vibe.treble,
                        (double)g_audio_vibe.beat, (double)g_audio_vibe.phase,
                        (double)g_audio_vibe.bpm, audio_mood_name(g_audio_vibe.mood), e_trk);
                    if (rn <= 0 || ve_send_all(sock, ab, (size_t)rn) != 0) break;
                    g_studio_last_hit_ms = now_ms();
                    sleep_ms(75.0);
                }
            }
        } else if (strcmp(raw_path, "/api/update/check") == 0) {
            UpdateCheckResult ur;
            studio_check_github_update(&ur);
            char e_dl[640], e_rel[640], e_notes[3072], e_err[256], resp[5120];
            ve_json_escape(ur.download_url, e_dl, sizeof(e_dl));
            ve_json_escape(ur.release_url, e_rel, sizeof(e_rel));
            ve_json_escape(ur.notes, e_notes, sizeof(e_notes));
            ve_json_escape(ur.error, e_err, sizeof(e_err));
            int rn = snprintf(resp, sizeof(resp),
                "{\"ok\":%s,\"current_version\":\"%s\",\"latest_version\":\"%s\","
                "\"update_available\":%s,\"download_url\":\"%s\",\"release_url\":\"%s\","
                "\"notes\":\"%s\",\"error\":\"%s\",\"repo\":\"%s\"}",
                ur.ok ? "true" : "false", GAZEDESK_VERSION,
                ur.latest_version[0] ? ur.latest_version : GAZEDESK_VERSION,
                ur.update_available ? "true" : "false",
                e_dl, e_rel, e_notes, e_err, GAZEDESK_GITHUB_REPO);
            ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", resp, (size_t)rn);
        } else if (strcmp(raw_path, "/api/characters") == 0) {
            char cp[1100];
            studio_lock();
            studio_get_chars_index_path(cp, sizeof(cp));
            size_t clen = 0;
            char *cj = ve_read_file_alloc(cp, &clen);
            studio_unlock();
            if (cj && clen > 0) {
                ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", cj, clen);
                free(cj);
            } else {
                free(cj);
                ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", "[]", 2);
            }
        } else if (strcmp(raw_path, "/api/characters/data") == 0) {
            char cid[64] = {0};
            studio_query_param(query, "id", cid, sizeof(cid));
            if (!studio_safe_char_id(cid)) {
                ve_http_send(sock, 400, "Bad Request", "application/json", "{\"error\":\"bad id\"}", 18);
            } else {
                char dp[1150];
                studio_lock();
                studio_get_char_data_path(cid, dp, sizeof(dp));
                size_t dlen = 0;
                char *dat = ve_read_file_alloc(dp, &dlen);
                studio_unlock();
                if (dat && dlen >= 64) {
                    ve_http_send(sock, 200, "OK", "application/octet-stream", dat, dlen);
                    free(dat);
                } else {
                    free(dat);
                    ve_http_send(sock, 404, "Not Found", "application/json", "{\"error\":\"not found\"}", 21);
                }
            }
        } else if (strcmp(raw_path, "/api/bg-image") == 0) {
            char jp[1024];
            studio_lock();
            studio_get_bg_jpg_path(jp, sizeof(jp));
            size_t jlen = 0;
            char *jpg = ve_read_file_alloc(jp, &jlen);
            studio_unlock();
            if (jpg && jlen > 0) {
                ve_http_send(sock, 200, "OK", "image/jpeg", jpg, jlen);
                free(jpg);
            } else {
                free(jpg);
                ve_http_send(sock, 404, "Not Found", "application/json", "{\"error\":\"no image\"}", 20);
            }
        } else if (strcmp(raw_path, "/api/events") == 0) {
            studio_lock();
            size_t clen = 0;
            char *cfg = studio_ensure_config_text(&clen);
            studio_unlock();
            const char *sse_hdr =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/event-stream\r\n"
                "Cache-Control: no-cache\r\n"
                "Connection: close\r\n\r\n";
            ve_send_all(sock, sse_hdr, strlen(sse_hdr));
            if (cfg) {
                /* Flatten newlines for valid SSE data line */
                char *flat = (char *)malloc(clen + 32);
                if (flat) {
                    size_t w = 0;
                    memcpy(flat, "event: config\ndata: ", 20);
                    w = 20;
                    for (size_t i = 0; i < clen; i++) {
                        if (cfg[i] != '\r' && cfg[i] != '\n') flat[w++] = cfg[i];
                    }
                    flat[w++] = '\n';
                    flat[w++] = '\n';
                    ve_send_all(sock, flat, w);
                    free(flat);
                }
                free(cfg);
            }
        } else {
            const char *nf = "{\"error\":\"not found\"}";
            ve_http_send(sock, 404, "Not Found", "application/json", nf, strlen(nf));
        }
    } else if (strcmp(method, "POST") == 0) {
        char *body_str = (char *)malloc(body_len + 1);
        if (body_str) { memcpy(body_str, body, body_len); body_str[body_len] = '\0'; }

        if (strcmp(raw_path, "/api/apply") == 0 && body_str) {
            /* Trim leading whitespace and verify JSON object */
            const char *p = body_str;
            while (*p && isspace((unsigned char)*p)) p++;
            if (*p != '{') {
                const char *err = "{\"error\":\"invalid json\"}";
                ve_http_send(sock, 400, "Bad Request", "application/json", err, strlen(err));
            } else {
                char cfg_path[1024];
                studio_lock();
                studio_get_config_path(cfg_path, sizeof(cfg_path));
                ve_write_file_atomic(cfg_path, body_str, body_len);
                if (studio_get_daemon_pid() > 0) {
                    studio_reload_wallpaper();
                } else {
                    studio_spawn_wallpaper();
                }
                char st[512];
                studio_format_status_json(st, sizeof(st));
                studio_unlock();

                size_t resp_cap = body_len + strlen(st) + 64;
                char *resp = (char *)malloc(resp_cap);
                if (resp) {
                    int rn = snprintf(resp, resp_cap, "{\"config\":%s,\"status\":%s}", body_str, st);
                    ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", resp, (size_t)rn);
                    free(resp);
                }
            }
        } else if (strcmp(raw_path, "/api/stop") == 0) {
            char st[512];
            studio_lock();
            studio_stop_wallpaper();
            studio_format_status_json(st, sizeof(st));
            studio_unlock();
            ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", st, strlen(st));
        } else if (strcmp(raw_path, "/api/trigger") == 0 && body_str) {
            char action[48] = {0};
            json_str(body_str, "action", action, sizeof(action));
            studio_lock();
            studio_send_trigger(action);
            studio_unlock();
            const char *ok = "{\"ok\":true}";
            ve_http_send(sock, 200, "OK", "application/json", ok, strlen(ok));
        } else if (strcmp(raw_path, "/api/bg-image") == 0 && body_len >= 12 && memcmp(body, "VEBG", 4) == 0) {
            const uint8_t *ub = (const uint8_t *)body;
            uint32_t iw = (uint32_t)ub[4] | ((uint32_t)ub[5] << 8) | ((uint32_t)ub[6] << 16) | ((uint32_t)ub[7] << 24);
            uint32_t ih = (uint32_t)ub[8] | ((uint32_t)ub[9] << 8) | ((uint32_t)ub[10] << 16) | ((uint32_t)ub[11] << 24);
            size_t expect = 12u + (size_t)iw * (size_t)ih * 3u;
            if (iw >= 16 && iw <= 4096 && ih >= 16 && ih <= 4096 && body_len >= expect) {
                char rp[1024];
                studio_lock();
                studio_get_bg_raw_path(rp, sizeof(rp));
                bool ok = ve_write_file_atomic(rp, body, expect);
                studio_unlock();
                if (ok) {
                    char resp[96];
                    int rn = snprintf(resp, sizeof(resp), "{\"ok\":true,\"width\":%u,\"height\":%u}", iw, ih);
                    ve_http_send(sock, 200, "OK", "application/json", resp, (size_t)rn);
                } else {
                    ve_http_send(sock, 500, "Internal Server Error", "application/json", "{\"error\":\"write failed\"}", 24);
                }
            } else {
                ve_http_send(sock, 400, "Bad Request", "application/json", "{\"error\":\"invalid image\"}", 25);
            }
        } else if (strcmp(raw_path, "/api/bg-image-jpg") == 0 && body_len > 32 && body_len <= 8 * 1024 * 1024) {
            char jp[1024];
            studio_lock();
            studio_get_bg_jpg_path(jp, sizeof(jp));
            bool ok = ve_write_file_atomic(jp, body, body_len);
            studio_unlock();
            if (ok) ve_http_send(sock, 200, "OK", "application/json", "{\"ok\":true}", 11);
            else ve_http_send(sock, 500, "Internal Server Error", "application/json", "{\"error\":\"write failed\"}", 24);
        } else if (strcmp(raw_path, "/api/characters/save") == 0 && body_len >= 64 && body_len <= 1024 * 1024 && memcmp(body, "VGCH", 4) == 0) {
            char cid[64] = {0}, cname[80] = {0};
            studio_query_param(query, "id", cid, sizeof(cid));
            studio_query_param(query, "name", cname, sizeof(cname));
            if (!studio_safe_char_id(cid)) {
                ve_http_send(sock, 400, "Bad Request", "application/json", "{\"error\":\"bad id\"}", 18);
            } else {
                if (!cname[0]) snprintf(cname, sizeof(cname), "My Character");
                const uint8_t *ub = (const uint8_t *)body;
                uint16_t cw = (uint16_t)ub[4] | ((uint16_t)ub[5] << 8);
                uint16_t ch = (uint16_t)ub[6] | ((uint16_t)ub[7] << 8);
                size_t expect = 64u + (size_t)cw * (size_t)ch * 6u;
                if (cw >= 32 && cw <= 256 && ch >= 32 && ch <= 256 && body_len >= expect) {
                    char dp[1150];
                    studio_lock();
                    studio_get_char_data_path(cid, dp, sizeof(dp));
                    bool ok = ve_write_file_atomic(dp, body, expect);
                    if (ok) studio_upsert_char_index(cid, cname, ub[8], ub[9], ub[10]);
                    studio_unlock();
                    if (ok) {
                        char resp[192], ecname[128];
                        ve_json_escape(cname, ecname, sizeof(ecname));
                        int rn = snprintf(resp, sizeof(resp), "{\"ok\":true,\"id\":\"%s\",\"name\":\"%s\"}", cid, ecname);
                        ve_http_send(sock, 200, "OK", "application/json; charset=utf-8", resp, (size_t)rn);
                    } else {
                        ve_http_send(sock, 500, "Internal Server Error", "application/json", "{\"error\":\"write failed\"}", 24);
                    }
                } else {
                    ve_http_send(sock, 400, "Bad Request", "application/json", "{\"error\":\"invalid vgch\"}", 24);
                }
            }
        } else if (strcmp(raw_path, "/api/characters/delete") == 0) {
            char cid[64] = {0};
            studio_query_param(query, "id", cid, sizeof(cid));
            if (!studio_safe_char_id(cid)) {
                ve_http_send(sock, 400, "Bad Request", "application/json", "{\"error\":\"bad id\"}", 18);
            } else {
                char dp[1150];
                studio_lock();
                studio_get_char_data_path(cid, dp, sizeof(dp));
                ve_unlink(dp);
                studio_remove_char_index(cid);
                studio_unlock();
                ve_http_send(sock, 200, "OK", "application/json", "{\"ok\":true}", 11);
            }
        } else if (strcmp(raw_path, "/api/bg-image/clear") == 0) {
            char rp[1024], jp[1024];
            studio_lock();
            studio_get_bg_raw_path(rp, sizeof(rp));
            studio_get_bg_jpg_path(jp, sizeof(jp));
            ve_unlink(rp);
            ve_unlink(jp);
            studio_unlock();
            ve_http_send(sock, 200, "OK", "application/json", "{\"ok\":true}", 11);
        } else if (strcmp(raw_path, "/api/autostart") == 0 && body_str) {
            bool en = json_bool(body_str, "enabled", false);
            studio_lock();
            bool actual = studio_set_autostart(en);
            studio_unlock();
            char resp[64];
            int rn = snprintf(resp, sizeof(resp), "{\"autostart\":%s}", actual ? "true" : "false");
            ve_http_send(sock, 200, "OK", "application/json", resp, (size_t)rn);
        } else if (strcmp(raw_path, "/api/update/install") == 0) {
            char dl_url[512] = {0}, target_ver[64] = {0}, err_msg[192] = {0};
            if (body_str) {
                json_str(body_str, "download_url", dl_url, sizeof(dl_url));
                json_str(body_str, "version", target_ver, sizeof(target_ver));
            }
            if (!dl_url[0]) {
                UpdateCheckResult ur;
                studio_check_github_update(&ur);
                if (!ur.ok || !ur.download_url[0]) {
                    char e_err[256], resp[384];
                    ve_json_escape(ur.error[0] ? ur.error : "No release binary found", e_err, sizeof(e_err));
                    int rn = snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"%s\"}", e_err);
                    ve_http_send(sock, 200, "OK", "application/json", resp, (size_t)rn);
                    free(body_str); free(req); ve_close_sock(sock); return;
                }
                snprintf(dl_url, sizeof(dl_url), "%s", ur.download_url);
                snprintf(target_ver, sizeof(target_ver), "%s", ur.latest_version);
            }
            if (!ve_url_is_trusted_release(dl_url)) {
                const char *err = "{\"ok\":false,\"error\":\"Untrusted update URL\"}";
                ve_http_send(sock, 400, "Bad Request", "application/json", err, strlen(err));
            } else {
                UpdateApplyJob *job = (UpdateApplyJob *)calloc(1, sizeof(UpdateApplyJob));
                studio_get_self_exe(job->exe_path, sizeof(job->exe_path));
                snprintf(job->new_path, sizeof(job->new_path), "%s.new", job->exe_path);
                job->was_running = (studio_get_daemon_pid() > 0);

                bool dl_ok = studio_https_fetch(dl_url, NULL, NULL, job->new_path, err_msg, sizeof(err_msg));
                if (dl_ok) dl_ok = studio_verify_staged_binary(job->new_path, err_msg, sizeof(err_msg));
                if (!dl_ok) {
                    ve_unlink(job->new_path);
                    free(job);
                    char e_err[256], resp[384];
                    ve_json_escape(err_msg[0] ? err_msg : "Download failed", e_err, sizeof(e_err));
                    int rn = snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"%s\"}", e_err);
                    ve_http_send(sock, 200, "OK", "application/json", resp, (size_t)rn);
                } else {
                    char resp[192];
                    int rn = snprintf(resp, sizeof(resp),
                        "{\"ok\":true,\"restarting\":true,\"version\":\"%s\"}",
                        target_ver[0] ? target_ver : "latest");
                    ve_http_send(sock, 200, "OK", "application/json", resp, (size_t)rn);
#ifdef _WIN32
                    HANDLE th = CreateThread(NULL, 0, studio_apply_update_thread, job, 0, NULL);
                    if (th) CloseHandle(th);
#else
                    pthread_t th;
                    if (pthread_create(&th, NULL, studio_apply_update_thread, job) == 0) pthread_detach(th);
#endif
                }
            }
        } else {
            const char *nf = "{\"error\":\"not found\"}";
            ve_http_send(sock, 404, "Not Found", "application/json", nf, strlen(nf));
        }
        free(body_str);
    } else {
        const char *bad = "{\"error\":\"method not allowed\"}";
        ve_http_send(sock, 405, "Method Not Allowed", "application/json", bad, strlen(bad));
    }

    free(req);
    ve_close_sock(sock);
}

#ifdef _WIN32
static DWORD WINAPI client_thread_proc(LPVOID arg) {
    ve_sock_t sock = (ve_sock_t)(intptr_t)arg;
    handle_http_client(sock);
    return 0;
}

static DWORD WINAPI server_accept_proc(LPVOID arg) {
    (void)arg;
    while (g_studio_server_running) {
        ve_sock_t client = accept(g_studio_listen_sock, NULL, NULL);
        if (client == VE_INVALID_SOCK) {
            if (!g_studio_server_running) break;
            sleep_ms(10.0);
            continue;
        }
        int nd = 1;
        setsockopt(client, IPPROTO_TCP, TCP_NODELAY, (const char *)&nd, sizeof(nd));
        HANDLE th = CreateThread(NULL, 0, client_thread_proc, (LPVOID)(intptr_t)client, 0, NULL);
        if (th) CloseHandle(th);
        else handle_http_client(client);
    }
    return 0;
}
#else
static void *client_thread_proc(void *arg) {
    ve_sock_t sock = (ve_sock_t)(intptr_t)arg;
    handle_http_client(sock);
    return NULL;
}

static void *server_accept_proc(void *arg) {
    (void)arg;
    while (g_studio_server_running) {
        ve_sock_t client = accept(g_studio_listen_sock, NULL, NULL);
        if (client < 0) {
            if (!g_studio_server_running) break;
            if (errno == EINTR) continue;
            sleep_ms(10.0);
            continue;
        }
        int nd = 1;
        setsockopt(client, IPPROTO_TCP, TCP_NODELAY, (const char *)&nd, sizeof(nd));
        pthread_t th;
        if (pthread_create(&th, NULL, client_thread_proc, (void *)(intptr_t)client) == 0) {
            pthread_detach(th);
        } else {
            handle_http_client(client);
        }
    }
    return NULL;
}
#endif

static int studio_start_http_server(void) {
    studio_lock_init();
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 0;
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    ve_sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == VE_INVALID_SOCK) return 0;

    int opt = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0; /* ephemeral free port */

    if (bind(ls, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(ls, 32) != 0) {
        ve_close_sock(ls);
        return 0;
    }

    socklen_t alen = sizeof(addr);
    if (getsockname(ls, (struct sockaddr *)&addr, &alen) != 0) {
        ve_close_sock(ls);
        return 0;
    }
    int port = (int)ntohs(addr.sin_port);

    g_studio_listen_sock = ls;
    g_studio_server_running = 1;
    g_studio_last_hit_ms = now_ms();

#ifdef _WIN32
    HANDLE th = CreateThread(NULL, 0, server_accept_proc, NULL, 0, NULL);
    if (th) CloseHandle(th);
#else
    pthread_t th;
    if (pthread_create(&th, NULL, server_accept_proc, NULL) == 0) pthread_detach(th);
#endif
    return port;
}

static void studio_stop_http_server(void) {
    g_studio_server_running = 0;
    if (g_studio_listen_sock != VE_INVALID_SOCK) {
        ve_close_sock(g_studio_listen_sock);
        g_studio_listen_sock = VE_INVALID_SOCK;
    }
#ifdef _WIN32
    WSACleanup();
#endif
}

static void studio_wait_for_browser_heartbeat(void) {
    /* Used when browser handed off to an existing instance or via default browser open */
    double start = now_ms();
    bool saw_hit = false;
    while (1) {
        sleep_ms(300.0);
        double now = now_ms();
        if (g_studio_last_hit_ms > start + 50.0) saw_hit = true;
        if (!saw_hit && (now - start) > 15000.0) break;
        if (saw_hit && (now - g_studio_last_hit_ms) > 9500.0) break;
    }
}

/* ==================== STUDIO GUI WINDOW LAUNCHERS ==================== */

#ifdef _WIN32
static bool find_windows_app_browser(char *out, size_t cap) {
    const wchar_t *env_vars[3] = { L"PROGRAMFILES(X86)", L"PROGRAMFILES", L"LOCALAPPDATA" };
    const char *rels[3] = {
        "Microsoft\\Edge\\Application\\msedge.exe",
        "Google\\Chrome\\Application\\chrome.exe",
        "BraveSoftware\\Brave-Browser\\Application\\brave.exe"
    };
    for (int r = 0; r < 3; r++) {
        for (int e = 0; e < 3; e++) {
            wchar_t wroot[MAX_PATH] = {0};
            DWORD n = GetEnvironmentVariableW(env_vars[e], wroot, MAX_PATH);
            if (n > 0 && n < MAX_PATH) {
                char root[1024];
                ve_wide_to_utf8(wroot, root, sizeof(root));
                snprintf(out, cap, "%s\\%s", root, rels[r]);
                if (ve_file_exists(out)) return true;
            }
        }
    }
    return false;
}

static int run_studio_gui_native(void) {
    enable_win_dpi_awareness();
    int port = studio_start_http_server();
    if (port <= 0) return 1;

    char url[128];
    snprintf(url, sizeof(url), "http://127.0.0.1:%d/", port);

    char browser[1024];
    if (find_windows_app_browser(browser, sizeof(browser))) {
        char rdir[1024], prof[1100], cmd[3000];
        studio_get_runtime_dir(rdir, sizeof(rdir));
        snprintf(prof, sizeof(prof), "%s\\studio-gui-profile", rdir);
        ve_mkdir_p(prof);
        snprintf(cmd, sizeof(cmd),
            "\"%s\" --app=%s --window-size=1320,780 --new-window --no-first-run "
            "--no-default-browser-check --disable-extensions --disable-sync "
            "--disable-background-networking --user-data-dir=\"%s\"",
            browser, url, prof);
        wchar_t *wcmd = ve_utf8_to_wide(cmd);
        if (wcmd) {
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            double t0 = now_ms();
            if (CreateProcessW(NULL, wcmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, INFINITE);
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                if (now_ms() - t0 < 2500.0) {
                    /* Browser launcher delegated to an existing browser process; track via page heartbeat */
                    studio_wait_for_browser_heartbeat();
                }
                free(wcmd);
                studio_stop_http_server();
                return 0;
            }
            free(wcmd);
        }
    }

    /* Fallback: open default system browser and stay alive while tab polls /api/status */
    wchar_t *wurl = ve_utf8_to_wide(url);
    if (wurl) {
        ShellExecuteW(NULL, L"open", wurl, NULL, NULL, SW_SHOWNORMAL);
        free(wurl);
    }
    studio_wait_for_browser_heartbeat();
    studio_stop_http_server();
    return 0;
}

#else /* LINUX */

typedef struct { double red, green, blue, alpha; } VeGdkRGBA;

static bool try_open_gtk_webkit_studio(const char *url) {
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) return false;
    setenv("WEBKIT_DISABLE_DMABUF_RENDERER", "1", 0);

    void *lib_gtk = dlopen("libgtk-3.so.0", RTLD_LAZY | RTLD_GLOBAL);
    void *lib_gob = dlopen("libgobject-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
    void *lib_wk  = dlopen("libwebkit2gtk-4.1.so.0", RTLD_LAZY | RTLD_GLOBAL);
    if (!lib_wk) lib_wk = dlopen("libwebkit2gtk-4.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
    if (!lib_gtk || !lib_gob || !lib_wk) return false;

    int   (*p_gtk_init_check)(int *, char ***) = dlsym(lib_gtk, "gtk_init_check");
    void *(*p_gtk_window_new)(int) = dlsym(lib_gtk, "gtk_window_new");
    void  (*p_gtk_window_set_title)(void *, const char *) = dlsym(lib_gtk, "gtk_window_set_title");
    void  (*p_gtk_window_set_default_size)(void *, int, int) = dlsym(lib_gtk, "gtk_window_set_default_size");
    void  (*p_gtk_window_set_wmclass)(void *, const char *, const char *) = dlsym(lib_gtk, "gtk_window_set_wmclass");
    int   (*p_gtk_window_set_icon_from_file)(void *, const char *, void **) = dlsym(lib_gtk, "gtk_window_set_icon_from_file");
    void  (*p_gtk_container_add)(void *, void *) = dlsym(lib_gtk, "gtk_container_add");
    void  (*p_gtk_widget_show_all)(void *) = dlsym(lib_gtk, "gtk_widget_show_all");
    void  (*p_gtk_main)(void) = dlsym(lib_gtk, "gtk_main");
    void  (*p_gtk_main_quit)(void) = dlsym(lib_gtk, "gtk_main_quit");

    unsigned long (*p_g_signal_connect_data)(void *, const char *, void *, void *, void *, int) =
        dlsym(lib_gob, "g_signal_connect_data");

    void *(*p_wk_view_new)(void) = dlsym(lib_wk, "webkit_web_view_new");
    void  (*p_wk_view_load_uri)(void *, const char *) = dlsym(lib_wk, "webkit_web_view_load_uri");
    void  (*p_wk_view_set_bg)(void *, const VeGdkRGBA *) = dlsym(lib_wk, "webkit_web_view_set_background_color");

    if (!p_gtk_init_check || !p_gtk_window_new || !p_gtk_container_add ||
        !p_gtk_widget_show_all || !p_gtk_main || !p_gtk_main_quit ||
        !p_g_signal_connect_data || !p_wk_view_new || !p_wk_view_load_uri) {
        return false;
    }

    int fake_argc = 0;
    char *fake_argv_arr[] = { NULL };
    char **fake_argv = fake_argv_arr;
    if (!p_gtk_init_check(&fake_argc, &fake_argv)) return false;

    void *win = p_gtk_window_new(0 /* GTK_WINDOW_TOPLEVEL */);
    if (!win) return false;
    if (p_gtk_window_set_title) p_gtk_window_set_title(win, "GazeDesk");
    if (p_gtk_window_set_default_size) p_gtk_window_set_default_size(win, 1320, 780);
    if (p_gtk_window_set_wmclass) p_gtk_window_set_wmclass(win, "GazeDesk", "GazeDesk");

    /* Stage embedded PNG icon so window/taskbar gets the crisp GazeDesk eye icon */
    if (p_gtk_window_set_icon_from_file && VE_ICON_PNG_LEN > 0) {
        char rdir[1024], ico[1100];
        studio_get_runtime_dir(rdir, sizeof(rdir));
        snprintf(ico, sizeof(ico), "%s/gazedesk.png", rdir);
        if (!ve_file_exists(ico)) ve_write_file_atomic(ico, VE_ICON_PNG, VE_ICON_PNG_LEN);
        p_gtk_window_set_icon_from_file(win, ico, NULL);
    }

    void *view = p_wk_view_new();
    if (!view) return false;
    if (p_wk_view_set_bg) {
        VeGdkRGBA bg = { 11.0/255.0, 10.0/255.0, 14.0/255.0, 1.0 };
        p_wk_view_set_bg(view, &bg);
    }
    p_wk_view_load_uri(view, url);
    p_gtk_container_add(win, view);
    p_g_signal_connect_data(win, "destroy", (void *)p_gtk_main_quit, NULL, NULL, 0);
    p_gtk_widget_show_all(win);
    p_gtk_main();
    return true;
}

static bool find_in_path(const char *name, char *out, size_t cap) {
    const char *path_env = getenv("PATH");
    if (!path_env) return false;
    char *dup = strdup(path_env);
    if (!dup) return false;
    char *saveptr = NULL;
    for (char *dir = strtok_r(dup, ":", &saveptr); dir; dir = strtok_r(NULL, ":", &saveptr)) {
        snprintf(out, cap, "%s/%s", dir, name);
        if (access(out, X_OK) == 0) { free(dup); return true; }
    }
    free(dup);
    return false;
}

static int run_studio_gui_native(void) {
    int port = studio_start_http_server();
    if (port <= 0) return 1;

    char url[128];
    snprintf(url, sizeof(url), "http://127.0.0.1:%d/", port);

    /* Prefer GPU-accelerated Chromium/Chrome/Brave/Edge --app window first (much faster than software WebKitGTK!) */
    const char *browsers[] = { "chromium", "chromium-browser", "google-chrome", "google-chrome-stable", "microsoft-edge", "brave-browser", NULL };
    char bin[1024];
    for (int i = 0; browsers[i]; i++) {
        if (find_in_path(browsers[i], bin, sizeof(bin))) {
            char rdir[1024], prof[1100], app_arg[160], prof_arg[1150];
            studio_get_runtime_dir(rdir, sizeof(rdir));
            snprintf(prof, sizeof(prof), "%s/studio-gui-profile", rdir);
            ve_mkdir_p(prof);
            snprintf(app_arg, sizeof(app_arg), "--app=%s", url);
            snprintf(prof_arg, sizeof(prof_arg), "--user-data-dir=%s", prof);

            double t0 = now_ms();
            pid_t pid = fork();
            if (pid == 0) {
                char *argv[] = {
                    bin, app_arg, (char *)"--window-size=1320,780", (char *)"--new-window",
                    (char *)"--class=GazeDesk",
                    (char *)"--no-first-run", (char *)"--no-default-browser-check",
                    (char *)"--disable-extensions", (char *)"--disable-sync",
                    (char *)"--disable-background-networking",
                    (char *)"--enable-gpu-rasterization",
                    prof_arg, NULL
                };
                execv(bin, argv);
                _exit(127);
            } else if (pid > 0) {
                int st = 0;
                waitpid(pid, &st, 0);
                if (now_ms() - t0 < 2500.0) studio_wait_for_browser_heartbeat();
                studio_stop_http_server();
                return 0;
            }
        }
    }

    /* Fallback 1: Native GTK + WebKitGTK window */
    if (try_open_gtk_webkit_studio(url)) {
        studio_stop_http_server();
        return 0;
    }

    /* Fallback 2: xdg-open */
    if (find_in_path("xdg-open", bin, sizeof(bin))) {
        pid_t pid = fork();
        if (pid == 0) {
            char *argv[] = { bin, url, NULL };
            execv(bin, argv);
            _exit(127);
        }
        studio_wait_for_browser_heartbeat();
    }

    studio_stop_http_server();
    return 0;
}
#endif

#endif /* GAZEDESK_STUDIO_H */
