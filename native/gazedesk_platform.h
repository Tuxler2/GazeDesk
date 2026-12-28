/*
 * GazeDesk Platform Services (Pure C11, Windows + Linux)
 * UTF-8 filesystem, config persistence, race-free per-PID wallpaper daemon IPC,
 * autostart, native OS file dialogs, stb_image backdrop importer, and GitHub self-updater.
 */

#ifndef GAZEDESK_PLATFORM_H
#define GAZEDESK_PLATFORM_H

#include "gazedesk_embedded.h"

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
    FILE *f = NULL;
    if (wp && wm) {
        if (mode && mode[0] == 'r') f = _wfsopen(wp, wm, _SH_DENYNO);
        else f = _wfopen(wp, wm);
    }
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
    BOOL ok = FALSE;
    if (wt && wd) {
        for (int tries = 0; tries < 12; tries++) {
            ok = MoveFileExW(wt, wd, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
            if (ok) break;
            DWORD err = GetLastError();
            if (err != ERROR_SHARING_VIOLATION && err != ERROR_ACCESS_DENIED && err != ERROR_LOCK_VIOLATION) break;
            Sleep(3);
        }
    }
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
    if (n == 0 || n >= MAX_PATH) n = GetEnvironmentVariableW(L"TEMP", wbase, MAX_PATH);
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
    if (sz < 0 || sz > 32 * 1024 * 1024) { fclose(f); return NULL; }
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
    static unsigned int tmp_seq = 0;
    tmp_seq++;
#ifdef _WIN32
    unsigned long pid = (unsigned long)GetCurrentProcessId();
#else
    unsigned long pid = (unsigned long)getpid();
#endif
    char tmp[1280];
    snprintf(tmp, sizeof(tmp), "%s.%lu.%u.tmp", path, pid, tmp_seq);
    FILE *f = ve_fopen(tmp, "wb");
    if (!f) return false;
    bool ok = (len == 0) || (fwrite(data, 1, len, f) == len);
    fflush(f);
    fclose(f);
    if (!ok) { ve_unlink(tmp); return false; }
    if (!ve_replace_file(tmp, path)) { ve_unlink(tmp); return false; }
    return true;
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

static bool studio_save_config(const Config *cfg) {
    char cfg_path[1024];
    studio_get_config_path(cfg_path, sizeof(cfg_path));
    char buf[4096];
    int n = serialize_config_json(cfg, buf, sizeof(buf));
    if (n <= 0 || (size_t)n >= sizeof(buf)) return false;
    return ve_write_file_atomic(cfg_path, buf, (size_t)n);
}

/* ==================== CUSTOM CHARACTERS INDEX ==================== */

#define STUDIO_MAX_CUSTOM_CHARS 24

typedef struct {
    char id[64];
    char name[64];
    uint8_t color_mode;
    uint8_t eye_count;
    uint8_t eye_shape;
} CustomCharMeta;

static int studio_list_custom_chars(CustomCharMeta *out, int cap) {
    char ip[1100];
    studio_get_chars_index_path(ip, sizeof(ip));
    size_t len = 0;
    char *txt = ve_read_file_alloc(ip, &len);
    if (!txt) return 0;
    int count = 0;
    const char *p = txt;
    while (count < cap && (p = strchr(p, '{')) != NULL) {
        const char *end = strchr(p, '}');
        if (!end) break;
        size_t elen = (size_t)(end - p + 1);
        char *tmp = (char *)malloc(elen + 1);
        if (tmp) {
            memcpy(tmp, p, elen); tmp[elen] = '\0';
            CustomCharMeta m;
            memset(&m, 0, sizeof(m));
            json_str(tmp, "id", m.id, sizeof(m.id));
            json_str(tmp, "name", m.name, sizeof(m.name));
            m.color_mode = (uint8_t)json_float(tmp, "color_mode", 0.0f);
            m.eye_count  = (uint8_t)json_float(tmp, "eye_count", 2.0f);
            m.eye_shape  = (uint8_t)json_float(tmp, "eye_shape", 0.0f);
            if (m.id[0] && engine_safe_char_id(m.id)) {
                char dp[1150];
                studio_get_char_data_path(m.id, dp, sizeof(dp));
                if (ve_file_exists(dp)) out[count++] = m;
            }
            free(tmp);
        }
        p = end + 1;
    }
    free(txt);
    return count;
}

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

/* ==================== RACE-FREE WALLPAPER DAEMON CONTROL ==================== */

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
    char *txt = NULL;
    for (int tries = 0; tries < 4 && !txt; tries++) {
        txt = ve_read_file_alloc(sp, &len);
        if (!txt) sleep_ms(2.0);
    }
    if (!txt) return 0;
    long pid = (long)json_float(txt, "pid", 0.0f);
    free(txt);
    if (pid > 0 && studio_pid_alive(pid)) return pid;
    /* Only remove stale state file when we parsed a valid PID and confirmed it is dead */
    if (pid > 0) ve_unlink(sp);
    return 0;
}

static void studio_write_daemon_state(long pid) {
    char sp[1024], cfg_path[1024];
    studio_get_state_path(sp, sizeof(sp));
    studio_get_config_path(cfg_path, sizeof(cfg_path));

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
    wchar_t ev_name[64];
    swprintf(ev_name, 64, L"Local\\GazeDeskStop_%lu", (unsigned long)pid);
    HANDLE hStop = OpenEventW(EVENT_MODIFY_STATE, FALSE, ev_name);
    if (!hStop) hStop = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\GazeDeskStopEvent");
    if (hStop) { SetEvent(hStop); CloseHandle(hStop); }
    HANDLE hProc = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, (DWORD)pid);
    if (hProc) {
        if (WaitForSingleObject(hProc, 1800) == WAIT_TIMEOUT) {
            TerminateProcess(hProc, 0);
            WaitForSingleObject(hProc, 800);
        }
        CloseHandle(hProc);
    }
    InvalidateRect(NULL, NULL, TRUE);
#else
    kill((pid_t)pid, SIGTERM);
    double deadline = now_ms() + 2000.0;
    while (now_ms() < deadline && studio_pid_alive(pid)) sleep_ms(30.0);
    if (studio_pid_alive(pid)) kill((pid_t)pid, SIGKILL);
#endif
    ve_unlink(sp);
    return true;
}

static bool studio_reload_wallpaper_pid(long pid) {
    if (pid <= 0 || !studio_pid_alive(pid)) return false;
#ifdef _WIN32
    wchar_t ev_name[64];
    swprintf(ev_name, 64, L"Local\\GazeDeskReload_%lu", (unsigned long)pid);
    HANDLE hRel = OpenEventW(EVENT_MODIFY_STATE, FALSE, ev_name);
    if (!hRel) hRel = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\GazeDeskReloadEvent");
    if (hRel) { SetEvent(hRel); CloseHandle(hRel); }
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
    (void)cfg; (void)trig;
    char cmd_utf8[1200];
    snprintf(cmd_utf8, sizeof(cmd_utf8), "\"%s\" --wallpaper", exe);
    wchar_t *wcmd = ve_utf8_to_wide(cmd_utf8);
    if (!wcmd) return 0;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    BOOL ok = CreateProcessW(NULL, wcmd, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, NULL, &si, &pi);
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
        pid_t pid2 = fork();
        if (pid2 < 0) _exit(1);
        if (pid2 > 0) _exit(0);
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, 0); dup2(devnull, 1); dup2(devnull, 2);
            if (devnull > 2) close(devnull);
        }
        char *argv[] = { exe, (char *)"--wallpaper", (char *)"--config", cfg, (char *)"--trigger-file", trig, NULL };
        execv(exe, argv);
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    double deadline = now_ms() + 1800.0;
    while (now_ms() < deadline) {
        long dpid = studio_get_daemon_pid();
        if (dpid > 0) return dpid;
        sleep_ms(30.0);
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

/* ==================== AUTOSTART, SCREEN, FOLDERS & FILE PICKER ==================== */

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
    if (!enabled) { RegDeleteValueW(hk, L"GazeDesk"); RegCloseKey(hk); return false; }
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
    if (!enabled) { ve_unlink(path); return false; }
    ve_mkdir_p(dir);
    char exe[1024];
    studio_get_self_exe(exe, sizeof(exe));
    char content[2048];
    int n = snprintf(content, sizeof(content),
        "[Desktop Entry]\nType=Application\nName=GazeDesk\n"
        "Comment=Interactive cursor-tracking desktop wallpaper\n"
        "Exec=\"%s\" --wallpaper\nIcon=gazedesk\nX-GNOME-Autostart-enabled=true\n", exe);
    if (n > 0) ve_write_file_atomic(path, content, (size_t)n);
    return true;
#endif
}

static void studio_open_path_in_os(const char *path) {
    if (!path || !path[0]) return;
#ifdef _WIN32
    wchar_t *wp = ve_utf8_to_wide(path);
    if (wp) { ShellExecuteW(NULL, L"open", wp, NULL, NULL, SW_SHOWNORMAL); free(wp); }
#else
    pid_t pid = fork();
    if (pid == 0) {
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
        char *argv[] = { (char *)"xdg-open", (char *)path, NULL };
        execvp("xdg-open", argv);
        _exit(127);
    }
#endif
}

#ifdef _WIN32
static bool studio_pick_image_file(char *out_path, size_t cap) {
    out_path[0] = '\0';
    wchar_t wfile[1024] = {0};
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg;*.bmp;*.gif)\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = wfile;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        ve_wide_to_utf8(wfile, out_path, cap);
        return out_path[0] != '\0';
    }
    return false;
}
#endif

/* Decode any PNG/JPG/BMP/GIF via stb_image, resize <= 1920x1080, write VEBG raw file,
 * and optionally adapt the companion's custom palette to harmonize with the photo. */
static bool studio_import_backdrop_photo(const char *path, Config *cfg, bool adapt_palette) {
    size_t flen = 0;
    char *fbuf = ve_read_file_alloc(path, &flen);
    if (!fbuf || flen < 16) { free(fbuf); return false; }

    int sw = 0, sh = 0, comp = 0;
    unsigned char *rgb = stbi_load_from_memory((const stbi_uc *)fbuf, (int)flen, &sw, &sh, &comp, 3);
    free(fbuf);
    if (!rgb || sw < 16 || sh < 16) { stbi_image_free(rgb); return false; }

    int dw = sw, dh = sh;
    if (dw > 1920 || dh > 1080) {
        float sc = fminf(1920.0f / (float)dw, 1080.0f / (float)dh);
        dw = (int)lrintf((float)dw * sc);
        dh = (int)lrintf((float)dh * sc);
        if (dw < 16) dw = 16;
        if (dh < 16) dh = 16;
    }

    size_t total = 12u + (size_t)dw * (size_t)dh * 3u;
    uint8_t *raw = (uint8_t *)malloc(total);
    if (!raw) { stbi_image_free(rgb); return false; }

    raw[0] = 'V'; raw[1] = 'E'; raw[2] = 'B'; raw[3] = 'G';
    raw[4] = (uint8_t)(dw & 255); raw[5] = (uint8_t)((dw >> 8) & 255);
    raw[6] = (uint8_t)((dw >> 16) & 255); raw[7] = (uint8_t)((dw >> 24) & 255);
    raw[8] = (uint8_t)(dh & 255); raw[9] = (uint8_t)((dh >> 8) & 255);
    raw[10] = (uint8_t)((dh >> 16) & 255); raw[11] = (uint8_t)((dh >> 24) & 255);

    double sum_r = 0, sum_g = 0, sum_b = 0;
    double hi_r = 120, hi_g = 210, hi_b = 90, best_sat = -1.0;

    uint8_t *dst = raw + 12;
    for (int y = 0; y < dh; y++) {
        int sy = (y * sh) / dh;
        const uint8_t *srow = rgb + (size_t)sy * (size_t)sw * 3u;
        uint8_t *drow = dst + (size_t)y * (size_t)dw * 3u;
        for (int x = 0; x < dw; x++) {
            int sx = (x * sw) / dw;
            const uint8_t *p = srow + (size_t)sx * 3u;
            drow[x * 3 + 0] = p[0];
            drow[x * 3 + 1] = p[1];
            drow[x * 3 + 2] = p[2];
            if ((x & 7) == 0 && (y & 7) == 0) {
                sum_r += p[0]; sum_g += p[1]; sum_b += p[2];
                float mx = (float)(p[0] > p[1] ? (p[0] > p[2] ? p[0] : p[2]) : (p[1] > p[2] ? p[1] : p[2]));
                float mn = (float)(p[0] < p[1] ? (p[0] < p[2] ? p[0] : p[2]) : (p[1] < p[2] ? p[1] : p[2]));
                float sat = (mx > 40.0f) ? ((mx - mn) * (mx / 255.0f)) : 0.0f;
                if (sat > best_sat) { best_sat = sat; hi_r = p[0]; hi_g = p[1]; hi_b = p[2]; }
            }
        }
    }
    stbi_image_free(rgb);

    char rp[1024];
    studio_get_bg_raw_path(rp, sizeof(rp));
    bool ok = ve_write_file_atomic(rp, raw, total);
    free(raw);
    if (!ok) return false;

    if (cfg) {
        cfg->bg_image_enabled = true;
        cfg->bg_image_rev++;
        if (adapt_palette) {
            double cnt = (double)((dw / 8 + 1) * (dh / 8 + 1));
            float ar = (float)(sum_r / cnt), ag = (float)(sum_g / cnt), ab = (float)(sum_b / cnt);
            cfg->custom_palette = true;
            /* Fur/body warm lift from photo average */
            cfg->cp[0][0][0] = clampf(ar * 0.65f + 125.0f, 95.0f, 248.0f);
            cfg->cp[0][0][1] = clampf(ag * 0.65f + 118.0f, 90.0f, 244.0f);
            cfg->cp[0][0][2] = clampf(ab * 0.65f + 110.0f, 85.0f, 242.0f);
            cfg->cp[0][1][0] = clampf(ar * 0.55f + 35.0f,  40.0f, 165.0f);
            cfg->cp[0][1][1] = clampf(ag * 0.55f + 32.0f,  36.0f, 160.0f);
            cfg->cp[0][1][2] = clampf(ab * 0.55f + 35.0f,  36.0f, 165.0f);
            /* Luminous eyes from most vibrant photo color */
            cfg->cp[1][0][0] = clampf((float)hi_r * 0.85f + 65.0f, 130.0f, 255.0f);
            cfg->cp[1][0][1] = clampf((float)hi_g * 0.85f + 65.0f, 130.0f, 255.0f);
            cfg->cp[1][0][2] = clampf((float)hi_b * 0.85f + 65.0f, 120.0f, 255.0f);
            cfg->cp[1][1][0] = clampf((float)hi_r * 0.72f + 12.0f, 45.0f, 225.0f);
            cfg->cp[1][1][1] = clampf((float)hi_g * 0.72f + 12.0f, 45.0f, 225.0f);
            cfg->cp[1][1][2] = clampf((float)hi_b * 0.72f + 12.0f, 45.0f, 225.0f);
            /* Whiskers/highlights */
            cfg->cp[2][0][0] = clampf(ar * 0.45f + 148.0f, 145.0f, 250.0f);
            cfg->cp[2][0][1] = clampf(ag * 0.45f + 148.0f, 145.0f, 250.0f);
            cfg->cp[2][0][2] = clampf(ab * 0.45f + 148.0f, 145.0f, 250.0f);
            cfg->cp[2][1][0] = clampf(ar * 0.45f + 48.0f,  50.0f, 155.0f);
            cfg->cp[2][1][1] = clampf(ag * 0.45f + 48.0f,  50.0f, 155.0f);
            cfg->cp[2][1][2] = clampf(ab * 0.45f + 48.0f,  50.0f, 155.0f);
        }
    }
    return true;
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

static bool ve_ends_with_ci(const char *s, const char *suffix) {
    size_t sl = strlen(s), su = strlen(suffix);
    if (sl < su) return false;
    const char *p = s + (sl - su);
    for (size_t i = 0; i < su; i++) {
        if (tolower((unsigned char)p[i]) != tolower((unsigned char)suffix[i])) return false;
    }
    return true;
}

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
            else if (*p == 'r') { /* skip */ }
            else if (*p == 't') out[n++] = ' ';
            else out[n++] = *p;
            p++;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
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
        free(wurl); snprintf(err_buf, err_cap, "HTTPS URL parse failed"); return false;
    }
    free(wurl);

    HINTERNET hSess = WinHttpOpen(L"GazeDesk-Updater/3.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSess) { snprintf(err_buf, err_cap, "WinHttpOpen failed (%lu)", GetLastError()); return false; }
    WinHttpSetTimeouts(hSess, 10000, 10000, 15000, 60000);
    DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hSess, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

    HINTERNET hConn = WinHttpConnect(hSess, host, uc.nPort ? uc.nPort : INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConn) { snprintf(err_buf, err_cap, "Connect failed (%lu)", GetLastError()); WinHttpCloseHandle(hSess); return false; }
    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", path[0] ? path : L"/", NULL,
                                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hReq) { snprintf(err_buf, err_cap, "Request open failed"); WinHttpCloseHandle(hConn); WinHttpCloseHandle(hSess); return false; }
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
            if (dst_file) { fp = ve_fopen(dst_file, "wb"); if (!fp) snprintf(err_buf, err_cap, "Cannot write update file"); }
            else buf = (char *)malloc(cap);
            if (fp || buf) {
                ok = true;
                BYTE chunk[16384];
                DWORD got = 0;
                while (WinHttpReadData(hReq, chunk, sizeof(chunk), &got) && got > 0) {
                    if (used + got > limit) { ok = false; snprintf(err_buf, err_cap, "Download too large"); break; }
                    if (fp) { if (fwrite(chunk, 1, got, fp) != got) { ok = false; snprintf(err_buf, err_cap, "Disk write error"); break; } }
                    else {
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
                if (fp) { fclose(fp); if (!ok) ve_unlink(dst_file); }
                else { if (ok) { buf[used] = '\0'; *out_mem = buf; if (out_len) *out_len = used; } else free(buf); }
            }
        } else snprintf(err_buf, err_cap, "GitHub HTTP %lu", (unsigned long)status);
    } else snprintf(err_buf, err_cap, "Network error (%lu)", GetLastError());
    WinHttpCloseHandle(hReq); WinHttpCloseHandle(hConn); WinHttpCloseHandle(hSess);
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
                (char *)"--max-time", (char *)"90", (char *)"-A", (char *)"GazeDesk-Updater/3.0",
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
            close(fds[0]); dup2(fds[1], 1); close(fds[1]);
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 2); if (dn > 2) close(dn); }
            char *argv[] = {
                (char *)"curl", (char *)"-fsSL", (char *)"--connect-timeout", (char *)"10",
                (char *)"--max-time", (char *)"20", (char *)"-A", (char *)"GazeDesk-Updater/3.0",
                (char *)"-H", (char *)"Accept: application/vnd.github+json", (char *)url, NULL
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
            buf[used] = '\0'; *out_mem = buf; if (out_len) *out_len = used;
            return true;
        }
        free(buf);
        snprintf(err_buf, err_cap, "Offline or no release yet");
        return false;
    }
}
#endif

typedef struct {
    bool ok;
    bool update_available;
    char latest_version[64];
    char download_url[512];
    char release_url[512];
    char notes[1024];
    char error[160];
} UpdateCheckResult;

static void studio_check_github_update(UpdateCheckResult *res) {
    memset(res, 0, sizeof(*res));
    char api_url[256];
    snprintf(api_url, sizeof(api_url), "https://api.github.com/repos/%s/releases/latest", GAZEDESK_GITHUB_REPO);
    char *json = NULL;
    size_t jlen = 0;
    if (!studio_https_fetch(api_url, &json, &jlen, NULL, res->error, sizeof(res->error))) return;

    char tag[64] = {0};
    json_str(json, "tag_name", tag, sizeof(tag));
    const char *ver = (tag[0] == 'v' || tag[0] == 'V') ? tag + 1 : tag;
    snprintf(res->latest_version, sizeof(res->latest_version), "%s", ver[0] ? ver : GAZEDESK_VERSION);
    json_str(json, "html_url", res->release_url, sizeof(res->release_url));
    json_str_unescape(json, "body", res->notes, sizeof(res->notes));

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

static bool studio_verify_staged_binary(const char *path, char *err_buf, size_t err_cap) {
    FILE *f = ve_fopen(path, "rb");
    if (!f) { snprintf(err_buf, err_cap, "Staged file missing"); return false; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    unsigned char hdr[4] = {0};
    size_t rd = fread(hdr, 1, 4, f);
    fclose(f);
    if (sz < 100000 || rd < 4) { snprintf(err_buf, err_cap, "Downloaded file too small"); return false; }
#ifdef _WIN32
    if (hdr[0] != 'M' || hdr[1] != 'Z') { snprintf(err_buf, err_cap, "Invalid Windows executable"); return false; }
#else
    if (!(hdr[0] == 0x7f && hdr[1] == 'E' && hdr[2] == 'L' && hdr[3] == 'F')) {
        snprintf(err_buf, err_cap, "Invalid Linux AppImage/ELF"); return false;
    }
#endif
    return true;
}

typedef struct {
    char download_url[512];
    char exe_path[1024];
    char new_path[1100];
    bool was_running;
    volatile int *status_flag; /* 1=downloading, 2=restarting, -1=error */
    char *err_out;
    size_t err_cap;
} UpdateInstallTask;

#ifdef _WIN32
static DWORD WINAPI studio_install_update_thread(LPVOID arg) {
    UpdateInstallTask *t = (UpdateInstallTask *)arg;
    char err[160] = {0};
    if (!ve_url_is_trusted_release(t->download_url)) {
        snprintf(t->err_out, t->err_cap, "Untrusted release URL");
        *t->status_flag = -1;
        free(t); return 0;
    }
    if (!studio_https_fetch(t->download_url, NULL, NULL, t->new_path, err, sizeof(err)) ||
        !studio_verify_staged_binary(t->new_path, err, sizeof(err))) {
        ve_unlink(t->new_path);
        snprintf(t->err_out, t->err_cap, "%s", err[0] ? err : "Update download failed");
        *t->status_flag = -1;
        free(t); return 0;
    }
    *t->status_flag = 2;
    sleep_ms(300.0);
    studio_stop_wallpaper();
    sleep_ms(200.0);

    char rdir[1024], bat[1100];
    studio_get_runtime_dir(rdir, sizeof(rdir));
    snprintf(bat, sizeof(bat), "%s\\apply_update.cmd", rdir);
    FILE *f = ve_fopen(bat, "wb");
    if (f) {
        fprintf(f,
            "@echo off\r\nchcp 65001 >nul\r\nsetlocal\r\n"
            "set \"TARGET=%s\"\r\nset \"NEWFILE=%s\"\r\n"
            "timeout /t 1 /nobreak >nul\r\n"
            "for /L %%%%i in (1,1,25) do (\r\n"
            "  move /Y \"%%NEWFILE%%\" \"%%TARGET%%\" >nul 2>&1\r\n"
            "  if not exist \"%%NEWFILE%%\" goto launched\r\n"
            "  ping 127.0.0.1 -n 2 >nul\r\n)\r\n"
            ":launched\r\n%sstart \"\" \"%%TARGET%%\"\r\ndel \"%%~f0\" >nul 2>&1\r\n",
            t->exe_path, t->new_path,
            t->was_running ? "start \"\" \"%TARGET%\" --wallpaper\r\n" : "");
        fclose(f);
        char cmd[1300];
        snprintf(cmd, sizeof(cmd), "cmd.exe /c \"\"%s\"\"", bat);
        wchar_t *wcmd = ve_utf8_to_wide(cmd);
        if (wcmd) {
            STARTUPINFOW si; PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si)); memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si); si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
            if (CreateProcessW(NULL, wcmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
                CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            }
            free(wcmd);
        }
    }
    free(t);
    ExitProcess(0);
    return 0;
}
#else
static void *studio_install_update_thread(void *arg) {
    UpdateInstallTask *t = (UpdateInstallTask *)arg;
    char err[160] = {0};
    if (!ve_url_is_trusted_release(t->download_url)) {
        snprintf(t->err_out, t->err_cap, "Untrusted release URL");
        *t->status_flag = -1;
        free(t); return NULL;
    }
    if (!studio_https_fetch(t->download_url, NULL, NULL, t->new_path, err, sizeof(err)) ||
        !studio_verify_staged_binary(t->new_path, err, sizeof(err))) {
        ve_unlink(t->new_path);
        snprintf(t->err_out, t->err_cap, "%s", err[0] ? err : "Update download failed");
        *t->status_flag = -1;
        free(t); return NULL;
    }
    *t->status_flag = 2;
    sleep_ms(300.0);
    studio_stop_wallpaper();
    sleep_ms(180.0);

    chmod(t->new_path, 0755);
    if (rename(t->new_path, t->exe_path) == 0) {
        if (t->was_running) {
            pid_t p1 = fork();
            if (p1 == 0) {
                setsid();
                int dn = open("/dev/null", O_RDWR);
                if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
                char *argv[] = { t->exe_path, (char *)"--wallpaper", NULL };
                execv(t->exe_path, argv);
                _exit(127);
            }
            sleep_ms(220.0);
        }
        pid_t p2 = fork();
        if (p2 == 0) {
            setsid();
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); if (dn > 2) close(dn); }
            char *argv[] = { t->exe_path, NULL };
            execv(t->exe_path, argv);
            _exit(127);
        }
    }
    free(t);
    _exit(0);
    return NULL;
}
#endif

#endif /* GAZEDESK_PLATFORM_H */
