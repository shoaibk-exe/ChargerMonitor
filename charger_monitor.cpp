/*
 * ChargerMonitor.exe  v3
 * - WM_POWERBROADCAST: instant detection (no polling delay)
 * - First beep fires synchronously for zero-latency alert
 * - Custom embedded tray icon
 * - HKCU auto-start, single instance, right-click Exit
 */
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <strsafe.h>

#define IDI_APP_ICON    1
#define APP_NAME        L"Charger Monitor"
#define MUTEX_NAME      L"ChargerMonitor_v3_Mutex"
#define REGKEY_RUN      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define REGVAL_NAME     L"ChargerMonitor"
#define WM_TRAYICON     (WM_USER + 100)
#define IDM_EXIT        9001
#define IDT_POLL        1
#define POLL_MS         2000
#define LOW_BATTERY_PCT 20

static HWND           g_hwnd        = NULL;
static NOTIFYICONDATA g_nid         = {};
static BOOL           g_wasPlugged  = TRUE;
static BOOL           g_lowWarnSent = FALSE;

// Async beep thread (runs remaining beeps after first instant one)
struct BeepData { int f[8]; int d[8]; int n; };
static DWORD WINAPI BeepThread(LPVOID p) {
    BeepData* b = (BeepData*)p;
    for (int i = 0; i < b->n; i++) {
        Beep(b->f[i], b->d[i]);
        if (i < b->n - 1) Sleep(60);
    }
    HeapFree(GetProcessHeap(), 0, b);
    return 0;
}
static void FireBeeps(const int* f, const int* d, int n) {
    Beep(f[0], d[0]);   // <-- instant, synchronous first hit
    if (n <= 1) return;
    BeepData* b = (BeepData*)HeapAlloc(GetProcessHeap(), 0, sizeof(BeepData));
    if (!b) return;
    b->n = (n-1 > 7) ? 7 : n-1;
    for (int i = 0; i < b->n; i++) { b->f[i]=f[i+1]; b->d[i]=d[i+1]; }
    HANDLE h = CreateThread(NULL, 0, BeepThread, b, 0, NULL);
    if (h) CloseHandle(h);
}

static void ShowBalloon(const wchar_t* title, const wchar_t* body, DWORD icon) {
    NOTIFYICONDATA n = g_nid;
    n.uFlags         = NIF_INFO;
    n.dwInfoFlags    = icon;
    n.uTimeout       = 8000;
    StringCchCopy(n.szInfoTitle, ARRAYSIZE(n.szInfoTitle), title);
    StringCchCopy(n.szInfo,      ARRAYSIZE(n.szInfo),      body);
    Shell_NotifyIcon(NIM_MODIFY, &n);
}

static void RegisterAutostart(void) {
    wchar_t path[MAX_PATH];
    if (!GetModuleFileName(NULL, path, MAX_PATH)) return;
    HKEY hk;
    if (RegOpenKeyEx(HKEY_CURRENT_USER, REGKEY_RUN, 0, KEY_SET_VALUE, &hk)) return;
    RegSetValueEx(hk, REGVAL_NAME, 0, REG_SZ,
        (const BYTE*)path, (DWORD)((wcslen(path)+1)*sizeof(wchar_t)));
    RegCloseKey(hk);
}
static void UnregisterAutostart(void) {
    HKEY hk;
    if (RegOpenKeyEx(HKEY_CURRENT_USER, REGKEY_RUN, 0, KEY_SET_VALUE, &hk)) return;
    RegDeleteValue(hk, REGVAL_NAME);
    RegCloseKey(hk);
}

static void OnPowerStatusChange(void) {
    SYSTEM_POWER_STATUS ps;
    if (!GetSystemPowerStatus(&ps)) return;
    BOOL isPlugged = (ps.ACLineStatus == 1);
    int  pct       = ps.BatteryLifePercent;
    BOOL hasPct    = (pct >= 0 && pct <= 100);

    if (g_wasPlugged && !isPlugged) {
        wchar_t msg[160];
        if (hasPct)
            StringCchPrintf(msg, ARRAYSIZE(msg),
                L"Battery is at %d%%. Connect charger to avoid losing work.", pct);
        else
            StringCchCopy(msg, ARRAYSIZE(msg), L"AC power lost. Connect your charger.");
        const int f[] = {1400,1300,1200,1000};
        const int d[] = {280, 280, 280, 400 };
        FireBeeps(f, d, 4);
        ShowBalloon(L"Charger Disconnected", msg, NIIF_WARNING);
        g_lowWarnSent = FALSE;
    }
    else if (!g_wasPlugged && isPlugged) {
        wchar_t msg[160];
        if (hasPct)
            StringCchPrintf(msg, ARRAYSIZE(msg), L"Charging... Battery at %d%%.", pct);
        else
            StringCchCopy(msg, ARRAYSIZE(msg), L"Your laptop is now charging.");
        const int f[] = {700, 900, 1100};
        const int d[] = {140, 140, 240 };
        FireBeeps(f, d, 3);
        ShowBalloon(L"Charger Connected", msg, NIIF_INFO);
        g_lowWarnSent = FALSE;
    }
    else if (!isPlugged && hasPct && pct <= LOW_BATTERY_PCT && !g_lowWarnSent) {
        wchar_t msg[160];
        StringCchPrintf(msg, ARRAYSIZE(msg),
            L"Only %d%% remaining! Plug in your charger immediately.", pct);
        const int f[] = {1500,1500,1500,1500,1500,1500};
        const int d[] = {200, 200, 200, 200, 200, 350 };
        FireBeeps(f, d, 6);
        ShowBalloon(L"Critical Battery", msg, NIIF_WARNING);
        g_lowWarnSent = TRUE;
    }
    g_wasPlugged = isPlugged;
}

static void ShowTrayMenu(void) {
    POINT pt; GetCursorPos(&pt);
    HMENU hm = CreatePopupMenu();
    AppendMenu(hm, MF_STRING|MF_GRAYED, 0, APP_NAME);
    AppendMenu(hm, MF_SEPARATOR, 0, NULL);
    AppendMenu(hm, MF_STRING, IDM_EXIT, L"Exit");
    SetForegroundWindow(g_hwnd);
    TrackPopupMenu(hm, TPM_RIGHTBUTTON|TPM_BOTTOMALIGN, pt.x, pt.y, 0, g_hwnd, NULL);
    DestroyMenu(hm);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_POWERBROADCAST:
        if (wp == PBT_APMPOWERSTATUSCHANGE) OnPowerStatusChange();
        return TRUE;
    case WM_TRAYICON:
        if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU)
            ShowTrayMenu();
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == IDM_EXIT) {
            Shell_NotifyIcon(NIM_DELETE, &g_nid);
            UnregisterAutostart();
            KillTimer(hwnd, IDT_POLL);
            PostQuitMessage(0);
        }
        return 0;
    case WM_TIMER:
        if (wp == IDT_POLL) OnPowerStatusChange();
        return 0;
    case WM_DESTROY:
        Shell_NotifyIcon(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    HANDLE hMutex = CreateMutex(NULL, TRUE, MUTEX_NAME);
    if (!hMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }
    RegisterAutostart();

    SYSTEM_POWER_STATUS ps;
    if (GetSystemPowerStatus(&ps))
        g_wasPlugged = (ps.ACLineStatus == 1);

    WNDCLASSEX wc    = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.lpszClassName = L"CM_v3_Class";
    RegisterClassEx(&wc);

    g_hwnd = CreateWindowEx(0, L"CM_v3_Class", APP_NAME, 0,
                            0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);

    HICON hIcon = (HICON)LoadImage(hInst, MAKEINTRESOURCE(IDI_APP_ICON),
                                   IMAGE_ICON, 32, 32, LR_SHARED);
    if (!hIcon) hIcon = LoadIcon(NULL, IDI_APPLICATION);

    ZeroMemory(&g_nid, sizeof(g_nid));
    g_nid.cbSize           = sizeof(g_nid);
    g_nid.hWnd             = g_hwnd;
    g_nid.uID              = 1;
    g_nid.uFlags           = NIF_ICON|NIF_MESSAGE|NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon            = hIcon;
    StringCchCopy(g_nid.szTip, ARRAYSIZE(g_nid.szTip), APP_NAME);
    Shell_NotifyIcon(NIM_ADD, &g_nid);

    SetTimer(g_hwnd, IDT_POLL, POLL_MS, NULL);

    MSG m;
    while (GetMessage(&m, NULL, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessage(&m);
    }
    CloseHandle(hMutex);
    return (int)m.wParam;
}
