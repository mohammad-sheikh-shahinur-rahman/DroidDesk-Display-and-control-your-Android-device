/* Wireless pairing wizard: QR code (adb pair --qr) and pairing code modes. */
#include "dd_app.h"

int g_wizTab = 0; /* 0 = QR, 1 = pairing code */

static HWND g_pairWnd = NULL;
static HWND g_pairOwner = NULL;
static struct qr_matrix *g_qrMat = NULL;
static wchar_t g_wizStatus[600] = L"";
static int g_wizStatusKind = 0; /* 0 info, 1 ok, 2 error */
static bool g_qrDone = false;

#define MAX_FOUND 16
static wchar_t g_foundAddrs[MAX_FOUND][80];
static int g_foundCount = 0;

struct pair_done {
    bool ok;
    wchar_t *text;
};

struct job_param {
    HWND notify;
    wchar_t cmd[1280];
};

static void
wiz_set_status(int kind, const wchar_t *fmt, ...) {
    g_wizStatusKind = kind;
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(g_wizStatus, 599, fmt, ap);
    g_wizStatus[599] = L'\0';
    va_end(ap);
    if (g_pairWnd) {
        RECT r = { 20, 506, WIZ_W - 20, 548 };
        InvalidateRect(g_pairWnd, &r, FALSE);
    }
}

/* ------------------------------------------------------------------------- */
/* QR pairing                                                                */
/* ------------------------------------------------------------------------- */

static void
qr_reset(void) {
    qr_stop();
    if (g_qrMat) {
        free(g_qrMat);
        g_qrMat = NULL;
    }
    g_qrDone = false;
}

static void
qr_restart(void) {
    qr_reset();
    wiz_set_status(0, L"%s", tr(S_QR_STARTING));
    InvalidateRect(g_pairWnd, NULL, FALSE);
    qr_start(g_pairWnd);
}

/* ------------------------------------------------------------------------- */
/* Pairing code mode                                                         */
/* ------------------------------------------------------------------------- */

static void
handle_discovered(wchar_t *out) {
    HWND combo = GetDlgItem(g_pairWnd, IDC_WIZ_DISCOVER);
    if (!combo) {
        free(out);
        return;
    }
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    g_foundCount = 0;

    if (out) {
        wchar_t copy[4096];
        _snwprintf(copy, 4095, L"%s", out);
        copy[4095] = L'\0';
        free(out);
        wchar_t *save = NULL;
        for (wchar_t *line = dd_strtok(copy, L"\r\n", &save); line;
             line = dd_strtok(NULL, L"\r\n", &save)) {
            trim_w(line);
            if (!line[0] || wcsstr(line, L"List of discovered")) {
                continue;
            }
            wchar_t *ctx = NULL;
            wchar_t *name = dd_strtok(line, L"\t ", &ctx);
            wchar_t *type = dd_strtok(NULL, L"\t ", &ctx);
            wchar_t *addr = dd_strtok(NULL, L"\t ", &ctx);
            if (!name || !type || !addr || !wcsstr(type, L"pairing")) {
                continue;
            }
            if (g_foundCount >= MAX_FOUND) {
                break;
            }
            _snwprintf(g_foundAddrs[g_foundCount], 79, L"%s", addr);
            g_foundAddrs[g_foundCount][79] = L'\0';
            wchar_t label[180];
            _snwprintf(label, 179, L"%s  —  %s", addr, name);
            label[179] = L'\0';
            SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM) label);
            g_foundCount++;
        }
    }

    if (g_foundCount > 0) {
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
        SetDlgItemTextW(g_pairWnd, IDC_WIZ_ADDR, g_foundAddrs[0]);
    } else {
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM) tr(S_NO_DISCOVERED));
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
    }
}

static DWORD WINAPI
discover_thread(LPVOID p) {
    struct job_param *j = p;
    wchar_t *out = run_capture(j->cmd, NULL);
    if (!PostMessageW(j->notify, WM_APP_DISCOVER, 0, (LPARAM) out)) {
        free(out);
    }
    free(j);
    return 0;
}

static void
wiz_discover(void) {
    if (!g_pairWnd) {
        return;
    }
    HWND combo = GetDlgItem(g_pairWnd, IDC_WIZ_DISCOVER);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM) tr(S_DISCOVERED));
    SendMessageW(combo, CB_SETCURSEL, 0, 0);
    g_foundCount = 0;

    struct job_param *j = calloc(1, sizeof(*j));
    if (!j) {
        return;
    }
    j->notify = g_pairWnd;
    _snwprintf(j->cmd, 1279, L"\"%s\" mdns services", g_adbExe);
    j->cmd[1279] = L'\0';
    HANDLE th = CreateThread(NULL, 0, discover_thread, j, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(j);
    }
}

static DWORD WINAPI
pair_thread(LPVOID p) {
    struct job_param *j = p;
    DWORD ec = 1;
    wchar_t *out = run_capture(j->cmd, &ec);
    struct pair_done *d = calloc(1, sizeof(*d));
    if (d) {
        d->text = out;
        d->ok = (ec == 0 && out && wcsstr(out, L"Successfully paired"));
        if (!PostMessageW(j->notify, WM_APP_PAIR_DONE, 0, (LPARAM) d)) {
            free(d->text);
            free(d);
        }
    } else {
        free(out);
    }
    free(j);
    return 0;
}

static void
wiz_do_pair(void) {
    wchar_t addr[256] = L"";
    wchar_t code[64] = L"";
    GetDlgItemTextW(g_pairWnd, IDC_WIZ_ADDR, addr, 256);
    GetDlgItemTextW(g_pairWnd, IDC_WIZ_CODE, code, 64);
    trim_w(addr);
    trim_w(code);
    if (!addr[0] || !wcschr(addr, L':') || wcslen(code) < 6) {
        wiz_set_status(2, L"%s", tr(S_CODE_INVALID));
        InvalidateRect(g_pairWnd, NULL, FALSE);
        return;
    }

    struct job_param *j = calloc(1, sizeof(*j));
    if (!j) {
        return;
    }
    j->notify = g_pairWnd;
    _snwprintf(j->cmd, 1279, L"\"%s\" pair \"%s\" \"%s\"", g_adbExe, addr,
               code);
    j->cmd[1279] = L'\0';

    EnableWindow(GetDlgItem(g_pairWnd, IDC_WIZ_PAIR), FALSE);
    wiz_set_status(0, L"%s", tr(S_PAIRING));
    log_line(L"> adb pair %s <code>", addr);
    InvalidateRect(g_pairWnd, NULL, FALSE);

    HANDLE th = CreateThread(NULL, 0, pair_thread, j, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(j);
        EnableWindow(GetDlgItem(g_pairWnd, IDC_WIZ_PAIR), TRUE);
        wiz_set_status(2, L"%s", tr(S_PAIR_FAIL));
    }
}

/* ------------------------------------------------------------------------- */
/* Layout / language                                                         */
/* ------------------------------------------------------------------------- */

static void
wiz_show(HWND h, bool show) {
    ShowWindow(h, show ? SW_SHOW : SW_HIDE);
}

static void
wiz_apply_language(void) {
    SetWindowTextW(g_pairWnd, tr(S_PAIR_TITLE));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_TAB_QR, tr(S_TAB_QR));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_TAB_CODE, tr(S_TAB_CODE));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_QR_INSTR, tr(S_QR_INSTR));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_QR_RESTART, tr(S_QR_RESTART));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_CODE_INSTR, tr(S_CODE_INSTR));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_DISCOVERED, tr(S_DISCOVERED));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_DISCOVER_REFRESH, tr(S_DISCOVER_REFRESH));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_ADDR, tr(S_CODE_ADDR));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_CODE, tr(S_CODE_DIGITS));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_PAIR, tr(S_CODE_PAIR));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_LBL_HINT, tr(S_CODE_HINT));
    SetDlgItemTextW(g_pairWnd, IDC_WIZ_CLOSE, tr(S_CLOSE));

    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_QR_INSTR), g_fontSmall);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_CODE_INSTR), g_fontSmall);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_HINT), g_fontSmall);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_DISCOVERED), g_fontSmallBold);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_ADDR), g_fontSmallBold);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_CODE), g_fontSmallBold);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_ADDR), g_fontBody);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_CODE), g_fontBody);
    set_font(GetDlgItem(g_pairWnd, IDC_WIZ_DISCOVER), g_fontBody);

    bool qr = (g_wizTab == 0);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_QR_INSTR), qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_QR_RESTART), qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_CODE_INSTR), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_DISCOVERED), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_DISCOVER), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_DISCOVER_REFRESH), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_ADDR), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_ADDR), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_CODE), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_CODE), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_PAIR), !qr);
    wiz_show(GetDlgItem(g_pairWnd, IDC_WIZ_LBL_HINT), !qr);

    InvalidateRect(g_pairWnd, NULL, FALSE);
}

static HWND
wiz_make(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD exstyle,
         int x, int y, int w, int h, int id) {
    return CreateWindowExW(exstyle, cls, text, WS_CHILD | style, x, y, w, h,
                           g_pairWnd, (HMENU) (INT_PTR) id, g_hinst, NULL);
}

/* ------------------------------------------------------------------------- */
/* Painting                                                                  */
/* ------------------------------------------------------------------------- */

static void
paint_status(HDC hdc, int x, int y) {
    if (!g_wizStatus[0]) {
        return;
    }
    COLORREF dot = g_wizStatusKind == 1 ? COL_SUCCESS
                 : g_wizStatusKind == 2 ? COL_DANGER : COL_ACCENT;
    HBRUSH b = CreateSolidBrush(dot);
    HPEN p = CreatePen(PS_SOLID, 1, dot);
    HGDIOBJ ob = SelectObject(hdc, b);
    HGDIOBJ op = SelectObject(hdc, p);
    Ellipse(hdc, x, y + 5, x + 10, y + 15);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(b);
    DeleteObject(p);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, g_wizStatusKind == 2 ? COL_DANGER : COL_TEXT);
    SelectObject(hdc, g_fontSmall);
    RECT r = { x + 18, y, WIZ_W - 24, y + 22 };
    DrawTextW(hdc, g_wizStatus, -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

static void
paint_wiz(HDC hdc, int width, int height) {
    RECT full = { 0, 0, width, height };
    HBRUSH bg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &full, bg);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_fontHeading);
    SetTextColor(hdc, COL_TEXT);
    RECT trect = { 24, 16, width - 24, 44 };
    DrawTextW(hdc, tr(S_PAIR_TITLE), -1, &trect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    trect = (RECT) { 24, 48, width - 24, 68 };
    DrawTextW(hdc, tr(S_PAIR_SUB), -1, &trect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    HPEN div = CreatePen(PS_SOLID, 1, COL_BORDER);
    HGDIOBJ oldPen = SelectObject(hdc, div);
    MoveToEx(hdc, 24, 118, NULL);
    LineTo(hdc, width - 24, 118);
    SelectObject(hdc, oldPen);
    DeleteObject(div);

    if (g_wizTab == 0) {
        draw_card(hdc, 120, 186, 440, 506);
        if (g_qrMat && g_qrMat->size > 0) {
            int size = g_qrMat->size;
            int area = 296;
            int mod = area / size;
            if (mod < 1) {
                mod = 1;
            }
            int total = mod * size;
            int ox = 120 + (320 - total) / 2;
            int oy = 186 + (320 - total) / 2;
            HBRUSH black = CreateSolidBrush(RGB(15, 23, 42));
            for (int r = 0; r < size; ++r) {
                for (int c = 0; c < size; ++c) {
                    if (g_qrMat->dark[r * size + c]) {
                        RECT rr = { ox + c * mod, oy + r * mod,
                                    ox + (c + 1) * mod, oy + (r + 1) * mod };
                        FillRect(hdc, &rr, black);
                    }
                }
            }
            DeleteObject(black);
        } else {
            SelectObject(hdc, g_fontBody);
            SetTextColor(hdc, COL_MUTED);
            RECT r = { 140, 286, 420, 406 };
            DrawTextW(hdc, tr(S_QR_STARTING), -1, &r,
                      DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
        }
        paint_status(hdc, 24, 518);
    } else {
        paint_status(hdc, 24, 412);
    }
    (void) height;
}

/* ------------------------------------------------------------------------- */
/* Window procedure                                                          */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK
wiz_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_pairWnd = hwnd;

        wiz_make(L"BUTTON", L"", WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                 24, 78, 120, 32, IDC_WIZ_TAB_QR);
        wiz_make(L"BUTTON", L"", WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                 152, 78, 140, 32, IDC_WIZ_TAB_CODE);

        /* QR mode */
        wiz_make(L"STATIC", L"", WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0, 24, 126, 512, 52,
                 IDC_WIZ_LBL_QR_INSTR);
        wiz_make(L"BUTTON", L"", WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                 24, 552, 130, 32, IDC_WIZ_QR_RESTART);

        /* Pairing code mode (hidden initially) */
        wiz_make(L"STATIC", L"", SS_LEFT, 0, 24, 126, 512, 44,
                 IDC_WIZ_LBL_CODE_INSTR);
        wiz_make(L"STATIC", L"", SS_LEFT, 0, 24, 180, 200, 18,
                 IDC_WIZ_LBL_DISCOVERED);
        HWND combo = wiz_make(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
                              0, 24, 200, 416, 220, IDC_WIZ_DISCOVER);
        wiz_make(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 448, 198, 88,
                 30, IDC_WIZ_DISCOVER_REFRESH);
        wiz_make(L"STATIC", L"", SS_LEFT, 0, 24, 244, 200, 18,
                 IDC_WIZ_LBL_ADDR);
        wiz_make(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                 24, 264, 512, 26, IDC_WIZ_ADDR);
        wiz_make(L"STATIC", L"", SS_LEFT, 0, 24, 304, 200, 18,
                 IDC_WIZ_LBL_CODE);
        HWND code = wiz_make(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                             WS_EX_CLIENTEDGE, 24, 324, 200, 26,
                             IDC_WIZ_CODE);
        SendMessageW(code, EM_LIMITTEXT, 16, 0);
        wiz_make(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 24, 364, 130,
                 34, IDC_WIZ_PAIR);
        wiz_make(L"STATIC", L"", SS_LEFT, 0, 24, 442, 512, 60,
                 IDC_WIZ_LBL_HINT);
        (void) combo;

        wiz_make(L"BUTTON", L"", WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                 446, 552, 90, 32, IDC_WIZ_CLOSE);

        wiz_apply_language();
        qr_restart();
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        paint_wiz(mem, rc.right, rc.bottom);
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC) wParam;
        SetBkMode(hdc, TRANSPARENT);
        int id = GetDlgCtrlID((HWND) lParam);
        if (id == IDC_WIZ_LBL_QR_INSTR || id == IDC_WIZ_LBL_CODE_INSTR) {
            SetTextColor(hdc, COL_TEXT);
        } else {
            SetTextColor(hdc, COL_MUTED);
        }
        return (LRESULT) g_brushBg;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC) wParam;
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
        int code = HIWORD(wParam);
        if (id == IDC_WIZ_TAB_QR && g_wizTab != 0) {
            g_wizTab = 0;
            g_wizStatus[0] = L'\0';
            wiz_apply_language();
            InvalidateRect(hwnd, NULL, TRUE);
            qr_restart();
        } else if (id == IDC_WIZ_TAB_CODE && g_wizTab != 1) {
            g_wizTab = 1;
            qr_reset();
            g_wizStatus[0] = L'\0';
            wiz_apply_language();
            InvalidateRect(hwnd, NULL, TRUE);
            wiz_discover();
        } else if (id == IDC_WIZ_QR_RESTART) {
            qr_restart();
        } else if (id == IDC_WIZ_DISCOVER_REFRESH) {
            wiz_discover();
        } else if (id == IDC_WIZ_DISCOVER && code == CBN_SELCHANGE) {
            int sel = (int) SendMessageW((HWND) lParam, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_foundCount) {
                SetDlgItemTextW(hwnd, IDC_WIZ_ADDR, g_foundAddrs[sel]);
                SetFocus(GetDlgItem(hwnd, IDC_WIZ_CODE));
            }
        } else if (id == IDC_WIZ_PAIR) {
            wiz_do_pair();
        } else if (id == IDC_WIZ_CLOSE) {
            DestroyWindow(hwnd);
        } else if (id == IDC_WIZ_CODE && code == EN_CHANGE) {
            /* nothing */
        }
        return 0;
    }

    case WM_APP_QR: {
        if (wParam == 0) {
            wchar_t *text = (wchar_t *) lParam;
            if (text) {
                if (wcsstr(text, L"Successfully paired")) {
                    g_qrDone = true;
                    wiz_set_status(1, L"%s", tr(S_QR_SUCCESS));
                    log_line(L"QR pairing: %s", text);
                    start_refresh();
                    InvalidateRect(hwnd, NULL, FALSE);
                } else if (wcsstr(text, L"Waiting for device")) {
                    if (!g_qrDone) {
                        wiz_set_status(0, L"%s", tr(S_QR_WAITING));
                    }
                } else if (wcsstr(text, L"Failed") || wcsstr(text, L"failed")
                           || wcsstr(text, L"error")
                           || wcsstr(text, L"Error")) {
                    if (!g_qrDone) {
                        wiz_set_status(2, L"%s", text);
                    }
                }
                free(text);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == 1) {
            struct qr_matrix *m = (struct qr_matrix *) lParam;
            if (g_qrMat) {
                free(g_qrMat);
            }
            g_qrMat = m;
            if (!g_qrDone && g_wizTab == 0) {
                wiz_set_status(0, L"%s", tr(S_QR_WAITING));
            }
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == 2) {
            LONG ec = (LONG) lParam;
            qr_stop();
            if (!g_qrDone) {
                if (ec == 0) {
                    g_qrDone = true;
                    wiz_set_status(1, L"%s", tr(S_QR_SUCCESS));
                    start_refresh();
                } else {
                    wiz_set_status(2, L"%s", tr(S_QR_FAILED));
                }
            }
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == 3) {
            wiz_set_status(2, L"%s", tr(S_QR_ERR_START));
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_APP_DISCOVER:
        handle_discovered((wchar_t *) lParam);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_APP_PAIR_DONE: {
        struct pair_done *d = (struct pair_done *) lParam;
        if (d) {
            if (d->text) {
                trim_w(d->text);
                if (d->text[0]) {
                    log_line(L"%s", d->text);
                }
            }
            EnableWindow(GetDlgItem(hwnd, IDC_WIZ_PAIR), TRUE);
            if (d->ok) {
                wiz_set_status(1, L"%s", tr(S_PAIR_OK));
                start_refresh();
            } else {
                wiz_set_status(2, L"%s", tr(S_PAIR_FAIL));
            }
            free(d->text);
            free(d);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        qr_stop();
        if (g_qrMat) {
            free(g_qrMat);
            g_qrMat = NULL;
        }
        g_pairWnd = NULL;
        if (g_pairOwner) {
            EnableWindow(g_pairOwner, TRUE);
            SetForegroundWindow(g_pairOwner);
            g_pairOwner = NULL;
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void
open_pair_wizard(HWND owner) {
    if (g_pairWnd && IsWindow(g_pairWnd)) {
        ShowWindow(g_pairWnd, SW_SHOW);
        SetForegroundWindow(g_pairWnd);
        return;
    }

    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = wiz_proc;
        wc.hInstance = g_hinst;
        wc.hIcon = LoadIconW(g_hinst, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = g_brushBg;
        wc.lpszClassName = WIZ_CLASS;
        if (!RegisterClassExW(&wc)) {
            return;
        }
        registered = true;
    }

    g_wizTab = 0;
    g_wizStatus[0] = L'\0';
    g_pairOwner = owner;

    RECT orc;
    GetWindowRect(owner, &orc);
    RECT rc = { 0, 0, WIZ_W, WIZ_H };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    AdjustWindowRect(&rc, style, FALSE);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = orc.left + ((orc.right - orc.left) - w) / 2;
    int y = orc.top + ((orc.bottom - orc.top) - h) / 2;

    HWND wnd = CreateWindowExW(0, WIZ_CLASS, tr(S_PAIR_TITLE),
                               style | WS_VISIBLE, x, y, w, h, owner, NULL,
                               g_hinst, NULL);
    if (!wnd) {
        g_pairOwner = NULL;
        return;
    }
    EnableWindow(owner, FALSE);
    ShowWindow(wnd, SW_SHOW);
    UpdateWindow(wnd);
    SetForegroundWindow(wnd);
    SetFocus(GetDlgItem(wnd, IDC_WIZ_TAB_QR));
}
