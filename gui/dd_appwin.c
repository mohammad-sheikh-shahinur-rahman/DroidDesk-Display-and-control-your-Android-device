/* DroidDesk Launcher - App Window Mode picker.
 * Lists installed apps for the selected device and opens the chosen app on a
 * virtual display in its own PC window via droiddesk.exe --new-display
 * --start-app=<package>. */
#include "dd_app.h"

#define APPWIN_W 720
#define APPWIN_H 560

static HWND g_appwinWnd = NULL;
static bool g_apwClassReg = false;
static wchar_t *g_raw = NULL;
static wchar_t g_serial[160];
static bool g_loading = false;
static volatile LONG g_genCounter = 0;
static int g_activeGen = 0;

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

static HWND
apw_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD ex, int x,
        int y, int w, int h, int id) {
    return CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y,
                           w, h, g_appwinWnd, (HMENU) (INT_PTR) id, g_hinst,
                           NULL);
}

static void
friendly_name(const wchar_t *pkg, wchar_t *out, size_t n) {
    const wchar_t *dot = wcsrchr(pkg, L'.');
    const wchar_t *s = (dot && dot[1]) ? dot + 1 : pkg;
    size_t i = 0;
    for (; s[i] && i + 1 < n; ++i) {
        wchar_t c = s[i];
        if (c == L'_' || c == L'-') {
            c = L' ';
        }
        if (i == 0 && c >= L'a' && c <= L'z') {
            c = (wchar_t) (c - L'a' + L'A');
        }
        out[i] = c;
    }
    out[i] = L'\0';
}

static int
apw_list_count(void) {
    HWND hlist = g_appwinWnd
                     ? GetDlgItem(g_appwinWnd, IDC_APPWIN_LIST)
                     : NULL;
    return hlist ? ListView_GetItemCount(hlist) : 0;
}

static void
apw_update_status(int count) {
    if (!g_appwinWnd) {
        return;
    }
    wchar_t buf[200];
    if (g_loading) {
        _snwprintf(buf, 199, L"%s", tr(S_APPWIN_LOADING));
    } else if (!g_raw || !g_raw[0]) {
        _snwprintf(buf, 199, L"%s", tr(S_APPWIN_NONE));
    } else {
        _snwprintf(buf, 199, tr(S_APPWIN_COUNT), count);
    }
    buf[199] = L'\0';
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_STATUS, buf);
}

static void
apw_populate(void) {
    if (!g_appwinWnd) {
        return;
    }
    HWND hlist = GetDlgItem(g_appwinWnd, IDC_APPWIN_LIST);
    if (!hlist) {
        return;
    }
    wchar_t filter[128] = L"";
    GetDlgItemTextW(g_appwinWnd, IDC_APPWIN_FILTER, filter, 128);
    trim_w(filter);

    SendMessageW(hlist, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(hlist);
    int count = 0;
    if (g_raw) {
        wchar_t *copy = _wcsdup(g_raw);
        if (copy) {
            wchar_t *save = NULL;
            for (wchar_t *line = dd_strtok(copy, L"\r\n", &save); line;
                 line = dd_strtok(NULL, L"\r\n", &save)) {
                trim_w(line);
                wchar_t *pkg = line;
                if (wcsncmp(pkg, L"package:", 8) == 0) {
                    pkg += 8;
                }
                if (!pkg[0]) {
                    continue;
                }
                wchar_t friendly[128];
                friendly_name(pkg, friendly, 128);
                if (filter[0] && !StrStrIW(pkg, filter)
                        && !StrStrIW(friendly, filter)) {
                    continue;
                }
                LVITEMW it;
                ZeroMemory(&it, sizeof(it));
                it.mask = LVIF_TEXT;
                it.iItem = count;
                it.pszText = friendly;
                SendMessageW(hlist, LVM_INSERTITEMW, 0, (LPARAM) &it);
                it.iSubItem = 1;
                it.pszText = pkg;
                SendMessageW(hlist, LVM_SETITEMTEXTW, (WPARAM) count,
                             (LPARAM) &it);
                count++;
                if (count >= 3000) {
                    break;
                }
            }
            free(copy);
        }
    }
    SendMessageW(hlist, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hlist, NULL, TRUE);

    if (count > 0) {
        LVITEMW it;
        ZeroMemory(&it, sizeof(it));
        it.mask = LVIF_STATE;
        it.state = LVIS_SELECTED | LVIS_FOCUSED;
        it.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
        SendMessageW(hlist, LVM_SETITEMSTATE, 0, (LPARAM) &it);
    }
    apw_update_status(count);
}

/* ------------------------------------------------------------------------- */
/* Async app listing                                                         */
/* ------------------------------------------------------------------------- */

struct apps_job {
    HWND notify;
    wchar_t serial[160];
    bool system;
    int gen;
};

static DWORD WINAPI
apps_thread(LPVOID lp) {
    struct apps_job *p = lp;
    wchar_t cmd[1024];
    _snwprintf(cmd, 1023,
               L"\"%s\" -s \"%s\" shell \"pm list packages%s\"", g_adbExe,
               p->serial, p->system ? L"" : L" -3");
    cmd[1023] = L'\0';
    wchar_t *out = run_capture(cmd, NULL);
    if (!out) {
        out = _wcsdup(L"");
    }
    if (out
            && !PostMessageW(p->notify, WM_APP_APPS, (WPARAM) p->gen,
                             (LPARAM) out)) {
        free(out);
    }
    free(p);
    return 0;
}

static void
apw_start_load(void) {
    if (!g_appwinWnd) {
        return;
    }
    g_loading = true;
    int gen = (int) InterlockedIncrement(&g_genCounter);
    g_activeGen = gen;
    apw_update_status(apw_list_count());

    struct apps_job *p = calloc(1, sizeof(*p));
    if (!p) {
        g_loading = false;
        return;
    }
    p->notify = g_appwinWnd;
    p->gen = gen;
    HWND sys = GetDlgItem(g_appwinWnd, IDC_APPWIN_SYSTEM);
    p->system = sys && SendMessageW(sys, BM_GETCHECK, 0, 0) == BST_CHECKED;
    _snwprintf(p->serial, 159, L"%s", g_serial);
    p->serial[159] = L'\0';

    HANDLE th = CreateThread(NULL, 0, apps_thread, p, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(p);
        g_loading = false;
        apw_update_status(apw_list_count());
    }
}

/* ------------------------------------------------------------------------- */
/* Launch                                                                    */
/* ------------------------------------------------------------------------- */

static void
apw_launch_selected(void) {
    if (!g_appwinWnd) {
        return;
    }
    HWND hlist = GetDlgItem(g_appwinWnd, IDC_APPWIN_LIST);
    if (!hlist) {
        return;
    }
    int sel = (int) SendMessageW(hlist, LVM_GETNEXTITEM, (WPARAM) -1,
                                 LVNI_SELECTED);
    if (sel < 0) {
        SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_STATUS, tr(S_APPWIN_NO_PKG));
        MessageBeep(MB_ICONWARNING);
        return;
    }
    wchar_t pkg[256] = L"";
    LVITEMW it;
    ZeroMemory(&it, sizeof(it));
    it.iSubItem = 1;
    it.pszText = pkg;
    it.cchTextMax = 256;
    SendMessageW(hlist, LVM_GETITEMTEXTW, (WPARAM) sel, (LPARAM) &it);
    trim_w(pkg);
    if (!pkg[0]) {
        return;
    }

    wchar_t msg[320];
    _snwprintf(msg, 319, tr(S_APPWIN_LAUNCHING), pkg);
    msg[319] = L'\0';
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_STATUS, msg);

    /* Use the app's friendly name as the PC window title. */
    wchar_t title[128];
    friendly_name(pkg, title, 128);
    start_app_window(g_serial, pkg, title);
}

/* ------------------------------------------------------------------------- */
/* Controls / language / painting                                            */
/* ------------------------------------------------------------------------- */

static void
apw_apply_language(void) {
    if (!g_appwinWnd) {
        return;
    }
    SetWindowTextW(g_appwinWnd, tr(S_APPWIN_TITLE));
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_SYSTEM, tr(S_APPWIN_SYSTEM));
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_START, tr(S_APPWIN_START));
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_CLOSE, tr(S_CLOSE));
    SetDlgItemTextW(g_appwinWnd, IDC_APPWIN_HINT, tr(S_APPWIN_HINT));

    HWND hfilter = GetDlgItem(g_appwinWnd, IDC_APPWIN_FILTER);
    if (hfilter) {
        SendMessageW(hfilter, EM_SETCUEBANNER, TRUE,
                     (LPARAM) tr(S_APPWIN_FILTER));
    }

    HWND hlist = GetDlgItem(g_appwinWnd, IDC_APPWIN_LIST);
    if (hlist) {
        LVCOLUMNW col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT;
        col.pszText = (LPWSTR) tr(S_APPWIN_COL_APP);
        SendMessageW(hlist, LVM_SETCOLUMNW, 0, (LPARAM) &col);
        col.pszText = (LPWSTR) tr(S_APPWIN_COL_PKG);
        SendMessageW(hlist, LVM_SETCOLUMNW, 1, (LPARAM) &col);
    }

    set_font(hfilter, g_fontBody);
    set_font(GetDlgItem(g_appwinWnd, IDC_APPWIN_SYSTEM), g_fontBody);
    set_font(hlist, g_fontBody);
    set_font(GetDlgItem(g_appwinWnd, IDC_APPWIN_STATUS), g_fontSmall);
    set_font(GetDlgItem(g_appwinWnd, IDC_APPWIN_HINT), g_fontSmall);

    InvalidateRect(g_appwinWnd, NULL, TRUE);
}

static void
apw_create_controls(void) {
    apw_ctl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, 32,
            88, 468, 26, IDC_APPWIN_FILTER);
    apw_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 512, 90, 176, 22,
            IDC_APPWIN_SYSTEM);

    HWND hlist = apw_ctl(WC_LISTVIEWW, L"",
                         WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL
                             | LVS_SHOWSELALWAYS,
                         WS_EX_CLIENTEDGE, 32, 126, 656, 306,
                         IDC_APPWIN_LIST);
    SendMessageW(hlist, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(hlist, COL_CARD);
    ListView_SetTextBkColor(hlist, COL_CARD);
    ListView_SetTextColor(hlist, COL_TEXT);
    for (int i = 0; i < 2; ++i) {
        LVCOLUMNW col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = (LPWSTR) L"";
        col.cx = i == 0 ? 250 : 382;
        col.iSubItem = i;
        SendMessageW(hlist, LVM_INSERTCOLUMNW, i, (LPARAM) &col);
    }

    apw_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 0, 32, 438,
            656, 20, IDC_APPWIN_STATUS);
    apw_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 32, 458, 404, 60,
            IDC_APPWIN_HINT);
    apw_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 448, 490, 100, 32,
            IDC_APPWIN_CLOSE);
    apw_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 560, 488, 120, 34,
            IDC_APPWIN_START);
}

static void
apw_layout(HWND hwnd, int cw, int ch) {
    if (cw <= 0 || ch <= 0) {
        return;
    }
    HWND h;
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_FILTER)) != NULL) {
        MoveWindow(h, 32, 88, cw - 252, 26, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_SYSTEM)) != NULL) {
        MoveWindow(h, cw - 208, 90, 176, 22, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_LIST)) != NULL) {
        int lh = ch - 254;
        if (lh < 60) {
            lh = 60;
        }
        int lw = cw - 64;
        MoveWindow(h, 32, 126, lw, lh, TRUE);
        if (lw > 80) {
            int inner = lw - 6;
            int c0 = inner * 250 / 632;
            int c1 = inner - c0;
            ListView_SetColumnWidth(h, 0, c0 > 100 ? c0 : 100);
            ListView_SetColumnWidth(h, 1, c1 > 120 ? c1 : 120);
        }
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_STATUS)) != NULL) {
        MoveWindow(h, 32, ch - 122, cw - 64, 20, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_HINT)) != NULL) {
        MoveWindow(h, 32, ch - 102, cw - 320, 60, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_CLOSE)) != NULL) {
        MoveWindow(h, cw - 272, ch - 70, 100, 32, TRUE);
    }
    if ((h = GetDlgItem(hwnd, IDC_APPWIN_START)) != NULL) {
        MoveWindow(h, cw - 160, ch - 72, 120, 34, TRUE);
    }
}

static void
apw_paint(HWND hwnd, HDC hdc) {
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
    RECT r = { 24, 10, cw - 220, 48 };
    DrawTextW(hdc, tr(S_APPWIN_TITLE), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX
                  | DT_END_ELLIPSIS);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    if (g_serial[0]) {
        RECT sr = { cw - 286, 24, cw - 24, 46 };
        DrawTextW(hdc, g_serial, -1, &sr,
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX
                      | DT_END_ELLIPSIS);
    }
    r = (RECT) { 26, 46, cw - 24, 68 };
    DrawTextW(hdc, tr(S_APPWIN_SUB), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX
                  | DT_END_ELLIPSIS);

    draw_card(hdc, 16, 76, cw - 16, ch - 16);
}

/* ------------------------------------------------------------------------- */
/* Window procedure                                                          */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK
apw_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW *cs = (CREATESTRUCTW *) lParam;
        g_appwinWnd = hwnd;
        g_raw = NULL;
        g_loading = false;
        g_activeGen = 0;
        const wchar_t *ser = (const wchar_t *) cs->lpCreateParams;
        if (ser) {
            _snwprintf(g_serial, 159, L"%s", ser);
            g_serial[159] = L'\0';
        } else {
            g_serial[0] = L'\0';
        }
        apw_create_controls();
        apw_apply_language();
        apw_start_load();
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        apw_paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mi = (MINMAXINFO *) lParam;
        RECT rc = { 0, 0, 560, 430 };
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
        if (wParam != SIZE_MINIMIZED && cw > 0 && ch > 0
                && g_appwinWnd == hwnd) {
            apw_layout(hwnd, cw, ch);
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
        int id = GetDlgCtrlID((HWND) lParam);
        if (id == IDC_APPWIN_STATUS || id == IDC_APPWIN_HINT) {
            SetTextColor(hdc, COL_MUTED);
        } else {
            SetTextColor(hdc, COL_TEXT);
        }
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
        int code = HIWORD(wParam);
        if (id == IDC_APPWIN_FILTER && code == EN_CHANGE) {
            apw_populate();
        } else if (id == IDC_APPWIN_SYSTEM && code == BN_CLICKED) {
            apw_start_load();
        } else if (id == IDC_APPWIN_START) {
            apw_launch_selected();
        } else if (id == IDC_APPWIN_CLOSE || id == IDCANCEL) {
            DestroyWindow(hwnd);
        }
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR *nh = (NMHDR *) lParam;
        if (nh && nh->idFrom == IDC_APPWIN_LIST
                && (nh->code == NM_DBLCLK || nh->code == NM_RETURN)) {
            apw_launch_selected();
            return 0;
        }
        break;
    }

    case WM_APP_APPS: {
        wchar_t *out = (wchar_t *) lParam;
        if ((int) wParam != g_activeGen) {
            free(out);
            return 0;
        }
        g_loading = false;
        free(g_raw);
        g_raw = out ? out : _wcsdup(L"");
        apw_populate();
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        free(g_raw);
        g_raw = NULL;
        if (g_appwinWnd == hwnd) {
            g_appwinWnd = NULL;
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
appwin_reapply_language(void) {
    if (g_appwinWnd && IsWindow(g_appwinWnd)) {
        apw_apply_language();
        apw_update_status(apw_list_count());
    }
}

void
open_app_window(HWND owner, const wchar_t *serial) {
    if (!serial || !serial[0]) {
        return;
    }
    if (g_appwinWnd && IsWindow(g_appwinWnd)) {
        DestroyWindow(g_appwinWnd);
    }

    if (!g_apwClassReg) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = apw_proc;
        wc.hInstance = g_hinst;
        wc.hIcon = LoadIconW(g_hinst, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = g_brushBg;
        wc.lpszClassName = APPWIN_CLASS;
        RegisterClassExW(&wc);
        g_apwClassReg = true;
    }

    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int workW = work.right - work.left;
    int workH = work.bottom - work.top;
    int wantW = APPWIN_W;
    int wantH = APPWIN_H;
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

    HWND hwnd = CreateWindowExW(0, APPWIN_CLASS, tr(S_APPWIN_TITLE), style, x,
                                y, w, h, owner, NULL, g_hinst,
                                (LPVOID) serial);
    if (!hwnd) {
        return;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetFocus(GetDlgItem(hwnd, IDC_APPWIN_FILTER));
}
