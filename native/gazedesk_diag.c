/*
 * GazeDesk All-in-One Windows 11 (24H2 / 25H2) Wallpaper Diagnostic Suite
 * Runs 10 automated Direct3D 11 / DirectComposition / WorkerW / GDI tests in ONE pass (~16s)
 * with 4-point screen pixel verification and saves GazeDesk_Full_Report.txt.
 */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define CINTERFACE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>

#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif
#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif

static const GUID MY_IID_IDXGIDevice       = {0x54ec77fa,0x1377,0x44e6,{0x8c,0x32,0x88,0xfd,0x5f,0x44,0xc8,0x4c}};
static const GUID MY_IID_IDXGIFactory2     = {0x50c83a1c,0xe072,0x4c48,{0x87,0xb0,0x36,0x30,0xfa,0x36,0xa6,0xd0}};
static const GUID MY_IID_ID3D11Texture2D   = {0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
static const GUID MY_IID_IDCompositionDev  = {0xc37ea93a,0xe7aa,0x450d,{0xb1,0x6f,0x97,0x46,0xcb,0x04,0x07,0xf3}};

typedef struct MyDCompVisual MyDCompVisual;
typedef struct MyDCompTarget MyDCompTarget;
typedef struct MyDCompDevice MyDCompDevice;

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(MyDCompVisual *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(MyDCompVisual *);
    ULONG   (STDMETHODCALLTYPE *Release)(MyDCompVisual *);
    void *_pad[12];
    HRESULT (STDMETHODCALLTYPE *SetContent)(MyDCompVisual *, IUnknown *);
} MyDCompVisualVtbl;
struct MyDCompVisual { MyDCompVisualVtbl *lpVtbl; };

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(MyDCompTarget *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(MyDCompTarget *);
    ULONG   (STDMETHODCALLTYPE *Release)(MyDCompTarget *);
    HRESULT (STDMETHODCALLTYPE *SetRoot)(MyDCompTarget *, MyDCompVisual *);
} MyDCompTargetVtbl;
struct MyDCompTarget { MyDCompTargetVtbl *lpVtbl; };

typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(MyDCompDevice *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *AddRef)(MyDCompDevice *);
    ULONG   (STDMETHODCALLTYPE *Release)(MyDCompDevice *);
    HRESULT (STDMETHODCALLTYPE *Commit)(MyDCompDevice *);
    HRESULT (STDMETHODCALLTYPE *WaitForCommitCompletion)(MyDCompDevice *);
    void *_getFrameStats;
    HRESULT (STDMETHODCALLTYPE *CreateTargetForHwnd)(MyDCompDevice *, HWND, BOOL, MyDCompTarget **);
    HRESULT (STDMETHODCALLTYPE *CreateVisual)(MyDCompDevice *, MyDCompVisual **);
} MyDCompDeviceVtbl;
struct MyDCompDevice { MyDCompDeviceVtbl *lpVtbl; };

typedef HRESULT (WINAPI *DCompCreateDevFn)(IDXGIDevice *, REFIID, void **);

static FILE *g_log = NULL;
static char g_report_path[MAX_PATH * 2] = {0};
static int g_w = 1920, g_h = 1080;
static COLORREF g_gdi_bg = RGB(255, 200, 80);

static void logf_both(const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    fputs(buf, stdout);
    fflush(stdout);
    if (g_log) { fputs(buf, g_log); fflush(g_log); }
}

static void logf_file(const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (g_log) { fputs(buf, g_log); fflush(g_log); }
}

static void open_report_file(void) {
    char dir[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        char *slash = strrchr(dir, '\\');
        if (slash) *slash = '\0';
        snprintf(g_report_path, sizeof(g_report_path), "%s\\GazeDesk_Full_Report.txt", dir);
        g_log = fopen(g_report_path, "wb");
    }
    if (!g_log) {
        char prof[MAX_PATH] = {0};
        if (GetEnvironmentVariableA("USERPROFILE", prof, MAX_PATH) > 0) {
            snprintf(g_report_path, sizeof(g_report_path), "%s\\Desktop\\GazeDesk_Full_Report.txt", prof);
            g_log = fopen(g_report_path, "wb");
        }
    }
}

static void describe_hwnd(HWND h, const char *prefix) {
    wchar_t cls[128] = {0};
    GetClassNameW(h, cls, 128);
    LONG_PTR st = GetWindowLongPtrW(h, GWL_STYLE);
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    RECT rc = {0};
    GetWindowRect(h, &rc);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    DWORD cloaked = 0;
    DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    BYTE alpha = 255;
    DWORD lflags = 0;
    COLORREF ckey = 0;
    BOOL has_lwa = (ex & WS_EX_LAYERED) ? GetLayeredWindowAttributes(h, &ckey, &alpha, &lflags) : FALSE;
    logf_file("%sHWND=%p cls=\"%ls\" pid=%lu vis=%d clk=%lu rect=(%ld,%ld,%ld,%ld) st=0x%08lX ex=0x%08lX%s%s",
              prefix, (void *)h, cls, (unsigned long)pid,
              IsWindowVisible(h) ? 1 : 0, (unsigned long)cloaked,
              (long)rc.left, (long)rc.top, (long)rc.right, (long)rc.bottom,
              (unsigned long)(st & 0xFFFFFFFFUL), (unsigned long)(ex & 0xFFFFFFFFUL),
              (ex & WS_EX_NOREDIRECTIONBITMAP) ? " [NOREDIR]" : "",
              (ex & WS_EX_LAYERED) ? " [LAYERED]" : "");
    if (has_lwa) logf_file(" lwa(a=%u,f=0x%lx)", (unsigned)alpha, (unsigned long)lflags);
    logf_file("\n");
}

static void dump_children(HWND parent, const char *label) {
    logf_file("  Children of %s (%p):\n", label, (void *)parent);
    int idx = 0;
    for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        char p[32];
        snprintf(p, sizeof(p), "    [%d] ", idx++);
        describe_hwnd(c, p);
    }
}

static void pump_ms(DWORD ms) {
    DWORD end = GetTickCount() + ms;
    MSG msg;
    while (GetTickCount() < end) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(16);
    }
}

static int sample_4_points(BYTE tr, BYTE tg, BYTE tb, unsigned long rgbs[4]) {
    int pts[4][2] = {
        { 80, 80 },
        { g_w - 100, 80 },
        { 80, g_h - 140 },
        { g_w / 2, 100 }
    };
    HDC sdc = GetDC(NULL);
    if (!sdc) return 0;
    int hits = 0;
    for (int i = 0; i < 4; i++) {
        COLORREF c = GetPixel(sdc, pts[i][0], pts[i][1]);
        if (c == CLR_INVALID) { rgbs[i] = 0; continue; }
        BYTE r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
        rgbs[i] = ((unsigned long)r << 16) | ((unsigned long)g << 8) | (unsigned long)b;
        if (abs((int)r - (int)tr) < 35 && abs((int)g - (int)tg) < 35 && abs((int)b - (int)tb) < 35)
            hits++;
    }
    ReleaseDC(NULL, sdc);
    return hits;
}

static LRESULT CALLBACK diag_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        HBRUSH br = CreateSolidBrush(g_gdi_bg);
        RECT r = {0, 0, g_w, g_h};
        FillRect(dc, &r, br);
        DeleteObject(br);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

typedef enum {
    RENDER_GDI = 0,
    RENDER_D3D11_DISCARD = 1,
    RENDER_D3D11_FLIP = 2,
    RENDER_DCOMP_FLIP = 3
} RenderKind;

typedef enum {
    ATTACH_PROGMAN_BELOW_DEFVIEW = 0,
    ATTACH_WORKERW_CHILD = 1,
    ATTACH_PROGMAN_TOP = 2
} AttachKind;

typedef struct {
    int num;
    const char *name;
    const char *color;
    BYTE r, g, b;
    AttachKind attach;
    RenderKind render;
    DWORD extra_ex; /* WS_EX_LAYERED / WS_EX_NOREDIRECTIONBITMAP / 0 */
    bool render_before_attach;
    int pixel_hits;
    unsigned long rgbs[4];
    HRESULT hr_sc;
    HRESULT hr_present;
} TestCase;

static void attach_window(HWND hwnd, AttachKind attach, DWORD extra_ex, HWND progman, HWND defview, HWND child_worker) {
    int w = g_w, h = g_h;
    LONG_PTR st = GetWindowLongPtrW(hwnd, GWL_STYLE);
    st = (st & ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME)) | WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS;
    SetWindowLongPtrW(hwnd, GWL_STYLE, st);

    if (extra_ex) {
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | (LONG_PTR)extra_ex);
        if (extra_ex & WS_EX_LAYERED) {
            BOOL ok_sla = SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
            logf_file("  SetLayeredWindowAttributes: ok=%d err=%lu\n", ok_sla ? 1 : 0, (unsigned long)(ok_sla ? 0 : GetLastError()));
        }
    }

    if (attach == ATTACH_WORKERW_CHILD) {
        SetParent(hwnd, child_worker);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, w, h, SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else if (attach == ATTACH_PROGMAN_TOP) {
        SetParent(hwnd, progman);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, w, h, SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetParent(hwnd, progman);
        SetWindowPos(hwnd, defview ? defview : HWND_BOTTOM, 0, 0, w, h, SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        if (child_worker) {
            SetWindowPos(child_worker, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
}

static void run_case(TestCase *tc, HWND progman, HWND defview, HWND child_worker) {
    int w = g_w, h = g_h;
    g_gdi_bg = RGB(tc->r, tc->g, tc->b);
    tc->pixel_hits = 0;
    tc->hr_sc = S_OK;
    tc->hr_present = S_OK;

    logf_file("\n=== TEST %d: %s (%s #%02X%02X%02X) ===\n",
              tc->num, tc->name, tc->color, tc->r, tc->g, tc->b);

    if (tc->attach == ATTACH_WORKERW_CHILD && !child_worker) {
        logf_file("  SKIP: child_worker is NULL\n");
        return;
    }

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = diag_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"GazeDeskFullDiagWnd";
    RegisterClassW(&wc);

    DWORD init_ex = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (tc->render == RENDER_DCOMP_FLIP) init_ex |= WS_EX_NOREDIRECTIONBITMAP;
    else if (!tc->render_before_attach) init_ex |= tc->extra_ex;

    HWND hwnd = CreateWindowExW(
        init_ex, wc.lpszClassName, L"GazeDesk Test",
        WS_POPUP | WS_VISIBLE | WS_CLIPSIBLINGS,
        0, 0, w, h, NULL, NULL, wc.hInstance, NULL
    );
    if (!hwnd) {
        logf_file("  ERROR: CreateWindowExW failed (%lu)\n", (unsigned long)GetLastError());
        return;
    }

    if (!tc->render_before_attach) {
        attach_window(hwnd, tc->attach, tc->extra_ex, progman, defview, child_worker);
    } else {
        SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    ID3D11Device *dev = NULL;
    ID3D11DeviceContext *ctx = NULL;
    IDXGISwapChain1 *sc1 = NULL;
    ID3D11RenderTargetView *rtv = NULL;
    MyDCompDevice *dcomp = NULL;
    MyDCompTarget *dctarget = NULL;
    MyDCompVisual *dcvis = NULL;
    HMODULE hdcomp = NULL;
    float clear_col[4] = { tc->r / 255.0f, tc->g / 255.0f, tc->b / 255.0f, 1.0f };

    if (tc->render != RENDER_GDI) {
        D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
        HRESULT hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                       NULL, 0, D3D11_SDK_VERSION, &dev, &fl, &ctx);
        if (FAILED(hr)) {
            hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                   NULL, 0, D3D11_SDK_VERSION, &dev, &fl, &ctx);
        }
        logf_file("  D3D11CreateDevice: hr=0x%08lX\n", (unsigned long)hr);

        if (SUCCEEDED(hr) && dev) {
            IDXGIDevice *dxgi_dev = NULL;
            IDXGIAdapter *adapter = NULL;
            IDXGIFactory2 *fac2 = NULL;
            ID3D11Device_QueryInterface(dev, &MY_IID_IDXGIDevice, (void **)&dxgi_dev);
            if (dxgi_dev) IDXGIDevice_GetAdapter(dxgi_dev, &adapter);
            if (adapter) IDXGIAdapter_GetParent(adapter, &MY_IID_IDXGIFactory2, (void **)&fac2);

            if (fac2) {
                DXGI_SWAP_CHAIN_DESC1 sd;
                memset(&sd, 0, sizeof(sd));
                sd.Width = (UINT)w;
                sd.Height = (UINT)h;
                sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
                sd.SampleDesc.Count = 1;
                sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
                if (tc->render == RENDER_DCOMP_FLIP) {
                    sd.BufferCount = 2;
                    sd.Scaling = DXGI_SCALING_STRETCH;
                    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
                    sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
                    hr = IDXGIFactory2_CreateSwapChainForComposition(fac2, (IUnknown *)dev, &sd, NULL, &sc1);
                    tc->hr_sc = hr;
                    logf_file("  CreateSwapChainForComposition: hr=0x%08lX\n", (unsigned long)hr);
                    if (SUCCEEDED(hr) && sc1) {
                        hdcomp = LoadLibraryA("dcomp.dll");
                        DCompCreateDevFn create_fn = hdcomp ? (DCompCreateDevFn)GetProcAddress(hdcomp, "DCompositionCreateDevice") : NULL;
                        if (create_fn && SUCCEEDED(create_fn(dxgi_dev, &MY_IID_IDCompositionDev, (void **)&dcomp)) && dcomp) {
                            HRESULT hrt = dcomp->lpVtbl->CreateTargetForHwnd(dcomp, hwnd, TRUE, &dctarget);
                            logf_file("  DComp CreateTargetForHwnd: hr=0x%08lX\n", (unsigned long)hrt);
                            if (SUCCEEDED(hrt) && dctarget) {
                                dcomp->lpVtbl->CreateVisual(dcomp, &dcvis);
                                if (dcvis) {
                                    dcvis->lpVtbl->SetContent(dcvis, (IUnknown *)sc1);
                                    dctarget->lpVtbl->SetRoot(dctarget, dcvis);
                                    HRESULT hrc = dcomp->lpVtbl->Commit(dcomp);
                                    logf_file("  DComp Commit: hr=0x%08lX\n", (unsigned long)hrc);
                                }
                            }
                        }
                    }
                } else {
                    sd.BufferCount = (tc->render == RENDER_D3D11_FLIP) ? 2 : 1;
                    sd.SwapEffect = (tc->render == RENDER_D3D11_FLIP) ? DXGI_SWAP_EFFECT_FLIP_DISCARD : DXGI_SWAP_EFFECT_DISCARD;
                    sd.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
                    hr = IDXGIFactory2_CreateSwapChainForHwnd(fac2, (IUnknown *)dev, hwnd, &sd, NULL, NULL, &sc1);
                    tc->hr_sc = hr;
                    logf_file("  CreateSwapChainForHwnd: hr=0x%08lX\n", (unsigned long)hr);
                }
            }
            if (fac2) IDXGIFactory2_Release(fac2);
            if (adapter) IDXGIAdapter_Release(adapter);
            if (dxgi_dev) IDXGIDevice_Release(dxgi_dev);

            if (sc1) {
                ID3D11Texture2D *bb = NULL;
                if (SUCCEEDED(IDXGISwapChain1_GetBuffer(sc1, 0, &MY_IID_ID3D11Texture2D, (void **)&bb)) && bb) {
                    ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource *)bb, NULL, &rtv);
                    ID3D11Texture2D_Release(bb);
                }
                if (rtv) {
                    ID3D11DeviceContext_ClearRenderTargetView(ctx, rtv, clear_col);
                    tc->hr_present = IDXGISwapChain1_Present(sc1, 1, 0);
                    if (dcomp) dcomp->lpVtbl->Commit(dcomp);
                }
            }
        }
    }

    if (tc->render_before_attach) {
        attach_window(hwnd, tc->attach, tc->extra_ex, progman, defview, child_worker);
        if (dcomp) dcomp->lpVtbl->Commit(dcomp);
    }

    if (tc->render == RENDER_GDI) {
        InvalidateRect(hwnd, NULL, TRUE);
        UpdateWindow(hwnd);
        HDC hdc = GetDC(hwnd);
        if (hdc) {
            HBRUSH br = CreateSolidBrush(RGB(tc->r, tc->g, tc->b));
            RECT rc = {0, 0, w, h};
            FillRect(hdc, &rc, br);
            DeleteObject(br);
            ReleaseDC(hwnd, hdc);
        }
    }

    describe_hwnd(hwnd, "  TestWnd: ");
    dump_children(progman, "Progman");
    if (tc->attach == ATTACH_WORKERW_CHILD && child_worker) dump_children(child_worker, "ChildWorkerW");

    DWORD end = GetTickCount() + 1500;
    while (GetTickCount() < end) {
        if (sc1 && rtv && ctx) {
            ID3D11DeviceContext_ClearRenderTargetView(ctx, rtv, clear_col);
            tc->hr_present = IDXGISwapChain1_Present(sc1, 1, 0);
        }
        pump_ms(50);
    }

    tc->pixel_hits = sample_4_points(tc->r, tc->g, tc->b, tc->rgbs);
    logf_file("  RESULT: hits=%d/4 hr_sc=0x%08lX hr_pres=0x%08lX pixels=[%06lX, %06lX, %06lX, %06lX]\n",
              tc->pixel_hits, (unsigned long)tc->hr_sc, (unsigned long)tc->hr_present,
              tc->rgbs[0], tc->rgbs[1], tc->rgbs[2], tc->rgbs[3]);

    if (dcvis) dcvis->lpVtbl->Release(dcvis);
    if (dctarget) dctarget->lpVtbl->Release(dctarget);
    if (dcomp) dcomp->lpVtbl->Release(dcomp);
    if (hdcomp) FreeLibrary(hdcomp);
    if (rtv) ID3D11RenderTargetView_Release(rtv);
    if (sc1) IDXGISwapChain1_Release(sc1);
    if (ctx) ID3D11DeviceContext_Release(ctx);
    if (dev) ID3D11Device_Release(dev);
    DestroyWindow(hwnd);
    pump_ms(120);
}

int main(void) {
    typedef BOOL (WINAPI *SetDpiCtxFn)(void *);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        SetDpiCtxFn fn = (SetDpiCtxFn)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (!fn || !fn((void *)(intptr_t)-4)) SetProcessDPIAware();
    }
    g_w = GetSystemMetrics(SM_CXSCREEN);
    g_h = GetSystemMetrics(SM_CYSCREEN);

    /* Stop any running GazeDesk daemon first */
    HANDLE hStop = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\VeilleWallpaperStopEvent");
    if (hStop) { SetEvent(hStop); CloseHandle(hStop); Sleep(300); }

    open_report_file();
    logf_both("==============================================================\n");
    logf_both("  GazeDesk All-in-One Windows 11 Diagnostic (10 Tests, ~16s)\n");
    logf_both("==============================================================\n");
    logf_both("Report: %s\nScreen: %dx%d\n", g_report_path, g_w, g_h);

    HWND progman = FindWindowW(L"Progman", NULL);
    if (!progman) {
        logf_both("ERROR: Progman not found!\n");
        return 1;
    }
    DWORD_PTR res = 0;
    SendMessageTimeoutW(progman, 0x052C, 0xD, 0x1, SMTO_NORMAL, 1000, &res);
    Sleep(150);

    HWND defview = FindWindowExW(progman, NULL, L"SHELLDLL_DefView", NULL);
    HWND child_worker = FindWindowExW(progman, NULL, L"WorkerW", NULL);
    logf_both("Progman=%p DefView=%p ChildWorkerW=%p\n", (void *)progman, (void *)defview, (void *)child_worker);
    if (defview) {
        dump_children(defview, "SHELLDLL_DefView");
    }

    TestCase cases[10] = {
        { 1,  "Progman + LAYERED + D3D11 DISCARD (attach first)",      "RED",     220,  20,  20, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_D3D11_DISCARD, WS_EX_LAYERED,             false, 0, {0}, 0, 0 },
        { 2,  "Progman + LAYERED + D3D11 DISCARD (LIVELY ORDER)",      "GREEN",    20, 210,  40, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_D3D11_DISCARD, WS_EX_LAYERED,             true,  0, {0}, 0, 0 },
        { 3,  "Progman + NOREDIR + DComp FLIP (attach first)",         "BLUE",     20,  90, 240, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_DCOMP_FLIP,    WS_EX_NOREDIRECTIONBITMAP, false, 0, {0}, 0, 0 },
        { 4,  "Progman + NOREDIR + DComp FLIP (LIVELY ORDER)",         "YELLOW",  240, 220,  20, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_DCOMP_FLIP,    WS_EX_NOREDIRECTIONBITMAP, true,  0, {0}, 0, 0 },
        { 5,  "Progman + LAYERED + D3D11 FLIP_DISCARD",                "CYAN",     20, 220, 230, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_D3D11_FLIP,    WS_EX_LAYERED,             true,  0, {0}, 0, 0 },
        { 6,  "Progman + PLAIN + D3D11 DISCARD (no layered)",          "ORANGE",  250, 130,  20, ATTACH_PROGMAN_BELOW_DEFVIEW, RENDER_D3D11_DISCARD, 0,                         true,  0, {0}, 0, 0 },
        { 7,  "ChildWorkerW + D3D11 DISCARD (Lively WorkerW mode)",    "PURPLE",  160,  40, 240, ATTACH_WORKERW_CHILD,         RENDER_D3D11_DISCARD, 0,                         true,  0, {0}, 0, 0 },
        { 8,  "ChildWorkerW + DComp FLIP",                             "LIME",    140, 230,  20, ATTACH_WORKERW_CHILD,         RENDER_DCOMP_FLIP,    WS_EX_NOREDIRECTIONBITMAP, true,  0, {0}, 0, 0 },
        { 9,  "ChildWorkerW + GDI FillRect",                           "GOLD",    255, 200,  80, ATTACH_WORKERW_CHILD,         RENDER_GDI,           0,                         false, 0, {0}, 0, 0 },
        { 10, "SANITY: Progman TOP (above icons) + D3D11 DISCARD",     "MAGENTA", 240,  20, 180, ATTACH_PROGMAN_TOP,           RENDER_D3D11_DISCARD, WS_EX_LAYERED,             true,  0, {0}, 0, 0 },
    };

    printf("\nMinimize other apps so your desktop is visible, then press ENTER.\n");
    printf("All 10 tests will run automatically (~16 seconds total, no prompts in between).\n");
    fflush(stdout);
    char tmp[64];
    fgets(tmp, sizeof(tmp), stdin);

    HWND con = GetConsoleWindow();
    if (con) ShowWindow(con, SW_MINIMIZE);
    Sleep(300);

    for (int i = 0; i < 10; i++) {
        run_case(&cases[i], progman, defview, child_worker);
    }

    if (con) {
        ShowWindow(con, SW_RESTORE);
        SetForegroundWindow(con);
    }

    logf_both("\n==================== SUMMARY ====================\n");
    for (int i = 0; i < 10; i++) {
        TestCase *tc = &cases[i];
        logf_both("  #%2d [%-7s] hits=%d/4 sc=0x%08lX pres=0x%08lX | %s\n",
                  tc->num, tc->color, tc->pixel_hits,
                  (unsigned long)tc->hr_sc, (unsigned long)tc->hr_present, tc->name);
    }
    logf_both("=================================================\n");

    printf("\nWhich colors did you see BEHIND your desktop icons (or 'none')? ");
    fflush(stdout);
    if (fgets(tmp, sizeof(tmp), stdin)) {
        logf_file("USER_SAW_COLORS: %s\n", tmp);
    }

    logf_both("\nSaved full report to: %s\n", g_report_path);
    if (g_log) { fclose(g_log); g_log = NULL; }
    printf("Press ENTER to close...");
    fflush(stdout);
    fgets(tmp, sizeof(tmp), stdin);
    return 0;
}
