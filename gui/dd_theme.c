/* Theme: fonts, rounded cards, owner-drawn flat buttons. */
#include "dd_app.h"

HFONT g_fontBody;
HFONT g_fontBodyBold;
HFONT g_fontSmall;
HFONT g_fontSmallBold;
HFONT g_fontTitle;
HFONT g_fontHeading;
HFONT g_fontSection;
HBRUSH g_brushWhite;
HBRUSH g_brushBg;

static HFONT
make_font(int pt, bool bold) {
    HDC hdc = GetDC(NULL);
    int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(NULL, hdc);
    int height = -MulDiv(pt, dpi, 72);
    const wchar_t *face = g_lang ? L"Nirmala UI" : L"Segoe UI";
    return CreateFontW(height, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE,
                       FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, face);
}

static int
scaled(int v) {
    HDC hdc = GetDC(NULL);
    int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(NULL, hdc);
    return MulDiv(v, dpi, 96);
}

void
theme_init_fonts(void) {
    if (g_fontBody) {
        DeleteObject(g_fontBody);
        DeleteObject(g_fontBodyBold);
        DeleteObject(g_fontSmall);
        DeleteObject(g_fontSmallBold);
        DeleteObject(g_fontTitle);
        DeleteObject(g_fontHeading);
        DeleteObject(g_fontSection);
    }
    g_fontBody = make_font(10, false);
    g_fontBodyBold = make_font(10, true);
    g_fontSmall = make_font(8, false);
    g_fontSmallBold = make_font(8, true);
    g_fontSection = make_font(11, true);
    g_fontTitle = make_font(19, true);
    g_fontHeading = make_font(14, true);
    if (!g_brushWhite) {
        g_brushWhite = CreateSolidBrush(COL_CARD);
        g_brushBg = CreateSolidBrush(COL_BG);
    }
}

void
theme_free_fonts(void) {
    if (g_fontBody) {
        DeleteObject(g_fontBody);
        DeleteObject(g_fontBodyBold);
        DeleteObject(g_fontSmall);
        DeleteObject(g_fontSmallBold);
        DeleteObject(g_fontTitle);
        DeleteObject(g_fontHeading);
        DeleteObject(g_fontSection);
        g_fontBody = g_fontBodyBold = NULL;
        g_fontSmall = g_fontSmallBold = NULL;
        g_fontTitle = g_fontHeading = g_fontSection = NULL;
    }
}

void
set_font(HWND ctl, HFONT font) {
    SendMessageW(ctl, WM_SETFONT, (WPARAM) font, TRUE);
}

void
fill_round_rect(HDC hdc, int l, int t, int r, int b, int radius,
                COLORREF fill, COLORREF border) {
    int d = radius * 2;
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBrush = SelectObject(hdc, brush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, l, t, r, b, d, d);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void
draw_card(HDC hdc, int l, int t, int r, int b) {
    /* subtle drop shadow */
    fill_round_rect(hdc, l + 1, t + 2, r + 1, b + 2, 12, RGB(226, 232, 240),
                    RGB(226, 232, 240));
    fill_round_rect(hdc, l, t, r, b, 12, COL_CARD, COL_BORDER);
}

/* Button roles */
enum { BTN_PRIMARY = 1, BTN_SECONDARY = 2, BTN_TAB = 3, BTN_REC = 4 };

static int
button_role(int id, bool *active) {
    *active = false;
    switch (id) {
    case IDC_CONNECT:
    case IDC_PAIR:
    case IDC_WIZ_PAIR:
    case IDC_TOOLS_RUN:
    case IDC_APPWIN_START:
        return BTN_PRIMARY;
    case IDC_QUICK_REC:
        *active = g_recordOn;
        return BTN_REC;
    case IDC_WIZ_TAB_QR:
        *active = (g_wizTab == 0);
        return BTN_TAB;
    case IDC_WIZ_TAB_CODE:
        *active = (g_wizTab == 1);
        return BTN_TAB;
    default:
        return BTN_SECONDARY;
    }
}

void
draw_owner_button(const DRAWITEMSTRUCT *dis) {
    bool active = false;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool disabled = (dis->itemState & (ODS_DISABLED | ODS_GRAYED)) != 0;
    int role = button_role((int) dis->CtlID, &active);

    bool primary = (role == BTN_PRIMARY) || (role == BTN_TAB && active);

    COLORREF fill, border, fg;
    if (disabled) {
        fill = COL_DISABLED_BG;
        border = COL_DISABLED_BG;
        fg = COL_DISABLED_FG;
    } else if (role == BTN_REC && active) {
        fill = pressed ? RGB(185, 28, 28) : COL_DANGER;
        border = fill;
        fg = RGB(255, 255, 255);
    } else if (primary) {
        fill = pressed ? COL_ACCENT_DOWN : COL_ACCENT;
        border = fill;
        fg = RGB(255, 255, 255);
    } else if (role == BTN_REC) {
        fill = pressed ? COL_PRESSED : COL_CARD;
        border = COL_BORDER;
        fg = COL_DANGER;
    } else if (role == BTN_TAB) {
        fill = pressed ? COL_PRESSED : COL_CARD;
        border = COL_BORDER;
        fg = COL_MUTED;
    } else {
        fill = pressed ? COL_PRESSED : COL_CARD;
        border = COL_BORDER;
        fg = COL_TEXT;
    }

    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    /* the parent background shows around rounded corners */
    fill_round_rect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, fill, border);

    wchar_t text[128] = L"";
    GetWindowTextW(dis->hwndItem, text, 128);

    HFONT font = role == BTN_TAB ? g_fontBodyBold : g_fontBody;
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, fg);
    RECT trc = rc;
    if (role == BTN_TAB) {
        trc.bottom -= scaled(1);
    }
    DrawTextW(hdc, text, -1, &trc,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (role == BTN_TAB && active && !disabled) {
        /* accent underline */
        HBRUSH ub = CreateSolidBrush(COL_ACCENT);
        RECT ur = { rc.left + scaled(12), rc.bottom - scaled(3),
                    rc.right - scaled(12), rc.bottom };
        FillRect(hdc, &ur, ub);
        DeleteObject(ub);
    }
    SelectObject(hdc, oldFont);
}
