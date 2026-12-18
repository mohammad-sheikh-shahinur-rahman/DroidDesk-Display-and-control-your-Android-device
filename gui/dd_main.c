/* DroidDesk Launcher - main window, actions, tray, update result UI. */
#include "dd_app.h"

static HFONT g_promptFont = NULL;
static bool g_trayAdded = false;
static NOTIFYICONDATAW g_nid;
bool g_recordOn = false;

/* Child-control design rectangles, captured once at creation so the whole
 * main layout can scale responsively when the window is resized. */
struct ctl_rect {
    HWND hwnd;
    int x, y, w, h;
};
static struct ctl_rect g_ctlRects[80];
static int g_ctlCount = 0;

/* ------------------------------------------------------------------------- */
/* Controls                                                                  */
/* ------------------------------------------------------------------------- */

static HWND
make_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD exstyle,
         int x, int y, int w, int h, int id) {
    return CreateWindowExW(exstyle, cls, text, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, g_hwnd, (HMENU) (INT_PTR) id, g_hinst,
                           NULL);
}

static void
fill_combo(int id, const wchar_t *const *items, int count, int default_sel) {
    HWND h = GetDlgItem(g_hwnd, id);
    int sel = (int) SendMessageW(h, CB_GETCURSEL, 0, 0);
    SendMessageW(h, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < count; ++i) {
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM) items[i]);
    }
    if (sel < 0 || sel >= count) {
        sel = default_sel;
    }
    SendMessageW(h, CB_SETCURSEL, (WPARAM) sel, 0);
}

static bool
is_checked(int id) {
    HWND h = GetDlgItem(g_hwnd, id);
    return h && SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static void
ensure_record_path(wchar_t *out, size_t n) {
    wchar_t profile[MAX_PATH];
    DWORD got = GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH);
    if (got == 0 || got >= MAX_PATH) {
        wcscpy(profile, L".");
    }
    wchar_t ts[32];
    timestamp_w(ts, 32);
    _snwprintf(out, n - 1, L"%s\\Videos\\DroidDesk\\rec_%s.mp4", profile, ts);
    out[n - 1] = L'\0';
    create_parent_dirs_w(out);
}

static void
sync_record_quick(void) {
    g_recordOn = is_checked(IDC_RECORD);
    SetDlgItemTextW(g_hwnd, IDC_QUICK_REC,
                    tr(g_recordOn ? S_QUICK_REC_ON : S_QUICK_REC_OFF));
    InvalidateRect(GetDlgItem(g_hwnd, IDC_QUICK_REC), NULL, TRUE);
}

static void
invalidate_summary(void) {
    /* The summary is painted in scaled design coordinates; repaint the custom
     * canvas so it always tracks the current window size. */
    if (g_hwnd) {
        InvalidateRect(g_hwnd, NULL, FALSE);
    }
}

static BOOL CALLBACK
capture_child_proc(HWND child, LPARAM lp) {
    (void) lp;
    if (g_ctlCount >= (int) (sizeof(g_ctlRects) / sizeof(g_ctlRects[0]))) {
        return FALSE;
    }
    RECT rc;
    GetWindowRect(child, &rc);
    MapWindowPoints(HWND_DESKTOP, g_hwnd, (POINT *) &rc, 2);
    struct ctl_rect *c = &g_ctlRects[g_ctlCount++];
    c->hwnd = child;
    c->x = rc.left;
    c->y = rc.top;
    c->w = rc.right - rc.left;
    c->h = rc.bottom - rc.top;
    return TRUE;
}

static void
capture_layout(HWND hwnd) {
    g_ctlCount = 0;
    EnumChildWindows(hwnd, capture_child_proc, 0);
}

static void
layout_main(int cw, int ch) {
    if (g_ctlCount == 0 || cw <= 0 || ch <= 0 || !g_hwnd) {
        return;
    }
    double sx = (double) cw / (double) WINDOW_W;
    double sy = (double) ch / (double) WINDOW_H;
    HWND hlist = GetDlgItem(g_hwnd, IDC_LIST);
    int listW = 0;
    SendMessageW(g_hwnd, WM_SETREDRAW, FALSE, 0);
    for (int i = 0; i < g_ctlCount; ++i) {
        struct ctl_rect *c = &g_ctlRects[i];
        if (!IsWindow(c->hwnd)) {
            continue;
        }
        int x = (int) (c->x * sx + 0.5);
        int y = (int) (c->y * sy + 0.5);
        int w = (int) (c->w * sx + 0.5);
        int h = (int) (c->h * sy + 0.5);
        if (w < 8) {
            w = 8;
        }
        if (h < 8) {
            h = 8;
        }
        if (c->hwnd == hlist) {
            listW = w;
        }
        MoveWindow(c->hwnd, x, y, w, h, FALSE);
    }
    SendMessageW(g_hwnd, WM_SETREDRAW, TRUE, 0);
    RedrawWindow(g_hwnd, NULL, NULL,
                 RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN);

    /* Let the device table use the extra horizontal space instead of leaving
     * a growing empty area on the right. */
    if (hlist && listW > 60) {
        int inner = listW - 6;
        int c0 = inner * 190 / 432;
        int c1 = inner * 150 / 432;
        int c2 = inner - c0 - c1;
        ListView_SetColumnWidth(hlist, 0, c0 > 80 ? c0 : 80);
        ListView_SetColumnWidth(hlist, 1, c1 > 70 ? c1 : 70);
        ListView_SetColumnWidth(hlist, 2, c2 > 50 ? c2 : 50);
    }
}

static void
apply_language(void) {
    static const int text_ids[] = {
        IDC_REFRESH, IDC_CONNECT, IDC_CONNECT_ALL, IDC_PAIR, IDC_APPWIN,
        IDC_WIFI_CONNECT, IDC_BROWSE, IDC_SAVE_PROFILE, IDC_DEL_PROFILE,
        IDC_SCREENSHOT, IDC_UPDATE, IDC_EXIT, IDC_LANG, IDC_TOOLS,
        IDC_PRESET_SCREEN, IDC_PRESET_VIRTUAL, IDC_PRESET_CAM_FRONT,
        IDC_PRESET_CAM_BACK, IDC_CONTROL_PANEL
    };
    static const int text_strings[] = {
        S_REFRESH, S_CONNECT, S_CONNECT_ALL, S_PAIR, S_APPWIN,
        S_CONNECT_WIFI, S_BROWSE, S_SAVE, S_DELETE,
        S_SCREENSHOT, S_UPDATE, S_EXIT, S_LANG_BTN, S_TOOLS,
        S_PRESET_SCREEN, S_PRESET_VIRTUAL, S_PRESET_CAM_FRONT,
        S_PRESET_CAM_BACK, S_PANEL_MAIN_BTN
    };
    for (size_t i = 0; i < sizeof(text_ids) / sizeof(text_ids[0]); ++i) {
        SetDlgItemTextW(g_hwnd, text_ids[i], tr(text_strings[i]));
    }

    SetWindowTextW(g_hwnd, tr(S_TITLE));

    SetDlgItemTextW(g_hwnd, IDC_AUDIO, tr(S_AUDIO));
    SetDlgItemTextW(g_hwnd, IDC_STAYAWAKE, tr(S_STAYAWAKE));
    SetDlgItemTextW(g_hwnd, IDC_SCREENOFF, tr(S_SCREENOFF));
    SetDlgItemTextW(g_hwnd, IDC_ONTOP, tr(S_ONTOP));
    SetDlgItemTextW(g_hwnd, IDC_RECORD, tr(S_RECORD));
    SetDlgItemTextW(g_hwnd, IDC_LBL_MODE, tr(S_MODE));
    SetDlgItemTextW(g_hwnd, IDC_LBL_MAXSIZE, tr(S_MAXSIZE));
    SetDlgItemTextW(g_hwnd, IDC_LBL_FPS, tr(S_FPS));
    SetDlgItemTextW(g_hwnd, IDC_LBL_BITRATE, tr(S_BITRATE));
    SetDlgItemTextW(g_hwnd, IDC_LBL_WIFI, tr(S_WIFI_LABEL));
    SetDlgItemTextW(g_hwnd, IDC_LBL_HINT, tr(S_HINT));
    SetDlgItemTextW(g_hwnd, IDC_LBL_PROFILE_HINT, tr(S_PROFILE_HINT));
    SetDlgItemTextW(g_hwnd, IDC_LBL_PRESET, tr(S_PRESET_LABEL));

    const wchar_t *modes[] = {
        tr(S_MODE_SCREEN), tr(S_MODE_VIRTUAL),
        tr(S_MODE_CAM_FRONT), tr(S_MODE_CAM_BACK)
    };
    fill_combo(IDC_MODE, modes, 4, 0);

    const wchar_t *sizes[] = {
        tr(S_NATIVE), L"1920", L"1600", L"1280", L"1024", L"800"
    };
    fill_combo(IDC_MAXSIZE, sizes, 6, 3);

    const wchar_t *fpsv[] = { L"60", L"120", L"90", L"45", L"30" };
    fill_combo(IDC_FPS, fpsv, 5, 0);

    const wchar_t *brv[] = { L"8M", L"4M", L"2M", L"16M", L"1M", L"32M" };
    fill_combo(IDC_BITRATE, brv, 6, 0);

    /* Columns */
    HWND hlist = GetDlgItem(g_hwnd, IDC_LIST);
    struct { const wchar_t *text; int width; } cols[] = {
        { tr(S_COL_DEVICE), 190 }, { tr(S_COL_MODEL), 150 },
        { tr(S_COL_STATE), 92 }
    };
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR) cols[i].text;
        col.cx = cols[i].width;
        SendMessageW(hlist, LVM_SETCOLUMNW, i, (LPARAM) &col);
    }

    /* Fonts */
    set_font(GetDlgItem(g_hwnd, IDC_LIST), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_WIFI_EDIT), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_MODE), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_MAXSIZE), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_FPS), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_BITRATE), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_RECPATH), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_PROFILE), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_LOG), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_AUDIO), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_STAYAWAKE), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_SCREENOFF), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_ONTOP), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_RECORD), g_fontBody);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_MODE), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_MAXSIZE), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_FPS), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_BITRATE), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_WIFI), g_fontSmallBold);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_HINT), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_PROFILE_HINT), g_fontSmall);
    set_font(GetDlgItem(g_hwnd, IDC_LBL_PRESET), g_fontSmallBold);

    sync_record_quick();
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void
create_controls(HWND hwnd) {
    /* Header buttons */
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 666, 22, 126, 30,
             IDC_TOOLS);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 800, 22, 144, 30,
             IDC_UPDATE);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 952, 22, 88, 30,
             IDC_LANG);

    /* Devices card */
    HWND hlist = make_ctl(WC_LISTVIEWW, L"",
                          WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL
                              | LVS_SHOWSELALWAYS,
                          WS_EX_CLIENTEDGE, 40, 120, 460, 100, IDC_LIST);
    SendMessageW(hlist, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(hlist, COL_CARD);
    ListView_SetTextBkColor(hlist, COL_CARD);
    ListView_SetTextColor(hlist, COL_TEXT);
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW col;
        ZeroMemory(&col, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.pszText = (LPWSTR) L"";
        col.cx = i == 0 ? 190 : i == 1 ? 150 : 92;
        col.iSubItem = i;
        SendMessageW(hlist, LVM_INSERTCOLUMNW, i, (LPARAM) &col);
    }
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 424, 86, 76, 26,
             IDC_REFRESH);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 40, 228, 90, 30,
             IDC_CONNECT);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 138, 228, 104, 30,
             IDC_CONNECT_ALL);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 250, 228, 100, 30,
             IDC_PAIR);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 358, 228, 142, 30,
             IDC_APPWIN);
    make_ctl(L"STATIC", L"", SS_LEFT, 0, 40, 272, 86, 18, IDC_LBL_WIFI);
    make_ctl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
             128, 266, 204, 26, IDC_WIFI_EDIT);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 340, 264, 160, 28,
             IDC_WIFI_CONNECT);

    make_ctl(L"STATIC", L"", SS_LEFT, 0, 40, 310, 46, 18, IDC_LBL_PRESET);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 88, 304, 92, 28,
             IDC_PRESET_SCREEN);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 186, 304, 92, 28,
             IDC_PRESET_VIRTUAL);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 284, 304, 100, 28,
             IDC_PRESET_CAM_FRONT);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 390, 304, 110, 28,
             IDC_PRESET_CAM_BACK);

    /* Options card */
    make_ctl(L"STATIC", L"", SS_LEFT, 0, 556, 120, 44, 18, IDC_LBL_MODE);
    make_ctl(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
             WS_EX_CLIENTEDGE, 602, 118, 150, 220, IDC_MODE);
    make_ctl(L"STATIC", L"", SS_LEFT, 0, 764, 120, 68, 18, IDC_LBL_MAXSIZE);
    make_ctl(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
             WS_EX_CLIENTEDGE, 836, 118, 112, 220, IDC_MAXSIZE);
    make_ctl(L"STATIC", L"", SS_LEFT, 0, 556, 152, 36, 18, IDC_LBL_FPS);
    make_ctl(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
             WS_EX_CLIENTEDGE, 602, 150, 72, 220, IDC_FPS);
    make_ctl(L"STATIC", L"", SS_LEFT, 0, 688, 152, 52, 18, IDC_LBL_BITRATE);
    make_ctl(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
             WS_EX_CLIENTEDGE, 744, 150, 84, 220, IDC_BITRATE);

    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 556, 180, 66,
             22, IDC_AUDIO);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 626, 180, 100,
             22, IDC_STAYAWAKE);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 732, 180, 94,
             22, IDC_SCREENOFF);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 832, 180, 110,
             22, IDC_ONTOP);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_AUTOCHECKBOX, 0, 556, 208, 122,
             22, IDC_RECORD);
    make_ctl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
             680, 204, 252, 26, IDC_RECPATH);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 938, 203, 82, 28,
             IDC_BROWSE);
    make_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 556, 240, 462, 42,
             IDC_LBL_HINT);

    /* Profiles card */
    make_ctl(L"COMBOBOX", L"", WS_VSCROLL | CBS_DROPDOWNLIST,
             WS_EX_CLIENTEDGE, 156, 368, 240, 220, IDC_PROFILE);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 404, 366, 78, 30,
             IDC_SAVE_PROFILE);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 490, 366, 84, 30,
             IDC_DEL_PROFILE);
    make_ctl(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 586, 366, 430, 40,
             IDC_LBL_PROFILE_HINT);

    /* Log card */
    make_ctl(L"EDIT", L"",
             WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY
                 | ES_AUTOVSCROLL,
             WS_EX_CLIENTEDGE, 36, 452, 988, 148, IDC_LOG);

    /* Footer */
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 20, 622, 116, 32,
             IDC_SCREENSHOT);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 144, 622, 170, 32,
             IDC_QUICK_REC);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 322, 622, 160, 32,
             IDC_CONTROL_PANEL);
    make_ctl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW, 0, 924, 622, 116, 32,
             IDC_EXIT);

    /* Defaults */
    SendMessageW(GetDlgItem(g_hwnd, IDC_AUDIO), BM_SETCHECK, BST_CHECKED, 0);

    DragAcceptFiles(hwnd, TRUE);
    apply_language();
    sync_record_quick();
}

/* ------------------------------------------------------------------------- */
/* Painting                                                                  */
/* ------------------------------------------------------------------------- */

static void
paint_option_summary(HDC hdc) {
    wchar_t mode[80] = L"", size[40] = L"", fps[24] = L"", br[24] = L"";
    GetWindowTextW(GetDlgItem(g_hwnd, IDC_MODE), mode, 80);
    GetWindowTextW(GetDlgItem(g_hwnd, IDC_MAXSIZE), size, 40);
    GetWindowTextW(GetDlgItem(g_hwnd, IDC_FPS), fps, 24);
    GetWindowTextW(GetDlgItem(g_hwnd, IDC_BITRATE), br, 24);
    bool audio = is_checked(IDC_AUDIO);
    bool rec = is_checked(IDC_RECORD);
    wchar_t sum[512];
    _snwprintf(sum, 511, L"%s  ·  %s px  ·  %s fps  ·  %s  ·  %s%s",
               mode, size, fps, br, audio ? L"Audio" : L"No audio",
               rec ? L"  ·  REC" : L"");
    sum[511] = L'\0';

    fill_round_rect(hdc, 556, 298, 1020, 326, 6, COL_SURFACE, COL_BORDER);
    SelectObject(hdc, g_fontSmall);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, COL_MUTED);
    RECT r = { 568, 298, 1012, 326 };
    DrawTextW(hdc, sum, -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
                  | DT_NOPREFIX);
}

static void
paint_main(HDC hdc, int width, int height) {
    RECT full = { 0, 0, width, height };
    HBRUSH bg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &full, bg);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);

    /* Header */
    SelectObject(hdc, g_fontTitle);
    SetTextColor(hdc, COL_TEXT);
    RECT trect = { 24, 10, 600, 48 };
    DrawTextW(hdc, L"DroidDesk", -1, &trect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    trect = (RECT) { 26, 46, 650, 66 };
    DrawTextW(hdc, tr(S_HEAD_SUB), -1, &trect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    /* Cards */
    draw_card(hdc, 20, 80, 520, 346);
    draw_card(hdc, 536, 80, 1040, 346);
    draw_card(hdc, 20, 354, 1040, 414);
    draw_card(hdc, 20, 422, 1040, 612);

    /* Section headings */
    SelectObject(hdc, g_fontSection);
    SetTextColor(hdc, COL_TEXT);
    RECT hr = { 40, 88, 260, 112 };
    DrawTextW(hdc, tr(S_DEVICES), -1, &hr,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SIZE sz;
    GetTextExtentPoint32W(hdc, tr(S_DEVICES), (int) wcslen(tr(S_DEVICES)),
                          &sz);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    wchar_t count[96] = L"";
    if (g_deviceCount > 0) {
        _snwprintf(count, 95, L"·  %d", g_deviceCount);
    } else {
        _snwprintf(count, 95, L"·  %s", tr(S_STATUS_READY));
    }
    count[95] = L'\0';
    RECT cr = { 40 + sz.cx + 12, 90, 414, 112 };
    DrawTextW(hdc, count, -1, &cr,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(hdc, g_fontSection);
    SetTextColor(hdc, COL_TEXT);
    hr = (RECT) { 556, 88, 800, 112 };
    DrawTextW(hdc, tr(S_OPTIONS), -1, &hr,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    hr = (RECT) { 40, 360, 146, 388 };
    DrawTextW(hdc, tr(S_PROFILES), -1, &hr,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    hr = (RECT) { 40, 426, 300, 450 };
    DrawTextW(hdc, tr(S_LOGS), -1, &hr,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    paint_option_summary(hdc);

    /* Footer */
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    trect = (RECT) { 560, 622, 900, 654 };
    wchar_t foot[96];
    _snwprintf(foot, 95, L"DroidDesk V%s  ·  Apache 2.0",
               DROIDDESK_GUI_VERSION);
    foot[95] = L'\0';
    DrawTextW(hdc, foot, -1, &trect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    (void) width;
    (void) height;
}

/* ------------------------------------------------------------------------- */
/* Modal text prompt                                                         */
/* ------------------------------------------------------------------------- */

struct prompt_state {
    wchar_t *out;
    size_t out_cap;
    bool accepted;
};

static LRESULT CALLBACK
prompt_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    struct prompt_state *ps = (struct prompt_state *) GetWindowLongPtrW(
        hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW *cs = (CREATESTRUCTW *) lParam;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) cs->lpCreateParams);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            GetDlgItemTextW(hwnd, 1001, ps->out, (int) ps->out_cap);
            ps->accepted = true;
            DestroyWindow(hwnd);
        } else if (LOWORD(wParam) == IDCANCEL) {
            ps->accepted = false;
            DestroyWindow(hwnd);
        }
        return 0;
    case WM_CLOSE:
        ps->accepted = false;
        DestroyWindow(hwnd);
        return 0;
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC) wParam, TRANSPARENT);
        return (LRESULT) GetSysColorBrush(COLOR_BTNFACE);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static bool
prompt_text(const wchar_t *title, const wchar_t *label, const wchar_t *initial,
            wchar_t *out, size_t out_cap) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = prompt_proc;
        wc.hInstance = g_hinst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH) (COLOR_BTNFACE + 1);
        wc.lpszClassName = L"DroidDeskPrompt";
        RegisterClassExW(&wc);
        registered = true;
    }

    wchar_t buf[1024];
    _snwprintf(buf, 1023, L"%s", initial ? initial : L"");
    buf[1023] = L'\0';
    struct prompt_state ps;
    ps.out = buf;
    ps.out_cap = 1024;
    ps.accepted = false;

    int w = 520, h = 190;
    RECT rc = { 0, 0, w, h };
    AdjustWindowRect(&rc, WS_CAPTION | WS_SYSMENU, FALSE);
    RECT orc;
    GetWindowRect(g_hwnd, &orc);
    int x = orc.left + ((orc.right - orc.left) - (rc.right - rc.left)) / 2;
    int y = orc.top + ((orc.bottom - orc.top) - (rc.bottom - rc.top)) / 2;
    HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"DroidDeskPrompt", title,
                               WS_CAPTION | WS_SYSMENU | WS_VISIBLE, x, y,
                               rc.right - rc.left, rc.bottom - rc.top, g_hwnd,
                               NULL, g_hinst, &ps);
    if (!dlg) {
        return false;
    }

    HFONT f = g_fontBody ? g_fontBody : g_promptFont;
    HWND hl = CreateWindowExW(0, L"STATIC", label,
                              WS_CHILD | WS_VISIBLE | SS_LEFT, 16, 12, w - 32,
                              44, dlg, NULL, g_hinst, NULL);
    HWND he = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                              initial ? initial : L"",
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP
                                  | ES_AUTOHSCROLL,
                              16, 62, w - 32, 26, dlg, (HMENU) 1001, g_hinst,
                              NULL);
    HWND hb1 = CreateWindowExW(0, L"BUTTON", L"OK",
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP
                                   | BS_DEFPUSHBUTTON,
                               w - 190, 112, 78, 28, dlg, (HMENU) IDOK,
                               g_hinst, NULL);
    HWND hb2 = CreateWindowExW(0, L"BUTTON",
                               g_lang ? L"বাতিল" : L"Cancel",
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                               w - 104, 112, 88, 28, dlg, (HMENU) IDCANCEL,
                               g_hinst, NULL);
    if (f) {
        SendMessageW(hl, WM_SETFONT, (WPARAM) f, TRUE);
        SendMessageW(he, WM_SETFONT, (WPARAM) f, TRUE);
        SendMessageW(hb1, WM_SETFONT, (WPARAM) f, TRUE);
        SendMessageW(hb2, WM_SETFONT, (WPARAM) f, TRUE);
    }
    SendMessageW(he, EM_SETSEL, 0, -1);
    SetFocus(he);

    EnableWindow(g_hwnd, FALSE);
    MSG msg;
    while (IsWindow(dlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            ps.accepted = false;
            DestroyWindow(dlg);
            continue;
        }
        if (!IsDialogMessageW(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g_hwnd, TRUE);
    SetForegroundWindow(g_hwnd);

    if (ps.accepted) {
        trim_w(buf);
        _snwprintf(out, out_cap - 1, L"%s", buf);
        out[out_cap - 1] = L'\0';
        return out[0] != L'\0';
    }
    return false;
}

/* ------------------------------------------------------------------------- */
/* Async adb logging helper                                                  */
/* ------------------------------------------------------------------------- */

struct cmd_log_param {
    wchar_t cmd[4096];
    wchar_t label[256];
};

static DWORD WINAPI
log_thread(LPVOID param) {
    struct cmd_log_param *p = param;
    DWORD ec = 0;
    wchar_t *out = run_capture(p->cmd, &ec);
    size_t need = 2048 + (out ? wcslen(out) : 0);
    wchar_t *msg = malloc(need * sizeof(wchar_t));
    if (msg) {
        _snwprintf(msg, need - 1, L"[%s] (exit %lu)\n%s", p->label,
                   (unsigned long) ec, out ? out : L"");
        msg[need - 1] = L'\0';
        if (!PostMessageW(g_hwnd, WM_APP_LOG, 0, (LPARAM) msg)) {
            free(msg);
        }
    }
    free(out);
    free(p);
    return 0;
}

static void
run_logged_async(const wchar_t *label, const wchar_t *cmd) {
    struct cmd_log_param *p = calloc(1, sizeof(*p));
    if (!p) {
        return;
    }
    _snwprintf(p->cmd, 4095, L"%s", cmd);
    _snwprintf(p->label, 255, L"%s", label);
    p->cmd[4095] = L'\0';
    p->label[255] = L'\0';
    log_line(L"> %s", cmd);
    HANDLE th = CreateThread(NULL, 0, log_thread, p, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(p);
    }
}

/* ------------------------------------------------------------------------- */
/* Actions                                                                   */
/* ------------------------------------------------------------------------- */

static bool
pick_serial(wchar_t *serial, size_t n) {
    if (get_selected_serial(serial, n)) {
        return true;
    }
    if (g_deviceCount > 0) {
        _snwprintf(serial, n - 1, L"%s", g_devices[0].serial);
        serial[n - 1] = L'\0';
        return true;
    }
    serial[0] = L'\0';
    return false;
}

static void
do_connect(bool all) {
    if (g_deviceCount == 0) {
        show_error(tr(S_MSG_NO_DEVICE));
        start_refresh();
        return;
    }
    if (all) {
        for (int i = 0; i < g_deviceCount; ++i) {
            start_connect_with_serial(g_devices[i].serial);
        }
        return;
    }
    wchar_t serial[160];
    if (!pick_serial(serial, 160)) {
        show_error(tr(S_MSG_SELECT_DEVICE));
        return;
    }
    start_connect_with_serial(serial);
}

static void
do_preset(int mode) {
    if (g_deviceCount == 0) {
        show_error(tr(S_MSG_NO_DEVICE));
        start_refresh();
        return;
    }
    SendMessageW(GetDlgItem(g_hwnd, IDC_MODE), CB_SETCURSEL, (WPARAM) mode, 0);
    invalidate_summary();
    wchar_t serial[160];
    if (pick_serial(serial, 160)) {
        start_connect_with_serial(serial);
    }
}

static void
do_connect_wifi(void) {
    wchar_t addr[256] = L"";
    GetDlgItemTextW(g_hwnd, IDC_WIFI_EDIT, addr, 256);
    trim_w(addr);
    if (!addr[0]) {
        show_error(tr(S_MSG_WIFI_PROMPT));
        SetFocus(GetDlgItem(g_hwnd, IDC_WIFI_EDIT));
        return;
    }
    settings_set_last_wifi(addr);
    log_line(tr(S_MSG_LAST_WIFI_SAVED), addr);
    wchar_t cmd[1024];
    _snwprintf(cmd, 1023, L"\"%s\" connect \"%s\"", g_adbExe, addr);
    cmd[1023] = L'\0';
    run_logged_async(L"adb connect", cmd);
}

static void
do_screenshot(void) {
    wchar_t serial[160];
    if (!pick_serial(serial, 160)) {
        show_error(tr(S_MSG_NO_DEVICE));
        start_refresh();
        return;
    }
    log_line(L"%s", tr(S_MSG_SCREENSHOT_WAIT));
    start_screenshot_async(serial);
}

static void
do_app_window(void) {
    wchar_t serial[160];
    if (!pick_serial(serial, 160)) {
        show_error(tr(S_MSG_NO_DEVICE));
        start_refresh();
        return;
    }
    open_app_window(g_hwnd, serial);
}

static void
do_browse_record(void) {
    wchar_t file[MAX_PATH] = L"";
    GetDlgItemTextW(g_hwnd, IDC_RECPATH, file, MAX_PATH);
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        L"MP4 Video (*.mp4)\0*.mp4\0Matroska Video (*.mkv)\0*.mkv\0All Files\0*.*\0";
    ofn.lpstrDefExt = L"mp4";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        SetDlgItemTextW(g_hwnd, IDC_RECPATH, file);
        SendMessageW(GetDlgItem(g_hwnd, IDC_RECORD), BM_SETCHECK, BST_CHECKED,
                     0);
        sync_record_quick();
        invalidate_summary();
    }
}

static const wchar_t *
route_destination(const wchar_t *file) {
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
do_drop_files(HDROP hdrop) {
    UINT count = DragQueryFileW(hdrop, 0xFFFFFFFF, NULL, 0);
    wchar_t serial[160] = L"";
    if (!pick_serial(serial, 160)) {
        show_error(tr(S_MSG_DROP_NEED_DEVICE));
        DragFinish(hdrop);
        return;
    }
    for (UINT i = 0; i < count; ++i) {
        wchar_t file[MAX_PATH * 2];
        if (!DragQueryFileW(hdrop, i, file, MAX_PATH * 2)) {
            continue;
        }
        wchar_t cmd[4096];
        if (has_ext_ci(file, L".apk")) {
            _snwprintf(cmd, 4095, L"\"%s\" -s \"%s\" install -r \"%s\"",
                       g_adbExe, serial, file);
            cmd[4095] = L'\0';
            run_logged_async(base_name_w(file), cmd);
        } else {
            const wchar_t *dest = route_destination(file);
            _snwprintf(cmd, 4095,
                       L"\"%s\" -s \"%s\" push \"%s\" %s", g_adbExe, serial,
                       file, dest);
            cmd[4095] = L'\0';
            log_line(tr(S_MSG_DROP_PUSHED), base_name_w(file), dest);
            run_logged_async(base_name_w(file), cmd);
        }
    }
    DragFinish(hdrop);
}

static void
handle_update_result(struct update_result *res) {
    if (!res) {
        return;
    }
    if (res->status == 2) {
        wchar_t logmsg[128];
        _snwprintf(logmsg, 127, tr(S_MSG_UPDATE_AVAIL_LOG), res->version);
        logmsg[127] = L'\0';
        log_line(L"%s", logmsg);
        wchar_t msg[1024];
        _snwprintf(msg, 1023, tr(S_MSG_UPDATE_FOUND), res->version,
                   DROIDDESK_GUI_VERSION);
        msg[1023] = L'\0';
        if (MessageBoxW(g_hwnd, msg, L"DroidDesk",
                        MB_YESNO | MB_ICONINFORMATION) == IDYES) {
            wchar_t url[256];
            _snwprintf(url, 255, L"https://github.com/%s/releases/latest",
                       DROIDDESK_REPO);
            url[255] = L'\0';
            ShellExecuteW(g_hwnd, L"open", url, NULL, NULL, SW_SHOWNORMAL);
        }
    } else if (res->status == 1) {
        if (g_updateManual) {
            wchar_t msg[512];
            _snwprintf(msg, 511, tr(S_MSG_UP_TO_DATE), DROIDDESK_GUI_VERSION);
            msg[511] = L'\0';
            log_line(L"%s", msg);
            MessageBoxW(g_hwnd, msg, L"DroidDesk", MB_OK | MB_ICONINFORMATION);
        }
    } else {
        if (g_updateManual) {
            log_line(L"%s", tr(S_MSG_UPDATE_ERROR));
            show_error(tr(S_MSG_UPDATE_ERROR));
        }
    }
    g_updateManual = false;
    free(res);
}

static void
handle_screenshot_result(struct screenshot_result *res) {
    if (!res) {
        return;
    }
    if (res->ok) {
        wchar_t msg[1024];
        _snwprintf(msg, 1023, L"%s\n%s", tr(S_MSG_SCREENSHOT_SAVED),
                   res->path);
        msg[1023] = L'\0';
        log_line(L"%s", msg);
        MessageBoxW(g_hwnd, msg, L"DroidDesk", MB_OK | MB_ICONINFORMATION);
    } else {
        log_line(L"%s", tr(S_MSG_SCREENSHOT_FAIL));
        show_error(tr(S_MSG_SCREENSHOT_FAIL));
    }
    free(res);
}

/* ------------------------------------------------------------------------- */
/* Tray                                                                      */
/* ------------------------------------------------------------------------- */

static void
tray_add(void) {
    if (g_trayAdded) {
        return;
    }
    ZeroMemory(&g_nid, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_APP_TRAY;
    g_nid.hIcon = LoadIconW(g_hinst, MAKEINTRESOURCEW(1));
    wcscpy(g_nid.szTip, L"DroidDesk");
    if (Shell_NotifyIconW(NIM_ADD, &g_nid)) {
        g_trayAdded = true;
    }
}

static void
tray_remove(void) {
    if (g_trayAdded) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_trayAdded = false;
    }
}

static void
show_main_window(void) {
    ShowWindow(g_hwnd, SW_SHOW);
    ShowWindow(g_hwnd, SW_RESTORE);
    SetForegroundWindow(g_hwnd);
    tray_remove();
}

/* ------------------------------------------------------------------------- */
/* Window procedure                                                          */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK
wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        create_controls(hwnd);
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mi = (MINMAXINFO *) lParam;
        /* Allow the window to shrink below the design size so the launcher
         * stays usable on small/720p screens and at high DPI (the whole
         * layout scales in layout_main()). */
        RECT rc = { 0, 0, MAIN_MIN_W, MAIN_MIN_H };
        DWORD st = (DWORD) GetWindowLongPtrW(hwnd, GWL_STYLE);
        DWORD ex = (DWORD) GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        AdjustWindowRectEx(&rc, st, FALSE, ex);
        mi->ptMinTrackSize.x = rc.right - rc.left;
        mi->ptMinTrackSize.y = rc.bottom - rc.top;
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (rc.right <= 0 || rc.bottom <= 0) {
            EndPaint(hwnd, &ps);
            return 0;
        }
        /* Map design coordinates onto the current client area so the painted
         * chrome scales together with the child controls (no blurry bitmap
         * stretch, works at any window size). */
        int saved = SaveDC(hdc);
        SetMapMode(hdc, MM_ANISOTROPIC);
        SetWindowExtEx(hdc, WINDOW_W, WINDOW_H, NULL);
        SetViewportExtEx(hdc, rc.right, rc.bottom, NULL);
        SetViewportOrgEx(hdc, 0, 0, NULL);
        paint_main(hdc, WINDOW_W, WINDOW_H);
        RestoreDC(hdc, saved);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC) wParam;
        /* Opaque background so wrapped static labels fully erase their old
         * text when the window is resized (responsive layout). */
        SetBkMode(hdc, OPAQUE);
        SetBkColor(hdc, COL_CARD);
        int id = GetDlgCtrlID((HWND) lParam);
        if (id == IDC_LBL_HINT || id == IDC_LBL_PROFILE_HINT
                || id == IDC_LBL_MODE || id == IDC_LBL_MAXSIZE
                || id == IDC_LBL_FPS || id == IDC_LBL_BITRATE
                || id == IDC_LBL_WIFI || id == IDC_LBL_PRESET) {
            SetTextColor(hdc, COL_MUTED);
        } else {
            SetTextColor(hdc, COL_TEXT);
        }
        return (LRESULT) g_brushWhite;
    }

    case WM_CTLCOLORBTN:
        return (LRESULT) g_brushWhite;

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
        if (id == IDC_LANG) {
            g_lang = g_lang ? 0 : 1;
            theme_init_fonts();
            apply_language();
            tools_reapply_language();
            appwin_reapply_language();
            panel_reapply_language();
            if (g_hwnd) {
                InvalidateRect(hwnd, NULL, TRUE);
            }
        } else if (id == IDC_UPDATE) {
            start_update_check(true);
        } else if (id == IDC_TOOLS) {
            open_tools_window(hwnd);
        } else if (id == IDC_CONTROL_PANEL) {
            open_control_panel(hwnd);
        } else if (id == IDC_REFRESH) {
            start_refresh();
        } else if (id == IDC_CONNECT) {
            do_connect(false);
        } else if (id == IDC_CONNECT_ALL) {
            do_connect(true);
        } else if (id == IDC_PAIR) {
            open_pair_wizard(hwnd);
        } else if (id == IDC_APPWIN) {
            do_app_window();
        } else if (id == IDC_WIFI_CONNECT) {
            do_connect_wifi();
        } else if (id == IDC_BROWSE) {
            do_browse_record();
        } else if (id == IDC_SCREENSHOT) {
            do_screenshot();
        } else if (id == IDC_PRESET_SCREEN) {
            do_preset(0);
        } else if (id == IDC_PRESET_VIRTUAL) {
            do_preset(1);
        } else if (id == IDC_PRESET_CAM_FRONT) {
            do_preset(2);
        } else if (id == IDC_PRESET_CAM_BACK) {
            do_preset(3);
        } else if (id == IDC_QUICK_REC) {
            if (g_recordOn) {
                SendMessageW(GetDlgItem(hwnd, IDC_RECORD), BM_SETCHECK,
                             BST_UNCHECKED, 0);
                sync_record_quick();
                invalidate_summary();
                log_line(L"%s", tr(S_MSG_REC_DISARMED));
            } else {
                SendMessageW(GetDlgItem(hwnd, IDC_RECORD), BM_SETCHECK,
                             BST_CHECKED, 0);
                wchar_t path[MAX_PATH] = L"";
                GetDlgItemTextW(hwnd, IDC_RECPATH, path, MAX_PATH);
                trim_w(path);
                if (!path[0]) {
                    ensure_record_path(path, MAX_PATH);
                    SetDlgItemTextW(hwnd, IDC_RECPATH, path);
                }
                sync_record_quick();
                invalidate_summary();
                log_line(L"%s %s", tr(S_MSG_REC_ARMED), path);
            }
        } else if (id == IDC_RECORD && code == BN_CLICKED) {
            if (is_checked(IDC_RECORD)) {
                wchar_t path[MAX_PATH] = L"";
                GetDlgItemTextW(hwnd, IDC_RECPATH, path, MAX_PATH);
                trim_w(path);
                if (!path[0]) {
                    ensure_record_path(path, MAX_PATH);
                    SetDlgItemTextW(hwnd, IDC_RECPATH, path);
                }
            }
            sync_record_quick();
            invalidate_summary();
        } else if (id == IDC_EXIT) {
            DestroyWindow(hwnd);
        } else if (id == IDC_PROFILE && code == CBN_SELCHANGE) {
            int sel = combo_sel(IDC_PROFILE);
            if (sel >= 0 && sel < g_profileCount) {
                profile_apply(&g_profiles[sel]);
                sync_record_quick();
                invalidate_summary();
                log_line(tr(S_MSG_PROFILE_APPLIED), g_profiles[sel].name);
            }
        } else if (id == IDC_SAVE_PROFILE) {
            wchar_t name[64] = L"";
            if (prompt_text(tr(S_SAVE), tr(S_MSG_PROFILE_NAME), L"", name,
                            64)) {
                int idx = -1;
                for (int i = 0; i < g_profileCount; ++i) {
                    if (_wcsicmp(g_profiles[i].name, name) == 0) {
                        idx = i;
                        break;
                    }
                }
                if (idx < 0) {
                    if (g_profileCount >= MAX_PROFILES) {
                        return 0;
                    }
                    idx = g_profileCount++;
                    wcscpy(g_profiles[idx].name, name);
                }
                wchar_t saved_name[64];
                wcscpy(saved_name, g_profiles[idx].name);
                profile_capture(&g_profiles[idx]);
                wcscpy(g_profiles[idx].name, saved_name);
                profiles_save();
                profiles_refresh_combo();
                for (int i = 0; i < g_profileCount; ++i) {
                    if (_wcsicmp(g_profiles[i].name, name) == 0) {
                        SendMessageW(GetDlgItem(hwnd, IDC_PROFILE),
                                     CB_SETCURSEL, i, 0);
                    }
                }
                log_line(L"%s (%s)", tr(S_MSG_PROFILE_SAVED), name);
            }
        } else if (id == IDC_DEL_PROFILE) {
            int sel = combo_sel(IDC_PROFILE);
            if (sel >= 0 && sel < g_profileCount) {
                wchar_t name[64];
                wcscpy(name, g_profiles[sel].name);
                for (int i = sel; i < g_profileCount - 1; ++i) {
                    g_profiles[i] = g_profiles[i + 1];
                }
                g_profileCount--;
                profiles_save();
                profiles_refresh_combo();
                log_line(L"%s (%s)", tr(S_MSG_PROFILE_DELETED), name);
            }
        } else if ((id == IDC_MODE || id == IDC_MAXSIZE || id == IDC_FPS
                    || id == IDC_BITRATE) && code == CBN_SELCHANGE) {
            invalidate_summary();
        } else if ((id == IDC_AUDIO || id == IDC_STAYAWAKE
                    || id == IDC_SCREENOFF || id == IDC_ONTOP)
                   && code == BN_CLICKED) {
            invalidate_summary();
        }
        return 0;
    }

    case WM_TIMER:
        if (wParam == 1) {
            start_refresh();
        } else if (wParam == 2) {
            KillTimer(hwnd, 2);
            start_update_check(false);
        } else if (wParam == 3) {
            auto_reconnect_async();
        }
        return 0;

    case WM_APP_DEVICES: {
        wchar_t *out = (wchar_t *) lParam;
        update_devices_from_output(out);
        free(out);
        return 0;
    }

    case WM_APP_LOG: {
        wchar_t *text = (wchar_t *) lParam;
        if (text) {
            wchar_t *save = NULL;
            for (wchar_t *l = dd_strtok(text, L"\r\n", &save); l;
                 l = dd_strtok(NULL, L"\r\n", &save)) {
                log_line(L"%s", l);
            }
            free(text);
        }
        return 0;
    }

    case WM_APP_UPDATE:
        handle_update_result((struct update_result *) lParam);
        return 0;

    case WM_APP_SCREENSHOT:
        handle_screenshot_result((struct screenshot_result *) lParam);
        return 0;

    case WM_APP_TRAY:
        if (lParam == WM_LBUTTONDBLCLK) {
            show_main_window();
        } else if (lParam == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING, 1, L"DroidDesk");
            AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
            AppendMenuW(menu, MF_STRING, 2, tr(S_EXIT));
            POINT pt;
            GetCursorPos(&pt);
            SetForegroundWindow(hwnd);
            int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                     pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(menu);
            if (cmd == 1) {
                show_main_window();
            } else if (cmd == 2) {
                DestroyWindow(hwnd);
            }
        }
        return 0;

    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            /* Keep the window in the taskbar (do not hide it), but also show
             * the tray icon so it can be restored easily. */
            tray_add();
        } else {
            if (wParam == SIZE_RESTORED) {
                tray_remove();
            }
            int cw = LOWORD(lParam);
            int ch = HIWORD(lParam);
            if (cw > 0 && ch > 0 && g_ctlCount > 0) {
                layout_main(cw, ch);
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DROPFILES:
        do_drop_files((HDROP) wParam);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        KillTimer(hwnd, 2);
        KillTimer(hwnd, 3);
        tray_remove();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ------------------------------------------------------------------------- */
/* Entry point                                                               */
/* ------------------------------------------------------------------------- */

int WINAPI
wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine,
         int nCmdShow) {
    (void) hPrevInstance;
    (void) lpCmdLine;
    g_hinst = hInstance;

    HANDLE mutex = CreateMutexW(NULL, TRUE, L"Local\\DroidDeskGuiLauncher");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(APP_CLASS, NULL);
        if (existing) {
            ShowWindow(existing, SW_SHOW);
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        CloseHandle(mutex);
        return 0;
    }

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES
                | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    init_paths();
    settings_load();
    theme_init_fonts();

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = g_brushBg;
    wc.lpszClassName = APP_CLASS;
    if (!RegisterClassExW(&wc)) {
        return 1;
    }

    /* Fit the initial window inside the work area so it is never cut off on
     * smaller screens. */
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int workW = work.right - work.left;
    int workH = work.bottom - work.top;
    int winW = WINDOW_W;
    int winH = WINDOW_H;
    if (workW > 0 && winW > workW - 16) {
        winW = workW - 16;
    }
    if (workH > 0 && winH > workH - 56) {
        winH = workH - 56;
    }
    if (winW < MAIN_MIN_W) {
        winW = MAIN_MIN_W;
    }
    if (winH < MAIN_MIN_H) {
        winH = MAIN_MIN_H;
    }
    RECT rc = { 0, 0, winW, winH };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX
                  | WS_MAXIMIZEBOX | WS_THICKFRAME | WS_CLIPCHILDREN;
    AdjustWindowRect(&rc, style, FALSE);
    int outerW = rc.right - rc.left;
    int outerH = rc.bottom - rc.top;
    int winX = workW > 0 ? work.left + (workW - outerW) / 2 : CW_USEDEFAULT;
    int winY = workH > 0 ? work.top + (workH - outerH) / 2 : CW_USEDEFAULT;
    if (winX < 0) winX = 0;
    if (winY < 0) winY = 0;
    HWND hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, APP_CLASS,
                                tr(S_TITLE), style, winX, winY, outerW,
                                outerH, NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        return 1;
    }
    /* Capture the design-time child positions only once every control exists:
     * EnumChildWindows during WM_CREATE may miss children created in the same
     * message, which would leave the responsive layout with nothing to move. */
    capture_layout(hwnd);
    if (settings_last_wifi()[0]) {
        SetDlgItemTextW(hwnd, IDC_WIFI_EDIT, settings_last_wifi());
    }
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    profiles_load();
    log_line(L"DroidDesk Launcher %s", DROIDDESK_GUI_VERSION);
    log_line(L"adb: %s", g_adbExe);
    SetTimer(hwnd, 1, 3000, NULL);
    SetTimer(hwnd, 2, 3500, NULL);
    SetTimer(hwnd, 3, 12000, NULL);
    start_refresh();
    if (settings_last_wifi()[0]) {
        auto_reconnect_async();
    }

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    theme_free_fonts();
    if (mutex) {
        CloseHandle(mutex);
    }
    return (int) msg.wParam;
}
