/* DroidDesk Launcher - floating Phone Control Panel.
 *
 * A compact always-on-top dark overlay that docks inside the phone mirror
 * window. When idle it collapses into a round controller button; clicking
 * it smoothly expands into the full control panel (volume, power,
 * navigation, rotation, DPI, screenshot, screen record, clipboard paste,
 * wake/sleep, lock/unlock, file push). It can be collapsed back to the
 * controller button at any time. */
#include "dd_app.h"

/* Surfaces */
#define PANEL_BG          RGB(11, 18, 34)
#define PANEL_HEADER      RGB(17, 25, 45)
#define PANEL_CARD        RGB(24, 34, 56)
#define PANEL_CARD_HOVER  RGB(34, 48, 78)
#define PANEL_CARD_PRESS  RGB(45, 64, 104)
#define PANEL_BORDER      RGB(45, 61, 92)
#define PANEL_BORDER_HOT  RGB(82, 112, 165)
#define PANEL_TEXT        RGB(232, 238, 248)
#define PANEL_MUTED       RGB(148, 163, 190)
#define PANEL_DIM         RGB(112, 131, 164)
#define PANEL_ACCENT      RGB(37, 99, 235)
#define PANEL_ACCENT_HOT  RGB(59, 130, 246)
#define PANEL_ACCENT_DIM  RGB(29, 78, 216)
#define PANEL_ACCENT_EDGE RGB(147, 197, 253)
#define PANEL_RED         RGB(220, 38, 38)
#define PANEL_RED_HOT     RGB(239, 68, 68)
#define PANEL_RED_DN      RGB(185, 28, 28)

/* Geometry: expanded panel is PANEL_W x PANEL_H, collapsed is a round FAB */
#define PAD 14
#define INNER_W (PANEL_W - 2 * PAD)
#define BTN_H 32
#define BTN_R 9
#define GAP 8
#define HALF_W ((INNER_W - GAP) / 2)
#define THIRD_W ((INNER_W - 2 * GAP) / 3)
#define HEADER_H 64
#define STATUS_Y 532
#define PANEL_INSET 12
#define FAB_SIZE PANEL_W_COLLAPSED
#define PANEL_ANIM_MS 220

#define Y_MEDIA_LBL   74
#define Y_MEDIA_ROW   90
#define Y_NAV_LBL     132
#define Y_NAV_ROW     148
#define Y_NAV_ROT     188
#define Y_SCREEN_LBL  230
#define Y_SCREEN_R1   246
#define Y_SCREEN_R2   286
#define Y_POWER_LBL   328
#define Y_POWER_ROW1  344
#define Y_POWER_ROW2  384
#define Y_POWER_ROW3  424
#define Y_FILES_LBL   466
#define Y_FILES_ROW   482

static HWND g_panelWnd = NULL;
static HWND g_panelOwner = NULL;
static bool g_panelClassReg = false;
static bool g_panelCollapsed = false;
static bool g_panelRecording = false;
static wchar_t g_panelRecSerial[160];
static wchar_t g_panelRecRemote[256];
static wchar_t g_panelRecLocal[MAX_PATH];
static HBRUSH g_panelBrushBg = NULL;
static HBRUSH g_panelBrushHeader = NULL;

/* Animation, hover and auto-show lifecycle state */
static bool g_panelAnimating = false;
static bool g_panelAnimToCollapsed = true;
static DWORD g_panelAnimStart = 0;
static RECT g_panelAnimFrom;
static RECT g_panelAnimTo;
static int g_panelHoverId = 0;
static bool g_panelFabHover = false;
static bool g_panelFabDown = false;
static bool g_panelSawMirror = false;
static int g_panelMissTicks = 0;

static const int g_panelButtonIds[] = {
    IDC_PANEL_COLLAPSE, IDC_PANEL_CLOSE, IDC_PANEL_DEVICE, IDC_PANEL_STATUS,
    IDC_PANEL_VOL_DOWN, IDC_PANEL_VOL_UP, IDC_PANEL_POWER, IDC_PANEL_BACK,
    IDC_PANEL_HOME, IDC_PANEL_RECENTS, IDC_PANEL_ROTATE, IDC_PANEL_DPI_DOWN,
    IDC_PANEL_DPI_UP, IDC_PANEL_SCREENSHOT, IDC_PANEL_RECORD, IDC_PANEL_PASTE,
    IDC_PANEL_PUSH, IDC_PANEL_WAKE, IDC_PANEL_SLEEP, IDC_PANEL_LOCK,
    IDC_PANEL_UNLOCK
};

static HWND
panel_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD ex,
          int x, int y, int w, int h, int id) {
    return CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y,
                           w, h, g_panelWnd, (HMENU) (INT_PTR) id, g_hinst,
                           NULL);
}

/* ------------------------------------------------------------------------- */
/* Controller glyph (drawn with GDI so it never depends on icon fonts)        */
/* ------------------------------------------------------------------------- */

static int
panel_gp(int c, int v, int s) {
    return c + v * s / 13;
}

/* Draw a small gamepad glyph centred at (cx, cy). `s` is half the glyph
 * width in pixels (13 -> 24px wide). `fg` is the pad colour and `cut` is the
 * surface colour used for the d-pad and action buttons. */
static void
panel_draw_gamepad(HDC hdc, int cx, int cy, int s, COLORREF fg, COLORREF cut) {
    HBRUSH br = CreateSolidBrush(fg);
    HPEN pen = CreatePen(PS_SOLID, 1, fg);
    HGDIOBJ ob = SelectObject(hdc, br);
    HGDIOBJ op = SelectObject(hdc, pen);
    int d = panel_gp(0, 10, s);
    RoundRect(hdc, panel_gp(cx, -12, s), panel_gp(cy, -5, s),
              panel_gp(cx, 12, s), panel_gp(cy, 5, s), d, d);
    Ellipse(hdc, panel_gp(cx, -12, s), panel_gp(cy, -1, s),
            panel_gp(cx, -2, s), panel_gp(cy, 8, s));
    Ellipse(hdc, panel_gp(cx, 2, s), panel_gp(cy, -1, s),
            panel_gp(cx, 12, s), panel_gp(cy, 8, s));
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);

    br = CreateSolidBrush(cut);
    pen = CreatePen(PS_SOLID, 1, cut);
    ob = SelectObject(hdc, br);
    op = SelectObject(hdc, pen);
    int dx = panel_gp(cx, -6, s);
    int ht = s / 7;
    if (ht < 1) {
        ht = 1;
    }
    RECT hbar = { panel_gp(dx, -3, s), cy - ht, panel_gp(dx, 3, s),
                  cy + ht + 1 };
    RECT vbar = { dx - ht, panel_gp(cy, -3, s), dx + ht + 1,
                  panel_gp(cy, 3, s) };
    FillRect(hdc, &hbar, br);
    FillRect(hdc, &vbar, br);
    int r = s / 6;
    if (r < 1) {
        r = 1;
    }
    int d1x = panel_gp(cx, 5, s), d1y = panel_gp(cy, -1, s);
    int d2x = panel_gp(cx, 8, s), d2y = panel_gp(cy, 2, s);
    Ellipse(hdc, d1x - r, d1y - r, d1x + r + 1, d1y + r + 1);
    Ellipse(hdc, d2x - r, d2y - r, d2x + r + 1, d2y + r + 1);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);
}

static void
panel_post_log(const wchar_t *line) {
    if (!g_hwnd || !line) {
        return;
    }
    wchar_t *copy = _wcsdup(line);
    if (copy && !PostMessageW(g_hwnd, WM_APP_LOG, 0, (LPARAM) copy)) {
        free(copy);
    }
}

static wchar_t *
panel_escape_dq(const wchar_t *in) {
    size_t n = wcslen(in);
    wchar_t *out = malloc((n * 2 + 1) * sizeof(wchar_t));
    if (!out) {
        return NULL;
    }
    wchar_t *d = out;
    for (size_t i = 0; i < n; ++i) {
        wchar_t c = in[i];
        if (c == L'"') {
            *d++ = L'\\';
            *d++ = L'"';
        } else if (c == L'\r' || c == L'\n') {
            *d++ = L' ';
        } else {
            *d++ = c;
        }
    }
    *d = L'\0';
    return out;
}

static void
panel_set_status(const wchar_t *text) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    const wchar_t *show = (text && text[0]) ? text : tr(S_PANEL_READY);
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_STATUS, show);
    KillTimer(g_panelWnd, 1);
    if (text && text[0] && wcscmp(text, tr(S_PANEL_READY)) != 0) {
        SetTimer(g_panelWnd, 1, 4000, NULL);
    }
}

/* ------------------------------------------------------------------------- */
/* Target device + commands                                                  */
/* ------------------------------------------------------------------------- */

static bool
panel_target_serial(wchar_t *out, size_t n) {
    if (g_activeSerial[0]) {
        wcsncpy(out, g_activeSerial, n - 1);
        out[n - 1] = L'\0';
        return true;
    }
    if (g_hwnd && get_selected_serial(out, n)) {
        return true;
    }
    if (g_deviceCount > 0 && g_devices[0].serial[0]) {
        wcsncpy(out, g_devices[0].serial, n - 1);
        out[n - 1] = L'\0';
        return true;
    }
    out[0] = L'\0';
    return false;
}

static void
panel_refresh_device_label(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    wchar_t serial[160];
    if (panel_target_serial(serial, 160)) {
        wchar_t label[256];
        _snwprintf(label, 255, tr(S_PANEL_DEVICE), serial);
        label[255] = L'\0';
        SetDlgItemTextW(g_panelWnd, IDC_PANEL_DEVICE, label);
    } else {
        SetDlgItemTextW(g_panelWnd, IDC_PANEL_DEVICE, tr(S_PANEL_NO_DEVICE));
    }
}

struct panel_job {
    HWND panel;
    wchar_t cmd[4096];
    wchar_t label[160];
};

static DWORD WINAPI
panel_job_thread(LPVOID lp) {
    struct panel_job *p = lp;
    DWORD ec = 1;
    wchar_t *out = run_capture(p->cmd, &ec);
    wchar_t note[512];
    _snwprintf(note, 511, L"[panel] %s (exit %lu)", p->label,
               (unsigned long) ec);
    note[511] = L'\0';
    panel_post_log(note);
    if (ec != 0 && out && out[0]) {
        wchar_t *save = NULL;
        wchar_t *line = dd_strtok(out, L"\r\n", &save);
        if (line && line[0]) {
            wchar_t err[512];
            _snwprintf(err, 511, L"[panel] %s", line);
            err[511] = L'\0';
            panel_post_log(err);
        }
    }
    if (ec != 0 && p->panel && IsWindow(p->panel)) {
        wchar_t *msg = _wcsdup(tr(S_PANEL_ACTION_FAILED));
        if (msg && !PostMessageW(p->panel, WM_APP_PANEL_STATUS, 0,
                                 (LPARAM) msg)) {
            free(msg);
        }
    }
    free(out);
    free(p);
    return 0;
}

static void
panel_run_async(const wchar_t *label, const wchar_t *cmd) {
    struct panel_job *p = calloc(1, sizeof(*p));
    if (!p) {
        return;
    }
    p->panel = g_panelWnd;
    _snwprintf(p->cmd, 4095, L"%s", cmd);
    p->cmd[4095] = L'\0';
    _snwprintf(p->label, 159, L"%s", label);
    p->label[159] = L'\0';
    HANDLE th = CreateThread(NULL, 0, panel_job_thread, p, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(p);
    }
}

static void
panel_shell(const wchar_t *label, const wchar_t *script) {
    wchar_t serial[160];
    if (!panel_target_serial(serial, 160)) {
        panel_set_status(tr(S_PANEL_NO_DEVICE));
        panel_post_log(tr(S_PANEL_NO_DEVICE));
        return;
    }
    wchar_t *esc = panel_escape_dq(script);
    if (!esc) {
        return;
    }
    wchar_t cmd[4096];
    _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" shell \"%s\"", g_adbExe, serial,
               esc);
    cmd[4095] = L'\0';
    panel_set_status(label);
    panel_run_async(label, cmd);
    free(esc);
}

static void
panel_keyevent(const wchar_t *label, int keycode) {
    wchar_t script[64];
    _snwprintf(script, 63, L"input keyevent %d", keycode);
    script[63] = L'\0';
    panel_shell(label, script);
}

static void
panel_paste_clipboard(void) {
    if (!OpenClipboard(g_panelWnd)) {
        panel_set_status(tr(S_PANEL_NO_CLIP));
        return;
    }
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    wchar_t text[2048] = L"";
    bool ok = false;
    if (h) {
        const wchar_t *src = (const wchar_t *) GlobalLock(h);
        if (src) {
            wcsncpy(text, src, 2047);
            text[2047] = L'\0';
            GlobalUnlock(h);
            ok = true;
        }
    }
    CloseClipboard();
    if (!ok) {
        panel_set_status(tr(S_PANEL_NO_CLIP));
        return;
    }
    /* Strip line breaks; input text cannot type them. */
    wchar_t clean[2048];
    size_t j = 0;
    for (size_t i = 0; text[i] && j < 2040; ++i) {
        wchar_t c = text[i];
        if (c == L'\r' || c == L'\n' || c == L'\t') {
            clean[j++] = L' ';
        } else {
            clean[j++] = c;
        }
    }
    clean[j] = L'\0';
    if (!clean[0]) {
        panel_set_status(tr(S_PANEL_NO_CLIP));
        return;
    }

    wchar_t script[4200];
    wchar_t *d = script;
    const wchar_t *prefix = L"input text '";
    while (*prefix) {
        *d++ = *prefix++;
    }
    for (size_t i = 0; clean[i] && (size_t) (d - script) < 4090; ++i) {
        wchar_t c = clean[i];
        if (c == L'\'') {
            *d++ = L'\'';
            *d++ = L'\\';
            *d++ = L'\'';
            *d++ = L'\'';
        } else if (c == L' ') {
            *d++ = L'%';
            *d++ = L's';
        } else {
            *d++ = c;
        }
    }
    *d++ = L'\'';
    *d = L'\0';
    panel_shell(tr(S_PANEL_PASTE), script);
}

static const wchar_t *
panel_route_destination(const wchar_t *file) {
    if (has_ext_ci(file, L".jpg") || has_ext_ci(file, L".jpeg")
            || has_ext_ci(file, L".png") || has_ext_ci(file, L".gif")
            || has_ext_ci(file, L".webp") || has_ext_ci(file, L".bmp")
            || has_ext_ci(file, L".heic") || has_ext_ci(file, L".heif")) {
        return L"/sdcard/Pictures/";
    }
    if (has_ext_ci(file, L".pdf") || has_ext_ci(file, L".doc")
            || has_ext_ci(file, L".docx") || has_ext_ci(file, L".txt")
            || has_ext_ci(file, L".xls") || has_ext_ci(file, L".xlsx")
            || has_ext_ci(file, L".ppt") || has_ext_ci(file, L".pptx")
            || has_ext_ci(file, L".csv")) {
        return L"/sdcard/Documents/";
    }
    if (has_ext_ci(file, L".mp3") || has_ext_ci(file, L".wav")
            || has_ext_ci(file, L".flac") || has_ext_ci(file, L".m4a")
            || has_ext_ci(file, L".ogg") || has_ext_ci(file, L".aac")) {
        return L"/sdcard/Music/";
    }
    if (has_ext_ci(file, L".mp4") || has_ext_ci(file, L".mkv")
            || has_ext_ci(file, L".avi") || has_ext_ci(file, L".mov")
            || has_ext_ci(file, L".webm") || has_ext_ci(file, L".3gp")) {
        return L"/sdcard/Movies/";
    }
    return L"/sdcard/Download/";
}

static void
panel_push_file(const wchar_t *file) {
    wchar_t serial[160];
    if (!panel_target_serial(serial, 160)) {
        panel_set_status(tr(S_PANEL_NO_DEVICE));
        panel_post_log(tr(S_PANEL_NO_DEVICE));
        return;
    }
    wchar_t cmd[4096];
    if (has_ext_ci(file, L".apk")) {
        _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" install -r \"%s\"",
                   g_adbExe, serial, file);
        cmd[4095] = L'\0';
    } else {
        const wchar_t *dest = panel_route_destination(file);
        _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" push \"%s\" %s",
                   g_adbExe, serial, file, dest);
        cmd[4095] = L'\0';
    }
    panel_set_status(base_name_w(file));
    panel_run_async(base_name_w(file), cmd);
}

static void
panel_pick_and_push(void) {
    wchar_t file[MAX_PATH * 2] = L"";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_panelWnd;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.lpstrFilter =
        L"APK / All Files\0*.apk;*.*\0All Files\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn)) {
        panel_push_file(file);
    }
}

static void
panel_drop_files(HDROP hdrop) {
    UINT count = DragQueryFileW(hdrop, 0xFFFFFFFF, NULL, 0);
    for (UINT i = 0; i < count; ++i) {
        wchar_t file[MAX_PATH * 2];
        if (DragQueryFileW(hdrop, i, file, MAX_PATH * 2)) {
            panel_push_file(file);
        }
    }
    DragFinish(hdrop);
}

static void
panel_update_record_button(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_RECORD,
                    g_panelRecording ? tr(S_PANEL_STOP_REC)
                                     : tr(S_PANEL_RECORD));
    HWND h = GetDlgItem(g_panelWnd, IDC_PANEL_RECORD);
    if (h) {
        InvalidateRect(h, NULL, TRUE);
    }
}

struct panel_rec_stop {
    HWND panel;
    wchar_t serial[160];
    wchar_t remote[256];
    wchar_t local[MAX_PATH];
};

static DWORD WINAPI
panel_rec_stop_thread(LPVOID lp) {
    struct panel_rec_stop *p = lp;
    wchar_t cmd[4096];

    _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" shell \"pkill -INT screenrecord\"",
               g_adbExe, p->serial);
    cmd[4095] = L'\0';
    run_capture(cmd, NULL);
    Sleep(1500);

    _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" pull \"%s\" \"%s\"", g_adbExe,
               p->serial, p->remote, p->local);
    cmd[4095] = L'\0';
    DWORD ec = 1;
    wchar_t *out = run_capture(cmd, &ec);
    free(out);

    wchar_t note[1024];
    if (ec == 0) {
        _snwprintf(note, 1023, L"[panel] %s: %s", tr(S_PANEL_REC_STOPPED),
                   p->local);
        note[1023] = L'\0';
        panel_post_log(note);
        if (p->panel && IsWindow(p->panel)) {
            wchar_t *msg = _wcsdup(tr(S_PANEL_REC_STOPPED));
            if (msg && !PostMessageW(p->panel, WM_APP_PANEL_STATUS, 0,
                                     (LPARAM) msg)) {
                free(msg);
            }
        }
    } else {
        _snwprintf(note, 1023, L"[panel] %s (%s)", tr(S_PANEL_ACTION_FAILED),
                   p->remote);
        note[1023] = L'\0';
        panel_post_log(note);
        if (p->panel && IsWindow(p->panel)) {
            wchar_t *msg = _wcsdup(tr(S_PANEL_ACTION_FAILED));
            if (msg && !PostMessageW(p->panel, WM_APP_PANEL_STATUS, 0,
                                     (LPARAM) msg)) {
                free(msg);
            }
        }
    }
    free(p);
    return 0;
}

static BOOL
panel_spawn_detached(const wchar_t *cmdline) {
    wchar_t *cmd = _wcsdup(cmdline);
    if (!cmd) {
        return FALSE;
    }
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                             NULL, NULL, &si, &pi);
    free(cmd);
    if (ok) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    return ok;
}

static void
panel_toggle_record(void) {
    if (g_panelRecording) {
        g_panelRecording = false;
        panel_update_record_button();

        struct panel_rec_stop *p = calloc(1, sizeof(*p));
        if (!p) {
            return;
        }
        p->panel = g_panelWnd;
        wcsncpy(p->serial, g_panelRecSerial, 159);
        p->serial[159] = L'\0';
        wcsncpy(p->remote, g_panelRecRemote, 255);
        p->remote[255] = L'\0';
        wcsncpy(p->local, g_panelRecLocal, MAX_PATH - 1);
        p->local[MAX_PATH - 1] = L'\0';
        panel_set_status(tr(S_PANEL_WORKING));
        HANDLE th = CreateThread(NULL, 0, panel_rec_stop_thread, p, 0, NULL);
        if (th) {
            CloseHandle(th);
        } else {
            free(p);
        }
        return;
    }

    wchar_t serial[160];
    if (!panel_target_serial(serial, 160)) {
        panel_set_status(tr(S_PANEL_NO_DEVICE));
        panel_post_log(tr(S_PANEL_NO_DEVICE));
        return;
    }
    wchar_t ts[32];
    timestamp_w(ts, 32);
    _snwprintf(g_panelRecSerial, 159, L"%s", serial);
    g_panelRecSerial[159] = L'\0';
    _snwprintf(g_panelRecRemote, 255, L"/sdcard/DroidDesk/rec_%s.mp4", ts);
    g_panelRecRemote[255] = L'\0';
    wchar_t profile[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        wcscpy(profile, L".");
    }
    _snwprintf(g_panelRecLocal, MAX_PATH - 1,
               L"%s\\Videos\\DroidDesk\\rec_%s.mp4", profile, ts);
    g_panelRecLocal[MAX_PATH - 1] = L'\0';
    create_parent_dirs_w(g_panelRecLocal);

    wchar_t cmd[4096];
    _snwprintf(cmd, 4095,
               L"\"%s\" -s \"%s\" shell \"mkdir -p /sdcard/DroidDesk; "
               L"screenrecord --time-limit 300 %s\"",
               g_adbExe, serial, g_panelRecRemote);
    cmd[4095] = L'\0';
    if (!panel_spawn_detached(cmd)) {
        panel_set_status(tr(S_PANEL_ACTION_FAILED));
        return;
    }
    g_panelRecording = true;
    panel_update_record_button();
    panel_set_status(tr(S_PANEL_REC_STARTED));
    wchar_t note[512];
    _snwprintf(note, 511, L"[panel] %s: %s", tr(S_PANEL_REC_STARTED),
               g_panelRecRemote);
    note[511] = L'\0';
    panel_post_log(note);
}

/* ------------------------------------------------------------------------- */
/* Positioning beside the SDL mirror window                                  */
/* ------------------------------------------------------------------------- */

static BOOL CALLBACK
panel_find_mirror_proc(HWND h, LPARAM lp) {
    if (!IsWindowVisible(h)) {
        return TRUE;
    }
    wchar_t cls[64];
    GetClassNameW(h, cls, 64);
    if (wcscmp(cls, L"SDL_app") != 0 && wcscmp(cls, L"SDL_app3") != 0) {
        return TRUE;
    }
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    bool match = false;
    if (hp) {
        wchar_t exe[MAX_PATH];
        DWORD n = MAX_PATH;
        if (QueryFullProcessImageNameW(hp, 0, exe, &n)) {
            if (_wcsicmp(base_name_w(exe), L"droiddesk.exe") == 0) {
                match = true;
            }
        }
        CloseHandle(hp);
    }
    if (match) {
        *(HWND *) lp = h;
        return FALSE;
    }
    return TRUE;
}

static HWND
panel_find_mirror(void) {
    HWND found = NULL;
    EnumWindows(panel_find_mirror_proc, (LPARAM) &found);
    return found;
}

static RECT
panel_target_rect(bool collapse) {
    int w = collapse ? FAB_SIZE : PANEL_W;
    int h = collapse ? FAB_SIZE : PANEL_H;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.right - w - 8;
    int y = work.top + 80;
    HWND mirror = panel_find_mirror();
    RECT mr;
    if (mirror && GetWindowRect(mirror, &mr)) {
        /* Dock inside the mirror window's right edge. */
        int mh = mr.bottom - mr.top;
        x = mr.right - w - PANEL_INSET;
        y = mr.top + (mh - h) / 2;
        if (h <= mh - 16) {
            if (y < mr.top + 8) {
                y = mr.top + 8;
            }
            if (y + h > mr.bottom - 8) {
                y = mr.bottom - 8 - h;
            }
        }
    } else if (g_panelOwner && IsWindow(g_panelOwner)) {
        RECT orc;
        if (GetWindowRect(g_panelOwner, &orc)) {
            x = orc.right - w - 12;
            y = orc.top + 80;
        }
    }
    if (x < work.left + 4) {
        x = work.left + 4;
    }
    if (x + w > work.right - 4) {
        x = work.right - 4 - w;
    }
    if (y < work.top + 4) {
        y = work.top + 4;
    }
    if (y + h > work.bottom - 4) {
        y = work.bottom - 4 - h;
    }
    RECT r = { x, y, x + w, y + h };
    return r;
}

static void
panel_position_next_to_mirror(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd) || g_panelAnimating) {
        return;
    }
    RECT pr;
    GetWindowRect(g_panelWnd, &pr);
    RECT dst = panel_target_rect(g_panelCollapsed);
    if (dst.left != pr.left || dst.top != pr.top) {
        SetWindowPos(g_panelWnd, HWND_TOPMOST, dst.left, dst.top, 0, 0,
                     SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

/* ------------------------------------------------------------------------- */
/* Controls / painting                                                       */
/* ------------------------------------------------------------------------- */

static const int g_panelAllIds[] = {
    IDC_PANEL_COLLAPSE, IDC_PANEL_CLOSE, IDC_PANEL_DEVICE, IDC_PANEL_STATUS,
    IDC_PANEL_VOL_DOWN, IDC_PANEL_VOL_UP, IDC_PANEL_POWER, IDC_PANEL_BACK,
    IDC_PANEL_HOME, IDC_PANEL_RECENTS, IDC_PANEL_ROTATE, IDC_PANEL_DPI_DOWN,
    IDC_PANEL_DPI_UP, IDC_PANEL_SCREENSHOT, IDC_PANEL_RECORD, IDC_PANEL_PASTE,
    IDC_PANEL_PUSH, IDC_PANEL_WAKE, IDC_PANEL_SLEEP, IDC_PANEL_LOCK,
    IDC_PANEL_UNLOCK
};

static void panel_layout_expanded(bool show);

static void
panel_apply_language(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_COLLAPSE, tr(S_PANEL_COLLAPSE));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_CLOSE, tr(S_PANEL_CLOSE));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_VOL_DOWN, tr(S_PANEL_VOL_DOWN));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_VOL_UP, tr(S_PANEL_VOL_UP));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_POWER, tr(S_PANEL_POWER));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_BACK, tr(S_PANEL_BACK));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_HOME, tr(S_PANEL_HOME));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_RECENTS, tr(S_PANEL_RECENTS));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_ROTATE, tr(S_PANEL_ROTATE));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_DPI_DOWN, tr(S_PANEL_DPI_DOWN));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_DPI_UP, tr(S_PANEL_DPI_UP));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_SCREENSHOT, tr(S_PANEL_SCREENSHOT));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_PASTE, tr(S_PANEL_PASTE));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_PUSH, tr(S_PANEL_PUSH));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_WAKE, tr(S_PANEL_WAKE));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_SLEEP, tr(S_PANEL_SLEEP));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_LOCK, tr(S_PANEL_LOCK));
    SetDlgItemTextW(g_panelWnd, IDC_PANEL_UNLOCK, tr(S_PANEL_UNLOCK));
    panel_update_record_button();
    panel_refresh_device_label();
    InvalidateRect(g_panelWnd, NULL, TRUE);
}

static void
panel_move(int id, int x, int y, int w, int h, bool show) {
    HWND hc = GetDlgItem(g_panelWnd, id);
    if (!hc) {
        return;
    }
    MoveWindow(hc, x, y, w, h, TRUE);
    ShowWindow(hc, show ? SW_SHOW : SW_HIDE);
}

static void
panel_show_children(bool show) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    for (size_t i = 0; i < sizeof(g_panelAllIds) / sizeof(g_panelAllIds[0]);
         ++i) {
        HWND h = GetDlgItem(g_panelWnd, g_panelAllIds[i]);
        if (h) {
            ShowWindow(h, show ? SW_SHOW : SW_HIDE);
        }
    }
}

static void
panel_layout_expanded(bool show) {
    if (!g_panelWnd) {
        return;
    }
    int x0 = PAD;
    int x1 = PAD + HALF_W + GAP;
    int x2 = PAD + THIRD_W + GAP;
    int x3 = PAD + 2 * (THIRD_W + GAP);

    panel_move(IDC_PANEL_COLLAPSE, PANEL_W - PAD - 26, 10, 26, 26, show);
    panel_move(IDC_PANEL_CLOSE, PANEL_W - PAD - 26 - 4 - 26, 10, 26, 26, show);
    panel_move(IDC_PANEL_DEVICE, PAD, 40, INNER_W, 18, show);
    panel_move(IDC_PANEL_STATUS, PAD + 12, STATUS_Y, INNER_W - 12, 18, show);

    panel_move(IDC_PANEL_VOL_DOWN, x0, Y_MEDIA_ROW, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_VOL_UP, x1, Y_MEDIA_ROW, HALF_W, BTN_H, show);

    panel_move(IDC_PANEL_BACK, x0, Y_NAV_ROW, THIRD_W, BTN_H, show);
    panel_move(IDC_PANEL_HOME, x2, Y_NAV_ROW, THIRD_W, BTN_H, show);
    panel_move(IDC_PANEL_RECENTS, x3, Y_NAV_ROW, THIRD_W, BTN_H, show);
    panel_move(IDC_PANEL_ROTATE, x0, Y_NAV_ROT, INNER_W, BTN_H, show);

    panel_move(IDC_PANEL_SCREENSHOT, x0, Y_SCREEN_R1, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_RECORD, x1, Y_SCREEN_R1, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_DPI_DOWN, x0, Y_SCREEN_R2, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_DPI_UP, x1, Y_SCREEN_R2, HALF_W, BTN_H, show);

    panel_move(IDC_PANEL_POWER, x0, Y_POWER_ROW1, INNER_W, BTN_H, show);
    panel_move(IDC_PANEL_WAKE, x0, Y_POWER_ROW2, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_SLEEP, x1, Y_POWER_ROW2, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_LOCK, x0, Y_POWER_ROW3, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_UNLOCK, x1, Y_POWER_ROW3, HALF_W, BTN_H, show);

    panel_move(IDC_PANEL_PASTE, x0, Y_FILES_ROW, HALF_W, BTN_H, show);
    panel_move(IDC_PANEL_PUSH, x1, Y_FILES_ROW, HALF_W, BTN_H, show);
}

static void
panel_create_controls(void) {
    panel_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 10, 10,
              IDC_PANEL_COLLAPSE);
    panel_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 10, 10,
              IDC_PANEL_CLOSE);
    panel_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0,
              10, 10, IDC_PANEL_DEVICE);
    panel_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 0, 0,
              10, 10, IDC_PANEL_STATUS);

    static const int button_ids[] = {
        IDC_PANEL_VOL_DOWN, IDC_PANEL_VOL_UP, IDC_PANEL_BACK, IDC_PANEL_HOME,
        IDC_PANEL_RECENTS, IDC_PANEL_ROTATE, IDC_PANEL_SCREENSHOT,
        IDC_PANEL_RECORD, IDC_PANEL_DPI_DOWN, IDC_PANEL_DPI_UP,
        IDC_PANEL_POWER, IDC_PANEL_WAKE, IDC_PANEL_SLEEP, IDC_PANEL_LOCK,
        IDC_PANEL_UNLOCK, IDC_PANEL_PASTE, IDC_PANEL_PUSH
    };
    for (size_t i = 0; i < sizeof(button_ids) / sizeof(button_ids[0]); ++i) {
        panel_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 10, 10,
                  button_ids[i]);
    }

    for (size_t i = 0; i < sizeof(g_panelButtonIds) / sizeof(g_panelButtonIds[0]);
         ++i) {
        HWND h = GetDlgItem(g_panelWnd, g_panelButtonIds[i]);
        if (h) {
            set_font(h, (g_panelButtonIds[i] == IDC_PANEL_DEVICE
                         || g_panelButtonIds[i] == IDC_PANEL_STATUS)
                            ? g_fontSmall
                            : g_fontBodyBold);
        }
    }
    panel_layout_expanded(false);
}

/* ------------------------------------------------------------------------- */
/* Geometry / animation helpers                                              */
/* ------------------------------------------------------------------------- */

static void
panel_apply_region(int w, int h) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    int d;
    if (w <= FAB_SIZE) {
        d = FAB_SIZE;
    } else {
        d = FAB_SIZE - (w - FAB_SIZE) * 22 / (PANEL_W - FAB_SIZE);
        if (d < 32) {
            d = 32;
        }
        if (d > w) {
            d = w;
        }
    }
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, d, d);
    if (rgn) {
        SetWindowRgn(g_panelWnd, rgn, TRUE);
    }
}

static void
panel_set_window_rect(int x, int y, int w, int h) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    if (w < 8) {
        w = 8;
    }
    if (h < 8) {
        h = 8;
    }
    SetWindowPos(g_panelWnd, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE);
    panel_apply_region(w, h);
    InvalidateRect(g_panelWnd, NULL, FALSE);
}

static int
panel_ease_out(int t) {
    if (t <= 0) {
        return 0;
    }
    if (t >= 1000) {
        return 1000;
    }
    int u = 1000 - t;
    return 1000 - (int) (((long long) u * u * u) / 1000000);
}

static void
panel_anim_step(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd) || !g_panelAnimating) {
        return;
    }
    DWORD elapsed = GetTickCount() - g_panelAnimStart;
    int t = elapsed >= PANEL_ANIM_MS
                ? 1000
                : (int) (elapsed * 1000 / PANEL_ANIM_MS);
    int e = panel_ease_out(t);
    RECT f = g_panelAnimFrom;
    RECT d = g_panelAnimTo;
    int fw = f.right - f.left;
    int fh = f.bottom - f.top;
    int dw = d.right - d.left;
    int dh = d.bottom - d.top;
    int x = f.left + (d.left - f.left) * e / 1000;
    int y = f.top + (d.top - f.top) * e / 1000;
    int w = fw + (dw - fw) * e / 1000;
    int h = fh + (dh - fh) * e / 1000;
    panel_set_window_rect(x, y, w, h);
    if (t >= 1000) {
        g_panelAnimating = false;
        KillTimer(g_panelWnd, 4);
        if (!g_panelAnimToCollapsed) {
            panel_layout_expanded(true);
            panel_show_children(true);
        }
        InvalidateRect(g_panelWnd, NULL, TRUE);
        if (!g_panelAnimToCollapsed) {
            RedrawWindow(g_panelWnd, NULL, NULL,
                         RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN
                             | RDW_UPDATENOW);
        }
        panel_position_next_to_mirror();
    }
}

static void
panel_start_anim(bool collapse) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    RECT cur;
    GetWindowRect(g_panelWnd, &cur);
    RECT dst = panel_target_rect(collapse);
    g_panelAnimFrom = cur;
    g_panelAnimTo = dst;
    g_panelAnimStart = GetTickCount();
    g_panelAnimToCollapsed = collapse;
    g_panelAnimating = true;
    g_panelHoverId = 0;
    g_panelFabHover = false;
    g_panelFabDown = false;
    if (collapse) {
        g_panelCollapsed = true;
        panel_show_children(false);
    } else {
        g_panelCollapsed = false;
        panel_layout_expanded(false);
        panel_show_children(false);
    }
    SetTimer(g_panelWnd, 4, 15, NULL);
    panel_anim_step();
}

static void
panel_set_collapsed(bool collapse) {
    if (!g_panelWnd || !IsWindow(g_panelWnd)) {
        return;
    }
    if (g_panelAnimating) {
        if (collapse == g_panelAnimToCollapsed) {
            return;
        }
    } else if (collapse == g_panelCollapsed) {
        return;
    }
    panel_start_anim(collapse);
}

/* ------------------------------------------------------------------------- */
/* Painting                                                                  */
/* ------------------------------------------------------------------------- */

static void
panel_section_label(HDC hdc, int y, const wchar_t *text, COLORREF accent) {
    fill_round_rect(hdc, PAD, y + 3, PAD + 3, y + 12, 2, accent, accent);
    SelectObject(hdc, g_fontSmallBold);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, PANEL_DIM);
    RECT trc = { PAD + 9, y - 1, PANEL_W - PAD, y + 15 };
    DrawTextW(hdc, text, -1, &trc,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

static void
panel_paint_fab(HDC hdc, const RECT *rc) {
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;
    FillRect(hdc, rc, g_panelBrushBg);
    COLORREF fill = g_panelFabDown
                        ? PANEL_ACCENT_DIM
                        : (g_panelFabHover ? PANEL_ACCENT_HOT : PANEL_ACCENT);
    COLORREF ring = g_panelFabHover ? RGB(191, 219, 254) : PANEL_ACCENT_EDGE;
    HBRUSH br = CreateSolidBrush(ring);
    HPEN pen = CreatePen(PS_SOLID, 1, ring);
    HGDIOBJ ob = SelectObject(hdc, br);
    HGDIOBJ op = SelectObject(hdc, pen);
    Ellipse(hdc, 0, 0, w, h);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);
    br = CreateSolidBrush(fill);
    pen = CreatePen(PS_SOLID, 1, fill);
    ob = SelectObject(hdc, br);
    op = SelectObject(hdc, pen);
    Ellipse(hdc, 2, 2, w - 2, h - 2);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);
    panel_draw_gamepad(hdc, w / 2, h / 2, 14, RGB(255, 255, 255), fill);
}

static void
panel_paint(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    FillRect(hdc, &rc, g_panelBrushBg);
    if (g_panelCollapsed && !g_panelAnimating) {
        panel_paint_fab(hdc, &rc);
        return;
    }
    if (g_panelAnimating) {
        HPEN pen = CreatePen(PS_SOLID, 1, PANEL_BORDER);
        HGDIOBJ old = SelectObject(hdc, pen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        RoundRect(hdc, 0, 0, rc.right, rc.bottom, 32, 32);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, old);
        DeleteObject(pen);
        return;
    }

    SetBkMode(hdc, TRANSPARENT);

    /* Header band */
    RECT hb = { 0, 0, rc.right, HEADER_H };
    FillRect(hdc, &hb, g_panelBrushHeader);

    /* Accent badge with controller glyph */
    fill_round_rect(hdc, PAD, 8, PAD + 32, 40, 9, PANEL_ACCENT,
                    RGB(96, 165, 250));
    panel_draw_gamepad(hdc, PAD + 16, 25, 10, RGB(255, 255, 255),
                       PANEL_ACCENT);

    /* Title */
    SelectObject(hdc, g_fontBodyBold);
    SetTextColor(hdc, PANEL_TEXT);
    RECT trc = { PAD + 41, 6, PANEL_W - PAD - 58, 42 };
    DrawTextW(hdc, tr(S_PANEL_TITLE), -1, &trc,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
                  | DT_NOPREFIX);

    /* Dividers */
    HBRUSH line = CreateSolidBrush(PANEL_BORDER);
    RECT lr = { 0, HEADER_H - 1, rc.right, HEADER_H };
    FillRect(hdc, &lr, line);
    RECT lr2 = { PAD, STATUS_Y - 10, rc.right - PAD, STATUS_Y - 9 };
    FillRect(hdc, &lr2, line);
    DeleteObject(line);

    /* Color-coded section labels */
    panel_section_label(hdc, Y_MEDIA_LBL, tr(S_PANEL_SEC_MEDIA),
                        RGB(96, 165, 250));
    panel_section_label(hdc, Y_NAV_LBL, tr(S_PANEL_SEC_NAV),
                        RGB(56, 189, 248));
    panel_section_label(hdc, Y_SCREEN_LBL, tr(S_PANEL_SEC_SCREEN),
                        RGB(167, 139, 250));
    panel_section_label(hdc, Y_POWER_LBL, tr(S_PANEL_SEC_POWER),
                        RGB(251, 191, 36));
    panel_section_label(hdc, Y_FILES_LBL, tr(S_PANEL_SEC_FILES),
                        RGB(52, 211, 153));

    /* Status indicator dot */
    wchar_t status[128] = L"";
    if (g_panelWnd && IsWindow(g_panelWnd)) {
        GetDlgItemTextW(g_panelWnd, IDC_PANEL_STATUS, status, 128);
    }
    COLORREF dot = RGB(52, 211, 153);
    if (wcscmp(status, tr(S_PANEL_WORKING)) == 0) {
        dot = RGB(251, 191, 36);
    } else if (wcscmp(status, tr(S_PANEL_ACTION_FAILED)) == 0
               || wcscmp(status, tr(S_PANEL_NO_DEVICE)) == 0
               || wcscmp(status, tr(S_PANEL_NO_CLIP)) == 0) {
        dot = RGB(248, 113, 113);
    }
    HBRUSH dbr = CreateSolidBrush(dot);
    HPEN dpen = CreatePen(PS_SOLID, 1, dot);
    HGDIOBJ dob = SelectObject(hdc, dbr);
    HGDIOBJ dop = SelectObject(hdc, dpen);
    Ellipse(hdc, PAD + 1, STATUS_Y + 6, PAD + 8, STATUS_Y + 13);
    SelectObject(hdc, dob);
    SelectObject(hdc, dop);
    DeleteObject(dbr);
    DeleteObject(dpen);

    /* Border follows the rounded window region */
    HPEN bpen = CreatePen(PS_SOLID, 1, PANEL_BORDER);
    HGDIOBJ bold = SelectObject(hdc, bpen);
    HGDIOBJ bbrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    RoundRect(hdc, 0, 0, rc.right, rc.bottom, 32, 32);
    SelectObject(hdc, bbrush);
    SelectObject(hdc, bold);
    DeleteObject(bpen);
}

static void
panel_draw_button(const DRAWITEMSTRUCT *dis) {
    int id = (int) dis->CtlID;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool disabled = (dis->itemState & (ODS_DISABLED | ODS_GRAYED)) != 0;
    bool hover = (g_panelHoverId == id) || pressed;
    RECT rc = dis->rcItem;
    wchar_t text[128] = L"";
    GetWindowTextW(dis->hwndItem, text, 128);

    COLORREF fill, border, fg;
    int radius = BTN_R;
    HFONT font = g_fontBodyBold;

    if (id == IDC_PANEL_COLLAPSE || id == IDC_PANEL_CLOSE) {
        FillRect(dis->hDC, &rc, g_panelBrushHeader);
        radius = 8;
        bool isClose = (id == IDC_PANEL_CLOSE);
        if (pressed) {
            fill = isClose ? PANEL_RED_DN : PANEL_CARD_PRESS;
            border = isClose ? PANEL_RED_HOT : PANEL_BORDER_HOT;
            fg = RGB(255, 255, 255);
        } else if (hover) {
            fill = isClose ? RGB(127, 29, 29) : PANEL_CARD_HOVER;
            border = isClose ? RGB(248, 113, 113) : PANEL_BORDER_HOT;
            fg = isClose ? RGB(254, 202, 202) : PANEL_TEXT;
        } else {
            fill = PANEL_HEADER;
            border = PANEL_HEADER;
            fg = PANEL_MUTED;
        }
    } else {
        FillRect(dis->hDC, &rc, g_panelBrushBg);
        bool isShot = (id == IDC_PANEL_SCREENSHOT);
        bool isRec = (id == IDC_PANEL_RECORD);
        if (isShot) {
            fill = pressed ? PANEL_ACCENT_DIM
                           : (hover ? PANEL_ACCENT_HOT : PANEL_ACCENT);
            border = pressed ? PANEL_ACCENT_DIM : RGB(96, 165, 250);
            fg = RGB(255, 255, 255);
        } else if (isRec && g_panelRecording) {
            fill = pressed ? PANEL_RED_DN : (hover ? PANEL_RED_HOT : PANEL_RED);
            border = RGB(248, 113, 113);
            fg = RGB(255, 255, 255);
        } else if (isRec) {
            fill = pressed ? PANEL_CARD_PRESS
                           : (hover ? PANEL_CARD_HOVER : PANEL_CARD);
            border = (hover || pressed) ? RGB(248, 113, 113) : PANEL_BORDER;
            fg = RGB(248, 113, 113);
        } else {
            fill = pressed ? PANEL_CARD_PRESS
                           : (hover ? PANEL_CARD_HOVER : PANEL_CARD);
            border = (hover || pressed) ? PANEL_BORDER_HOT : PANEL_BORDER;
            fg = disabled ? PANEL_DIM : PANEL_TEXT;
        }
    }

    /* Erase the whole button rect first so rounded corners never expose a
     * default background. */
    fill_round_rect(dis->hDC, rc.left, rc.top, rc.right - 1, rc.bottom - 1,
                    radius, fill, border);
    HGDIOBJ oldFont = SelectObject(dis->hDC, font);
    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, fg);
    RECT trc = rc;
    DrawTextW(dis->hDC, text, -1, &trc,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
                  | DT_NOPREFIX);
    SelectObject(dis->hDC, oldFont);
}

/* ------------------------------------------------------------------------- */
/* Hover / position timers                                                   */
/* ------------------------------------------------------------------------- */

static void
panel_update_hover(void) {
    if (!g_panelWnd || !IsWindow(g_panelWnd) || !IsWindowVisible(g_panelWnd)) {
        return;
    }
    POINT pt;
    GetCursorPos(&pt);
    RECT pr;
    GetWindowRect(g_panelWnd, &pr);
    int newHover = 0;
    bool fabHover = false;
    if (g_panelAnimating) {
        /* no hover feedback while moving */
    } else if (g_panelCollapsed) {
        fabHover = PtInRect(&pr, pt) != 0;
    } else if (PtInRect(&pr, pt)) {
        HWND h = WindowFromPoint(pt);
        if (h && h != g_panelWnd && IsChild(g_panelWnd, h)) {
            wchar_t cls[16];
            GetClassNameW(h, cls, 16);
            if (_wcsicmp(cls, L"Button") == 0) {
                newHover = GetDlgCtrlID(h);
            }
        }
    }
    if (newHover == g_panelHoverId && fabHover == g_panelFabHover) {
        return;
    }
    int old = g_panelHoverId;
    g_panelHoverId = newHover;
    g_panelFabHover = fabHover;
    if (g_panelCollapsed) {
        InvalidateRect(g_panelWnd, NULL, FALSE);
    } else {
        if (old) {
            HWND h = GetDlgItem(g_panelWnd, old);
            if (h) {
                InvalidateRect(h, NULL, FALSE);
            }
        }
        if (newHover) {
            HWND h = GetDlgItem(g_panelWnd, newHover);
            if (h) {
                InvalidateRect(h, NULL, FALSE);
            }
        }
    }
}

static void
panel_tick_position(HWND hwnd) {
    if (g_panelAnimating) {
        return;
    }
    HWND mirror = panel_find_mirror();
    if (mirror) {
        g_panelSawMirror = true;
        g_panelMissTicks = 0;
    } else if (g_panelSawMirror) {
        /* The mirror window closed: retire the docked panel shortly after. */
        if (++g_panelMissTicks > 16) {
            DestroyWindow(hwnd);
            return;
        }
    }
    panel_position_next_to_mirror();
}

/* ------------------------------------------------------------------------- */
/* Window procedure                                                          */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK
panel_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_panelWnd = hwnd;
        if (!g_panelBrushBg) {
            g_panelBrushBg = CreateSolidBrush(PANEL_BG);
        }
        if (!g_panelBrushHeader) {
            g_panelBrushHeader = CreateSolidBrush(PANEL_HEADER);
        }
        panel_create_controls();
        panel_apply_language();
        panel_set_status(tr(S_PANEL_READY));
        DragAcceptFiles(hwnd, TRUE);
        SetTimer(hwnd, 2, 150, NULL);
        SetTimer(hwnd, 3, 60, NULL);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        panel_paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC) wParam;
        HWND ctl = (HWND) lParam;
        SetBkMode(hdc, OPAQUE);
        if (ctl && GetDlgCtrlID(ctl) == IDC_PANEL_DEVICE) {
            SetBkColor(hdc, PANEL_HEADER);
            SetTextColor(hdc, PANEL_MUTED);
            return (LRESULT) (g_panelBrushHeader ? g_panelBrushHeader
                                                : g_panelBrushBg);
        }
        SetBkColor(hdc, PANEL_BG);
        SetTextColor(hdc, PANEL_MUTED);
        return (LRESULT) g_panelBrushBg;
    }

    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC) wParam;
        SetBkColor(hdc, PANEL_BG);
        return (LRESULT) g_panelBrushBg;
    }

    case WM_SETCURSOR:
        if (g_panelCollapsed && (HWND) wParam == hwnd
                && LOWORD(lParam) == HTCLIENT) {
            SetCursor(LoadCursorW(NULL, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_LBUTTONDOWN:
        if (g_panelCollapsed && !g_panelAnimating) {
            g_panelFabDown = true;
            g_panelFabHover = true;
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_LBUTTONUP:
        if (g_panelFabDown) {
            g_panelFabDown = false;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            POINT pt;
            pt.x = (short) LOWORD(lParam);
            pt.y = (short) HIWORD(lParam);
            RECT cr;
            GetClientRect(hwnd, &cr);
            InvalidateRect(hwnd, NULL, FALSE);
            if (PtInRect(&cr, pt)) {
                panel_set_collapsed(false);
            }
        }
        return 0;

    case WM_CAPTURECHANGED:
        if (g_panelFabDown) {
            g_panelFabDown = false;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_TIMER:
        if (wParam == 1) {
            KillTimer(hwnd, 1);
            panel_set_status(tr(S_PANEL_READY));
        } else if (wParam == 2) {
            panel_tick_position(hwnd);
        } else if (wParam == 3) {
            panel_update_hover();
        } else if (wParam == 4) {
            panel_anim_step();
        }
        return 0;

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *) lParam;
        panel_draw_button(dis);
        return TRUE;
    }

    case WM_APP_PANEL_STATUS: {
        wchar_t *text = (wchar_t *) lParam;
        if (text) {
            panel_set_status(text);
            free(text);
        }
        return 0;
    }

    case WM_DROPFILES:
        panel_drop_files((HDROP) wParam);
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        switch (id) {
        case IDC_PANEL_COLLAPSE:
            panel_set_collapsed(!g_panelCollapsed);
            break;
        case IDC_PANEL_CLOSE:
            DestroyWindow(hwnd);
            break;
        case IDC_PANEL_VOL_DOWN:
            panel_keyevent(tr(S_PANEL_VOL_DOWN), 25);
            break;
        case IDC_PANEL_VOL_UP:
            panel_keyevent(tr(S_PANEL_VOL_UP), 24);
            break;
        case IDC_PANEL_POWER:
            panel_keyevent(tr(S_PANEL_POWER), 26);
            break;
        case IDC_PANEL_BACK:
            panel_keyevent(tr(S_PANEL_BACK), 4);
            break;
        case IDC_PANEL_HOME:
            panel_keyevent(tr(S_PANEL_HOME), 3);
            break;
        case IDC_PANEL_RECENTS:
            panel_keyevent(tr(S_PANEL_RECENTS), 187);
            break;
        case IDC_PANEL_ROTATE:
            panel_shell(tr(S_PANEL_ROTATE),
                L"r=$(settings get system user_rotation); "
                L"case $r in 0) n=1;; 1) n=2;; 2) n=3;; *) n=0;; esac; "
                L"settings put system accelerometer_rotation 0; "
                L"settings put system user_rotation $n");
            break;
        case IDC_PANEL_DPI_DOWN:
            panel_shell(tr(S_PANEL_DPI_DOWN),
                L"d=$(wm density | tr -d ' ' | grep -o 'density:[0-9]*' "
                L"| tail -1 | cut -d: -f2); [ -z \"$d\" ] && d=420; "
                L"n=$((d-20)); [ $n -lt 120 ] && n=120; wm density $n");
            break;
        case IDC_PANEL_DPI_UP:
            panel_shell(tr(S_PANEL_DPI_UP),
                L"d=$(wm density | tr -d ' ' | grep -o 'density:[0-9]*' "
                L"| tail -1 | cut -d: -f2); [ -z \"$d\" ] && d=420; "
                L"n=$((d+20)); wm density $n");
            break;
        case IDC_PANEL_SCREENSHOT: {
            wchar_t serial[160];
            if (!panel_target_serial(serial, 160)) {
                panel_set_status(tr(S_PANEL_NO_DEVICE));
                break;
            }
            panel_set_status(tr(S_PANEL_SCREENSHOT));
            start_screenshot_async(serial);
            break;
        }
        case IDC_PANEL_RECORD:
            panel_toggle_record();
            break;
        case IDC_PANEL_PASTE:
            panel_paste_clipboard();
            break;
        case IDC_PANEL_PUSH:
            panel_pick_and_push();
            break;
        case IDC_PANEL_WAKE:
            panel_keyevent(tr(S_PANEL_WAKE), 224);
            break;
        case IDC_PANEL_SLEEP:
            panel_keyevent(tr(S_PANEL_SLEEP), 223);
            break;
        case IDC_PANEL_LOCK:
            panel_keyevent(tr(S_PANEL_LOCK), 223);
            break;
        case IDC_PANEL_UNLOCK:
            panel_shell(tr(S_PANEL_UNLOCK),
                        L"input keyevent 224; wm dismiss-keyguard");
            break;
        default:
            break;
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        KillTimer(hwnd, 2);
        KillTimer(hwnd, 3);
        KillTimer(hwnd, 4);
        if (g_panelWnd == hwnd) {
            g_panelWnd = NULL;
            g_panelCollapsed = false;
            g_panelAnimating = false;
            g_panelHoverId = 0;
            g_panelFabHover = false;
            g_panelFabDown = false;
            g_panelSawMirror = false;
            g_panelMissTicks = 0;
        }
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ------------------------------------------------------------------------- */
/* Public API                                                                */
/* ------------------------------------------------------------------------- */

bool
panel_is_open(void) {
    return g_panelWnd && IsWindow(g_panelWnd) && IsWindowVisible(g_panelWnd);
}

void
panel_refresh_devices(void) {
    panel_refresh_device_label();
}

void
panel_reapply_language(void) {
    if (g_panelWnd && IsWindow(g_panelWnd)) {
        panel_apply_language();
    }
}

static void
panel_ensure(HWND owner, bool activate, bool start_collapsed) {
    if (owner) {
        g_panelOwner = owner;
    }
    if (g_panelWnd && IsWindow(g_panelWnd)) {
        if (!IsWindowVisible(g_panelWnd)) {
            ShowWindow(g_panelWnd, activate ? SW_SHOWNORMAL
                                            : SW_SHOWNOACTIVATE);
        }
        if (activate) {
            SetForegroundWindow(g_panelWnd);
        }
        panel_position_next_to_mirror();
        return;
    }

    if (!g_panelClassReg) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.style = CS_DROPSHADOW;
        wc.lpfnWndProc = panel_proc;
        wc.hInstance = g_hinst;
        wc.hIcon = LoadIconW(g_hinst, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = g_panelBrushBg ? g_panelBrushBg : g_brushBg;
        wc.lpszClassName = PANEL_CLASS;
        RegisterClassExW(&wc);
        g_panelClassReg = true;
    }

    g_panelCollapsed = start_collapsed;
    g_panelAnimating = false;
    g_panelHoverId = 0;
    g_panelFabHover = false;
    g_panelFabDown = false;
    g_panelSawMirror = false;
    g_panelMissTicks = 0;

    RECT trc = panel_target_rect(start_collapsed);
    int w = trc.right - trc.left;
    int h = trc.bottom - trc.top;
    DWORD style = WS_POPUP | WS_CLIPCHILDREN;
    DWORD ex = WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
    HWND hwnd = CreateWindowExW(ex, PANEL_CLASS, tr(S_PANEL_TITLE), style,
                                trc.left, trc.top, w, h, owner, NULL, g_hinst,
                                NULL);
    if (!hwnd) {
        return;
    }
    panel_apply_region(w, h);
    if (start_collapsed) {
        panel_show_children(false);
    } else {
        panel_layout_expanded(true);
        panel_show_children(true);
    }
    InvalidateRect(hwnd, NULL, TRUE);
    ShowWindow(hwnd, activate ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
    UpdateWindow(hwnd);
}

void
open_control_panel(HWND owner) {
    if (g_panelWnd && IsWindow(g_panelWnd)) {
        if (!IsWindowVisible(g_panelWnd)) {
            ShowWindow(g_panelWnd, SW_SHOW);
        }
        if (g_panelCollapsed) {
            panel_set_collapsed(false);
        }
        SetForegroundWindow(g_panelWnd);
        panel_position_next_to_mirror();
        return;
    }
    panel_ensure(owner ? owner : g_hwnd, true, false);
}

void
panel_auto_show(void) {
    panel_ensure(g_hwnd, false, true);
}
