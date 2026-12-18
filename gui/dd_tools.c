/* DroidDesk Launcher - Phone Tools window: device info, battery, network,
 * notifications, apps, live text input, shell, multi-device broadcast. */
#include "dd_app.h"

HWND g_toolsWnd = NULL;

static bool g_toolsClassReg = false;

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

static HWND
tools_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD ex,
          int x, int y, int w, int h, int id) {
    return CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y,
                           w, h, g_toolsWnd, (HMENU) (INT_PTR) id, g_hinst,
                           NULL);
}

static void
post_main_log(const wchar_t *line) {
    if (!g_hwnd || !line) {
        return;
    }
    wchar_t *copy = _wcsdup(line);
    if (copy && !PostMessageW(g_hwnd, WM_APP_LOG, 0, (LPARAM) copy)) {
        free(copy);
    }
}

static void
tools_append(const wchar_t *text) {
    if (!g_toolsWnd || !text) {
        return;
    }
    HWND h = GetDlgItem(g_toolsWnd, IDC_TOOLS_OUT);
    if (!h) {
        return;
    }
    int len = GetWindowTextLengthW(h);
    SendMessageW(h, EM_SETSEL, (WPARAM) len, (LPARAM) len);
    SendMessageW(h, EM_REPLACESEL, FALSE, (LPARAM) text);
    SendMessageW(h, EM_SCROLLCARET, 0, 0);
}

/* Make a copy of s with every newline normalized to CRLF for Edit controls. */
static wchar_t *
crlf_dup(const wchar_t *s) {
    if (!s) {
        return _wcsdup(L"");
    }
    size_t n = wcslen(s);
    wchar_t *out = malloc((n * 2 + 2) * sizeof(wchar_t));
    if (!out) {
        return NULL;
    }
    wchar_t *d = out;
    for (size_t i = 0; i < n; ++i) {
        wchar_t c = s[i];
        if (c == L'\r') {
            if (i + 1 < n && s[i + 1] == L'\n') {
                continue;
            }
            *d++ = L'\r';
            *d++ = L'\n';
        } else if (c == L'\n') {
            *d++ = L'\r';
            *d++ = L'\n';
        } else {
            *d++ = c;
        }
    }
    *d = L'\0';
    return out;
}

/* Escape a shell command so it can live inside a double-quoted Windows
 * command-line argument passed to adb.exe. */
static wchar_t *
escape_dq(const wchar_t *in) {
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

/* ------------------------------------------------------------------------- */
/* Async command execution                                                   */
/* ------------------------------------------------------------------------- */

struct tools_job {
    HWND notify;
    wchar_t cmd[4096];
    wchar_t label[512];
};

static DWORD WINAPI
tools_job_thread(LPVOID lp) {
    struct tools_job *p = lp;
    DWORD ec = 1;
    wchar_t *out = run_capture(p->cmd, &ec);
    wchar_t *norm = crlf_dup(out ? out : L"");
    free(out);

    size_t nl = norm ? wcslen(norm) : 0;
    size_t cap = wcslen(p->label) + nl + 128;
    wchar_t *msg = malloc(cap * sizeof(wchar_t));
    if (msg) {
        _snwprintf(msg, cap - 1, L"== %s (exit %lu) ==\r\n%s%s\r\n\r\n",
                   p->label, (unsigned long) ec, norm ? norm : L"",
                   (nl && norm[nl - 1] != L'\n') ? L"\r\n" : L"");
        msg[cap - 1] = L'\0';
        if (!PostMessageW(p->notify, WM_APP_TOOLS_OUT, 0, (LPARAM) msg)) {
            free(msg);
        }
    }
    free(norm);

    wchar_t note[640];
    _snwprintf(note, 639, L"[tools] %s (exit %lu)", p->label,
               (unsigned long) ec);
    note[639] = L'\0';
    post_main_log(note);

    free(p);
    return 0;
}

static void
tools_run_async(const wchar_t *label, const wchar_t *cmd) {
    if (!g_toolsWnd) {
        return;
    }
    size_t clen = wcslen(cmd);
    wchar_t *echo = malloc((clen + 8) * sizeof(wchar_t));
    if (echo) {
        _snwprintf(echo, clen + 7, L"> %s\r\n", cmd);
        echo[clen + 7] = L'\0';
        tools_append(echo);
        free(echo);
    }

    struct tools_job *p = calloc(1, sizeof(*p));
    if (!p) {
        return;
    }
    p->notify = g_toolsWnd;
    _snwprintf(p->cmd, 4095, L"%s", cmd);
    p->cmd[4095] = L'\0';
    _snwprintf(p->label, 511, L"%s", label);
    p->label[511] = L'\0';
    HANDLE th = CreateThread(NULL, 0, tools_job_thread, p, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(p);
        tools_append(L"Failed to start command thread.\r\n");
    }
}

static bool
tools_all_selected(void) {
    if (!g_toolsWnd) {
        return false;
    }
    HWND h = GetDlgItem(g_toolsWnd, IDC_TOOLS_ALL);
    return h && SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static int
collect_targets(wchar_t targets[][160], int max) {
    if (!g_toolsWnd) {
        return 0;
    }
    if (tools_all_selected()) {
        int n = g_deviceCount;
        if (n > max) {
            n = max;
        }
        for (int i = 0; i < n; ++i) {
            _snwprintf(targets[i], 159, L"%s", g_devices[i].serial);
            targets[i][159] = L'\0';
        }
        return n;
    }
    HWND cb = GetDlgItem(g_toolsWnd, IDC_TOOLS_DEVICE);
    int sel = cb ? (int) SendMessageW(cb, CB_GETCURSEL, 0, 0) : -1;
    if (sel >= 0 && sel < g_deviceCount) {
        _snwprintf(targets[0], 159, L"%s", g_devices[sel].serial);
        targets[0][159] = L'\0';
        return 1;
    }
    return 0;
}

static void
run_shell_targets(const wchar_t *label, const wchar_t *shellcmd) {
    if (!g_toolsWnd) {
        return;
    }
    wchar_t *esc = escape_dq(shellcmd);
    if (!esc) {
        return;
    }

    wchar_t targets[MAX_DEVICES][160];
    int n = collect_targets(targets, MAX_DEVICES);
    if (n == 0) {
        wchar_t line[512];
        _snwprintf(line, 511, L"%s\r\n\r\n", tr(S_TOOLS_NO_DEVICE));
        line[511] = L'\0';
        tools_append(line);
        free(esc);
        return;
    }

    for (int i = 0; i < n; ++i) {
        wchar_t cmd[4600];
        wchar_t lbl[512];
        _snwprintf(cmd, 4599, L"\"%s\" -s \"%s\" shell \"%s\"", g_adbExe,
                   targets[i], esc);
        cmd[4599] = L'\0';
        _snwprintf(lbl, 511, L"%s [%s]", label, targets[i]);
        lbl[511] = L'\0';
        tools_run_async(lbl, cmd);
    }
    free(esc);
}

/* ------------------------------------------------------------------------- */
/* Actions                                                                   */
/* ------------------------------------------------------------------------- */

static void
do_quick(int which) {
    switch (which) {
    case 1:
        run_shell_targets(L"Device Info",
            L"getprop ro.product.manufacturer; "
            L"getprop ro.product.model; "
            L"getprop ro.build.version.release; "
            L"getprop ro.build.version.sdk; wm size; wm density; "
            L"getprop ro.serialno");
        break;
    case 2:
        run_shell_targets(L"Battery", L"dumpsys battery");
        break;
    case 3:
        run_shell_targets(L"Network",
            L"ip -4 addr; echo ---ROUTE---; ip route; echo ---WIFI---; "
            L"dumpsys wifi | grep -E "
            L"'SSID|Wi-Fi is|mNetworkInfo|WifiInfo'");
        break;
    case 4:
        run_shell_targets(L"Notifications",
            L"dumpsys notification --noredact");
        break;
    case 5:
        run_shell_targets(L"Apps",
            L"pm list packages -3; echo ---SYSTEM-FIRST-40---; "
            L"pm list packages -s | head -n 40");
        break;
    default:
        break;
    }
}

static void
do_send_text(void) {
    if (!g_toolsWnd) {
        return;
    }
    wchar_t text[1024] = L"";
    GetDlgItemTextW(g_toolsWnd, IDC_TOOLS_SEND_EDIT, text, 1024);
    if (!text[0]) {
        SetFocus(GetDlgItem(g_toolsWnd, IDC_TOOLS_SEND_EDIT));
        return;
    }

    /* Device-side: input text '<escaped>'  (spaces become %s). */
    wchar_t devicecmd[4096];
    wchar_t *d = devicecmd;
    const wchar_t *prefix = L"input text '";
    while (*prefix) {
        *d++ = *prefix++;
    }
    for (size_t i = 0; text[i] && (size_t) (d - devicecmd) < 4000; ++i) {
        wchar_t c = text[i];
        if (c == L'\'') {
            *d++ = L'\'';
            *d++ = L'\\';
            *d++ = L'\'';
            *d++ = L'\'';
        } else if (c == L' ' || c == L'\r' || c == L'\n' || c == L'\t') {
            *d++ = L'%';
            *d++ = L's';
        } else {
            *d++ = c;
        }
    }
    *d++ = L'\'';
    *d = L'\0';

    run_shell_targets(L"input text", devicecmd);
    wchar_t line[512];
    _snwprintf(line, 511, L"%s\r\n", tr(S_TOOLS_SENT));
    line[511] = L'\0';
    tools_append(line);
}

static void
do_custom_shell(void) {
    if (!g_toolsWnd) {
        return;
    }
    wchar_t cmd[2048] = L"";
    GetDlgItemTextW(g_toolsWnd, IDC_TOOLS_CMD_EDIT, cmd, 2048);
    trim_w(cmd);
    if (!cmd[0]) {
        SetFocus(GetDlgItem(g_toolsWnd, IDC_TOOLS_CMD_EDIT));
        return;
    }
    run_shell_targets(L"shell", cmd);
}

static void
copy_output(void) {
    if (!g_toolsWnd) {
        return;
    }
    HWND h = GetDlgItem(g_toolsWnd, IDC_TOOLS_OUT);
    if (!h) {
        return;
    }
    int len = GetWindowTextLengthW(h);
    if (len <= 0) {
        return;
    }
    wchar_t *buf = malloc(((size_t) len + 1) * sizeof(wchar_t));
    if (!buf) {
        return;
    }
    GetWindowTextW(h, buf, len + 1);
    if (OpenClipboard(g_toolsWnd)) {
        EmptyClipboard();
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE,
                                  ((size_t) len + 1) * sizeof(wchar_t));
        if (mem) {
            wchar_t *dst = GlobalLock(mem);
            if (dst) {
                memcpy(dst, buf, ((size_t) len + 1) * sizeof(wchar_t));
                GlobalUnlock(mem);
                if (!SetClipboardData(CF_UNICODETEXT, mem)) {
                    GlobalFree(mem);
                }
            } else {
                GlobalFree(mem);
            }
        }
        CloseClipboard();
    }
    free(buf);
}

/* ------------------------------------------------------------------------- */
/* Controls / layout / painting                                              */
/* ------------------------------------------------------------------------- */

static void
tools_apply_language(void) {
    if (!g_toolsWnd) {
        return;
    }
    SetWindowTextW(g_toolsWnd, tr(S_TOOLS_TITLE));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_INFO, tr(S_TOOLS_INFO));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_BATTERY, tr(S_TOOLS_BATTERY));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_NETWORK, tr(S_TOOLS_NETWORK));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_NOTIF, tr(S_TOOLS_NOTIF));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_APPS, tr(S_TOOLS_APPS));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_SEND, tr(S_TOOLS_SEND));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_RUN, tr(S_TOOLS_RUN));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_COPY, tr(S_TOOLS_COPY));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_CLEAR, tr(S_TOOLS_CLEAR));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_CLOSE, tr(S_TOOLS_CLOSE));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_ALL, tr(S_TOOLS_ALL));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_DEV_LBL, tr(S_TOOLS_DEVICE));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_SEND_LBL, tr(S_TOOLS_TEXT_LBL));
    SetDlgItemTextW(g_toolsWnd, IDC_TOOLS_CMD_LBL, tr(S_TOOLS_CMD));

    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_DEV_LBL), g_fontSmallBold);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_SEND_LBL), g_fontSmall);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_CMD_LBL), g_fontSmall);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_DEVICE), g_fontBody);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_ALL), g_fontBody);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_SEND_EDIT), g_fontBody);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_CMD_EDIT), g_fontBody);
    set_font(GetDlgItem(g_toolsWnd, IDC_TOOLS_OUT), g_fontBody);

    InvalidateRect(g_toolsWnd, NULL, TRUE);
}

static void
tools_create_controls(HWND hwnd) {
    (void) hwnd;
    /* Device row */
    tools_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 32, 92, 66, 20,
              IDC_TOOLS_DEV_LBL);
    tools_ctl(L"COMBOBOX", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
              WS_EX_CLIENTEDGE, 102, 88, 360, 260, IDC_TOOLS_DEVICE);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 478, 90, 140,
              22, IDC_TOOLS_ALL);

    /* Close button in the header */
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, TOOLS_W - 16 - 100,
              16, 100, 30, IDC_TOOLS_CLOSE);

    /* Quick actions */
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 32, 126, 120, 30,
              IDC_TOOLS_INFO);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 160, 126, 100, 30,
              IDC_TOOLS_BATTERY);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 268, 126, 100, 30,
              IDC_TOOLS_NETWORK);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 376, 126, 132, 30,
              IDC_TOOLS_NOTIF);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 516, 126, 92, 30,
              IDC_TOOLS_APPS);

    /* Send text row */
    tools_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 32, 176, 166, 20,
              IDC_TOOLS_SEND_LBL);
    tools_ctl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, 204,
              172, 536, 26, IDC_TOOLS_SEND_EDIT);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 748, 170, 100, 30,
              IDC_TOOLS_SEND);

    /* Shell row */
    tools_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 32, 214, 52, 20,
              IDC_TOOLS_CMD_LBL);
    tools_ctl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, 88,
              210, 652, 26, IDC_TOOLS_CMD_EDIT);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 748, 208, 100, 30,
              IDC_TOOLS_RUN);

    /* Output row */
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 700, 236, 72, 26,
              IDC_TOOLS_COPY);
    tools_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 778, 236, 70, 26,
              IDC_TOOLS_CLEAR);
    HWND hout = tools_ctl(L"EDIT", L"",
                          WS_TABSTOP | WS_VSCROLL | ES_MULTILINE
                              | ES_READONLY | ES_AUTOVSCROLL,
                          WS_EX_CLIENTEDGE, 32, 270, 816, 318,
                          IDC_TOOLS_OUT);
    SendMessageW(hout, EM_SETLIMITTEXT, (WPARAM) (4 * 1024 * 1024), 0);
}

static void
tools_layout(HWND hwnd, int cw, int ch) {
    if (cw <= 0 || ch <= 0) {
        return;
    }
    HWND h;
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_CLOSE)) != NULL) {
        MoveWindow(h, cw - 116, 16, 100, 30, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_SEND)) != NULL) {
        MoveWindow(h, cw - 132, 170, 100, 30, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_SEND_EDIT)) != NULL) {
        int ew = cw - 204 - 148;
        if (ew < 120) {
            ew = 120;
        }
        MoveWindow(h, 204, 172, ew, 26, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_RUN)) != NULL) {
        MoveWindow(h, cw - 132, 208, 100, 30, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_CMD_EDIT)) != NULL) {
        int ew = cw - 88 - 148;
        if (ew < 120) {
            ew = 120;
        }
        MoveWindow(h, 88, 210, ew, 26, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_OUT)) != NULL) {
        int oh = ch - 32 - 270;
        if (oh < 40) {
            oh = 40;
        }
        MoveWindow(h, 32, 270, cw - 64, oh, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_COPY)) != NULL) {
        MoveWindow(h, cw - 180, 236, 72, 26, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_TOOLS_CLEAR)) != NULL) {
        MoveWindow(h, cw - 102, 236, 70, 26, TRUE);
    }
}

static void
tools_paint(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int cw = rc.right;
    int ch = rc.bottom;
    HBRUSH bg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);

    SelectObject(hdc, g_fontTitle);
    SetTextColor(hdc, COL_TEXT);
    RECT r = { 24, 10, cw - 140, 50 };
    DrawTextW(hdc, tr(S_TOOLS_TITLE), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    r = (RECT) { 26, 48, cw - 140, 70 };
    DrawTextW(hdc, tr(S_TOOLS_SUB), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX
                  | DT_END_ELLIPSIS);

    draw_card(hdc, 16, 76, cw - 16, ch - 16);

    SelectObject(hdc, g_fontSmallBold);
    SetTextColor(hdc, COL_MUTED);
    r = (RECT) { 32, 236, 200, 262 };
    DrawTextW(hdc, tr(S_TOOLS_OUT), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

/* ------------------------------------------------------------------------- */
/* Window procedure                                                          */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK
tools_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_toolsWnd = hwnd;
        tools_create_controls(hwnd);
        tools_apply_language();
        tools_refresh_devices();
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        tools_paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mi = (MINMAXINFO *) lParam;
        RECT rc = { 0, 0, 700, 480 };
        DWORD st = (DWORD) GetWindowLongPtrW(hwnd, GWL_STYLE);
        DWORD ex = (DWORD) GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        AdjustWindowRectEx(&rc, st, FALSE, ex);
        mi->ptMinTrackSize.x = rc.right - rc.left;
        mi->ptMinTrackSize.y = rc.bottom - rc.top;
        return 0;
    }

    case WM_SIZE: {
        int cw = LOWORD(lParam);
        int ch = HIWORD(lParam);
        if (wParam != SIZE_MINIMIZED && cw > 0 && ch > 0) {
            tools_layout(hwnd, cw, ch);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC) wParam;
        SetBkMode(hdc, OPAQUE);
        SetTextColor(hdc, COL_TEXT);
        SetBkColor(hdc, COL_CARD);
        return (LRESULT) g_brushWhite;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *) lParam;
        draw_owner_button(dis);
        return TRUE;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        switch (id) {
        case IDC_TOOLS_INFO:
            do_quick(1);
            break;
        case IDC_TOOLS_BATTERY:
            do_quick(2);
            break;
        case IDC_TOOLS_NETWORK:
            do_quick(3);
            break;
        case IDC_TOOLS_NOTIF:
            do_quick(4);
            break;
        case IDC_TOOLS_APPS:
            do_quick(5);
            break;
        case IDC_TOOLS_SEND:
            do_send_text();
            break;
        case IDC_TOOLS_RUN:
            do_custom_shell();
            break;
        case IDC_TOOLS_COPY:
            copy_output();
            break;
        case IDC_TOOLS_CLEAR:
            SetDlgItemTextW(hwnd, IDC_TOOLS_OUT, L"");
            break;
        case IDC_TOOLS_ALL: {
            HWND all = GetDlgItem(hwnd, IDC_TOOLS_ALL);
            HWND combo = GetDlgItem(hwnd, IDC_TOOLS_DEVICE);
            bool on = all
                      && SendMessageW(all, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (combo) {
                EnableWindow(combo, !on);
            }
            break;
        }
        case IDC_TOOLS_CLOSE:
        case IDOK:
            DestroyWindow(hwnd);
            break;
        case IDCANCEL:
            DestroyWindow(hwnd);
            break;
        default:
            break;
        }
        return 0;
    }

    case WM_APP_TOOLS_OUT: {
        wchar_t *text = (wchar_t *) lParam;
        if (text) {
            tools_append(text);
            free(text);
        }
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_toolsWnd == hwnd) {
            g_toolsWnd = NULL;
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

void
tools_refresh_devices(void) {
    if (!g_toolsWnd || !IsWindow(g_toolsWnd)) {
        return;
    }
    HWND cb = GetDlgItem(g_toolsWnd, IDC_TOOLS_DEVICE);
    if (!cb) {
        return;
    }
    int prev = (int) SendMessageW(cb, CB_GETCURSEL, 0, 0);
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_deviceCount; ++i) {
        wchar_t item[384];
        _snwprintf(item, 383, L"%s  [%s]", g_devices[i].serial,
                   g_devices[i].model);
        item[383] = L'\0';
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM) item);
    }
    if (g_deviceCount == 0) {
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM) L"- no device -");
        SendMessageW(cb, CB_SETCURSEL, (WPARAM) -1, 0);
    } else {
        if (prev < 0 || prev >= g_deviceCount) {
            prev = 0;
        }
        SendMessageW(cb, CB_SETCURSEL, (WPARAM) prev, 0);
    }
    InvalidateRect(cb, NULL, TRUE);
}

void
tools_reapply_language(void) {
    if (g_toolsWnd && IsWindow(g_toolsWnd)) {
        tools_apply_language();
    }
}

void
open_tools_window(HWND owner) {
    if (g_toolsWnd && IsWindow(g_toolsWnd)) {
        if (IsIconic(g_toolsWnd)) {
            ShowWindow(g_toolsWnd, SW_RESTORE);
        }
        ShowWindow(g_toolsWnd, SW_SHOW);
        SetForegroundWindow(g_toolsWnd);
        return;
    }

    if (!g_toolsClassReg) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = tools_proc;
        wc.hInstance = g_hinst;
        wc.hIcon = LoadIconW(g_hinst, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = g_brushBg;
        wc.lpszClassName = TOOLS_CLASS;
        RegisterClassExW(&wc);
        g_toolsClassReg = true;
    }

    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int workW = work.right - work.left;
    int workH = work.bottom - work.top;
    int wantW = TOOLS_W;
    int wantH = TOOLS_H;
    if (workW > 0 && wantW > workW - 16) {
        wantW = workW - 16;
    }
    if (workH > 0 && wantH > workH - 56) {
        wantH = workH - 56;
    }
    RECT rc = { 0, 0, wantW, wantH };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX
                  | WS_MAXIMIZEBOX | WS_THICKFRAME | WS_CLIPCHILDREN;
    AdjustWindowRect(&rc, style, FALSE);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = CW_USEDEFAULT, y = CW_USEDEFAULT;
    if (owner) {
        RECT orc;
        if (GetWindowRect(owner, &orc)) {
            x = orc.left + ((orc.right - orc.left) - w) / 2;
            y = orc.top + ((orc.bottom - orc.top) - h) / 2;
        }
    }
    if (workW > 0) {
        if (x < work.left) x = work.left;
        if (x + w > work.right) x = work.right - w;
    }
    if (workH > 0) {
        if (y < work.top) y = work.top;
        if (y + h > work.bottom) y = work.bottom - h;
    }

    HWND hwnd = CreateWindowExW(0, TOOLS_CLASS, tr(S_TOOLS_TITLE), style, x, y,
                                w, h, owner, NULL, g_hinst, NULL);
    if (!hwnd) {
        return;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}
