/* Shared declarations for the DroidDesk Win32 GUI launcher. */
#ifndef DD_APP_H
#define DD_APP_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <winhttp.h>
#include <uxtheme.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* Portable wcstok with an explicit context pointer (C11/MSVC semantics).
 * Some MinGW-w64 releases only expose the two-argument C wcstok, so avoid it. */
static inline wchar_t *dd_strtok(wchar_t *str, const wchar_t *delim,
                                 wchar_t **ctx) {
    if (!ctx) {
        return NULL;
    }
    wchar_t *s = str ? str : *ctx;
    if (!s) {
        return NULL;
    }
    s += wcsspn(s, delim);
    if (*s == L'\0') {
        *ctx = NULL;
        return NULL;
    }
    wchar_t *end = s + wcscspn(s, delim);
    if (*end == L'\0') {
        *ctx = NULL;
    } else {
        *end = L'\0';
        *ctx = end + 1;
    }
    return s;
}

#ifndef DROIDDESK_GUI_VERSION
#define DROIDDESK_GUI_VERSION L"1.0.0"
#endif
#ifndef DROIDDESK_REPO
#define DROIDDESK_REPO L"mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device"
#endif

#define APP_CLASS L"DroidDeskGuiWindow"
#define WIZ_CLASS L"DroidDeskPairWizard"

#define WINDOW_W 1060
#define WINDOW_H 680
/* Smallest usable client size for the responsive main layout. */
#define MAIN_MIN_W 860
#define MAIN_MIN_H 560
#define WIZ_W 560
#define WIZ_H 600
#define TOOLS_CLASS L"DroidDeskTools"
#define TOOLS_W 880
#define TOOLS_H 620
#define APPWIN_CLASS L"DroidDeskAppPicker"
#define PANEL_CLASS L"DroidDeskControlPanel"
#define PANEL_W 236
#define PANEL_W_COLLAPSED 54
#define PANEL_H 568

#define MAX_DEVICES 64
#define MAX_PROFILES 64

/* Window messages posted by worker threads */
#define WM_APP_DEVICES   (WM_APP + 1)
#define WM_APP_LOG       (WM_APP + 2)
#define WM_APP_TRAY      (WM_APP + 3)
#define WM_APP_UPDATE    (WM_APP + 4)
#define WM_APP_QR        (WM_APP + 5)
#define WM_APP_PAIR_DONE (WM_APP + 6)
#define WM_APP_DISCOVER  (WM_APP + 7)
#define WM_APP_TOOLS_OUT (WM_APP + 8)
#define WM_APP_APPS      (WM_APP + 9)
#define WM_APP_SCREENSHOT (WM_APP + 10)
#define WM_APP_PANEL_STATUS (WM_APP + 11)

#define QR_MAX 57
struct qr_matrix {
    int size;
    unsigned char dark[QR_MAX * QR_MAX];
};

/* Palette */
#define COL_BG           RGB(241, 245, 249)
#define COL_CARD         RGB(255, 255, 255)
#define COL_BORDER       RGB(226, 232, 240)
#define COL_TEXT         RGB(15, 23, 42)
#define COL_MUTED        RGB(100, 116, 139)
#define COL_ACCENT       RGB(37, 99, 235)
#define COL_ACCENT_HOVER RGB(29, 78, 216)
#define COL_ACCENT_DOWN  RGB(30, 64, 175)
#define COL_SURFACE      RGB(248, 250, 252)
#define COL_PRESSED      RGB(226, 232, 240)
#define COL_DANGER       RGB(220, 38, 38)
#define COL_SUCCESS      RGB(22, 163, 74)
#define COL_DISABLED_BG  RGB(203, 213, 225)
#define COL_DISABLED_FG  RGB(241, 245, 249)

/* Control IDs */
enum {
    IDC_LANG = 100,
    IDC_UPDATE,
    IDC_LIST,
    IDC_REFRESH,
    IDC_CONNECT,
    IDC_CONNECT_ALL,
    IDC_PAIR,
    IDC_WIFI_EDIT,
    IDC_WIFI_CONNECT,
    IDC_MODE,
    IDC_MAXSIZE,
    IDC_FPS,
    IDC_BITRATE,
    IDC_AUDIO,
    IDC_STAYAWAKE,
    IDC_SCREENOFF,
    IDC_ONTOP,
    IDC_RECORD,
    IDC_RECPATH,
    IDC_BROWSE,
    IDC_PROFILE,
    IDC_SAVE_PROFILE,
    IDC_DEL_PROFILE,
    IDC_LOG,
    IDC_SCREENSHOT,
    IDC_EXIT,
    /* labels inside cards (not painted titles) */
    IDC_LBL_MODE,
    IDC_LBL_MAXSIZE,
    IDC_LBL_FPS,
    IDC_LBL_BITRATE,
    IDC_LBL_WIFI,
    IDC_LBL_HINT,
    IDC_LBL_PROFILE_HINT,

    /* New main-window actions */
    IDC_APPWIN,
    IDC_TOOLS,
    IDC_PRESET_SCREEN,
    IDC_PRESET_VIRTUAL,
    IDC_PRESET_CAM_FRONT,
    IDC_PRESET_CAM_BACK,
    IDC_QUICK_REC,
    IDC_LBL_PRESET,
    IDC_CONTROL_PANEL,

    /* Pairing wizard */
    IDC_WIZ_TAB_QR = 300,
    IDC_WIZ_TAB_CODE,
    IDC_WIZ_QR_RESTART,
    IDC_WIZ_ADDR,
    IDC_WIZ_CODE,
    IDC_WIZ_PAIR,
    IDC_WIZ_DISCOVER,
    IDC_WIZ_DISCOVER_REFRESH,
    IDC_WIZ_CLOSE,
    IDC_WIZ_LBL_QR_INSTR,
    IDC_WIZ_LBL_CODE_INSTR,
    IDC_WIZ_LBL_ADDR,
    IDC_WIZ_LBL_CODE,
    IDC_WIZ_LBL_DISCOVERED,
    IDC_WIZ_LBL_HINT,

    /* Phone Tools window */
    IDC_TOOLS_DEVICE = 500,
    IDC_TOOLS_DEV_LBL,
    IDC_TOOLS_SEND_LBL,
    IDC_TOOLS_CMD_LBL,
    IDC_TOOLS_INFO,
    IDC_TOOLS_BATTERY,
    IDC_TOOLS_NETWORK,
    IDC_TOOLS_NOTIF,
    IDC_TOOLS_APPS,
    IDC_TOOLS_COPY,
    IDC_TOOLS_CLEAR,
    IDC_TOOLS_SEND_EDIT,
    IDC_TOOLS_SEND,
    IDC_TOOLS_CMD_EDIT,
    IDC_TOOLS_RUN,
    IDC_TOOLS_ALL,
    IDC_TOOLS_OUT,
    IDC_TOOLS_CLOSE,

    /* App Window picker */
    IDC_APPWIN_FILTER = 600,
    IDC_APPWIN_LIST,
    IDC_APPWIN_START,
    IDC_APPWIN_CLOSE,
    IDC_APPWIN_SYSTEM,
    IDC_APPWIN_STATUS,
    IDC_APPWIN_HINT,

    /* Phone Control Panel (vertical sidebar) */
    IDC_PANEL_COLLAPSE = 700,
    IDC_PANEL_CLOSE,
    IDC_PANEL_DEVICE,
    IDC_PANEL_VOL_DOWN,
    IDC_PANEL_VOL_UP,
    IDC_PANEL_POWER,
    IDC_PANEL_BACK,
    IDC_PANEL_HOME,
    IDC_PANEL_RECENTS,
    IDC_PANEL_ROTATE,
    IDC_PANEL_DPI_DOWN,
    IDC_PANEL_DPI_UP,
    IDC_PANEL_SCREENSHOT,
    IDC_PANEL_RECORD,
    IDC_PANEL_PASTE,
    IDC_PANEL_WAKE,
    IDC_PANEL_SLEEP,
    IDC_PANEL_LOCK,
    IDC_PANEL_UNLOCK,
    IDC_PANEL_PUSH,
    IDC_PANEL_STATUS,
};

/* String IDs */
enum {
    S_TITLE = 0,
    S_HEAD_SUB,
    S_DEVICES,
    S_OPTIONS,
    S_PROFILES,
    S_LOGS,
    S_REFRESH,
    S_CONNECT,
    S_CONNECT_ALL,
    S_PAIR,
    S_WIFI_LABEL,
    S_CONNECT_WIFI,
    S_MODE,
    S_MAXSIZE,
    S_FPS,
    S_BITRATE,
    S_AUDIO,
    S_STAYAWAKE,
    S_SCREENOFF,
    S_ONTOP,
    S_RECORD,
    S_BROWSE,
    S_HINT,
    S_SAVE,
    S_DELETE,
    S_PROFILE_HINT,
    S_SCREENSHOT,
    S_UPDATE,
    S_EXIT,
    S_LANG_BTN,
    S_COL_DEVICE,
    S_COL_MODEL,
    S_COL_STATE,
    S_MODE_SCREEN,
    S_MODE_VIRTUAL,
    S_MODE_CAM_FRONT,
    S_MODE_CAM_BACK,
    S_NATIVE,
    S_STATUS_READY,
    S_FOUND_DEVICES,
    S_MSG_SELECT_DEVICE,
    S_MSG_NO_DEVICE,
    S_MSG_PAIR_PROMPT,
    S_MSG_PAIR_CODE,
    S_MSG_PAIR_DONE,
    S_MSG_WIFI_PROMPT,
    S_MSG_PROFILE_NAME,
    S_MSG_PROFILE_SAVED,
    S_MSG_PROFILE_DELETED,
    S_MSG_UP_TO_DATE,
    S_MSG_UPDATE_FOUND,
    S_MSG_UPDATE_ERROR,
    S_MSG_UPDATE_CHECKING,
    S_MSG_UPDATE_AVAIL_LOG,
    S_MSG_SCREENSHOT_SAVED,
    S_MSG_RECORD_DEFAULT,
    S_MSG_DROP_NEED_DEVICE,
    S_MSG_CONNECT_FAILED,
    S_MSG_CONNECTED,
    S_MSG_PROFILE_APPLIED,
    S_APPWIN,
    S_TOOLS,
    S_PRESET_LABEL,
    S_PRESET_SCREEN,
    S_PRESET_VIRTUAL,
    S_PRESET_CAM_FRONT,
    S_PRESET_CAM_BACK,
    S_QUICK_REC_OFF,
    S_QUICK_REC_ON,
    S_MSG_REC_ARMED,
    S_MSG_REC_DISARMED,
    S_MSG_SCREENSHOT_WAIT,
    S_MSG_SCREENSHOT_FAIL,
    S_MSG_DROP_PUSHED,
    S_MSG_LAST_WIFI_SAVED,
    S_MSG_AUTO_CONNECTED,
    S_MSG_CAMERA_FPS,
    S_APPWIN_TITLE,
    S_APPWIN_SUB,
    S_APPWIN_FILTER,
    S_APPWIN_START,
    S_APPWIN_LOADING,
    S_APPWIN_NONE,
    S_APPWIN_NO_PKG,
    S_TOOLS_TITLE,
    S_TOOLS_SUB,
    S_TOOLS_DEVICE,
    S_TOOLS_INFO,
    S_TOOLS_BATTERY,
    S_TOOLS_NETWORK,
    S_TOOLS_NOTIF,
    S_TOOLS_APPS,
    S_TOOLS_COPY,
    S_TOOLS_COPIED,
    S_TOOLS_CLEAR,
    S_TOOLS_SEND,
    S_TOOLS_CMD,
    S_TOOLS_RUN,
    S_TOOLS_ALL,
    S_TOOLS_OUT,
    S_TOOLS_CLOSE,
    S_TOOLS_NO_DEVICE,
    S_TOOLS_RUNNING,
    S_TOOLS_SENT,
    S_TOOLS_TEXT_LBL,
    S_APPWIN_SYSTEM,
    S_APPWIN_COUNT,
    S_APPWIN_HINT,
    S_APPWIN_LAUNCHING,
    S_APPWIN_COL_APP,
    S_APPWIN_COL_PKG,

    /* pairing wizard */
    S_PAIR_TITLE,
    S_PAIR_SUB,
    S_TAB_QR,
    S_TAB_CODE,
    S_QR_INSTR,
    S_QR_STARTING,
    S_QR_WAITING,
    S_QR_SUCCESS,
    S_QR_FAILED,
    S_QR_RESTART,
    S_QR_ERR_START,
    S_CODE_INSTR,
    S_CODE_ADDR,
    S_CODE_DIGITS,
    S_CODE_PAIR,
    S_DISCOVERED,
    S_DISCOVER_REFRESH,
    S_NO_DISCOVERED,
    S_CODE_HINT,
    S_PAIRING,
    S_PAIR_OK,
    S_PAIR_FAIL,
    S_CODE_INVALID,
    S_CLOSE,

    /* Phone Control Panel */
    S_PANEL_TITLE,
    S_PANEL_MAIN_BTN,
    S_PANEL_COLLAPSE,
    S_PANEL_EXPAND,
    S_PANEL_CLOSE,
    S_PANEL_READY,
    S_PANEL_NO_DEVICE,
    S_PANEL_DEVICE,
    S_PANEL_VOL_DOWN,
    S_PANEL_VOL_UP,
    S_PANEL_POWER,
    S_PANEL_BACK,
    S_PANEL_HOME,
    S_PANEL_RECENTS,
    S_PANEL_ROTATE,
    S_PANEL_DPI_DOWN,
    S_PANEL_DPI_UP,
    S_PANEL_SCREENSHOT,
    S_PANEL_RECORD,
    S_PANEL_STOP_REC,
    S_PANEL_PASTE,
    S_PANEL_PUSH,
    S_PANEL_WAKE,
    S_PANEL_SLEEP,
    S_PANEL_LOCK,
    S_PANEL_UNLOCK,
    S_PANEL_NO_CLIP,
    S_PANEL_WORKING,
    S_PANEL_REC_STARTED,
    S_PANEL_REC_STOPPED,
    S_PANEL_ACTION_FAILED,
    S_PANEL_SEC_MEDIA,
    S_PANEL_SEC_NAV,
    S_PANEL_SEC_SCREEN,
    S_PANEL_SEC_POWER,
    S_PANEL_SEC_FILES,
    S_COUNT
};

struct device_info {
    wchar_t serial[160];
    wchar_t model[160];
    wchar_t state[64];
};

struct profile {
    wchar_t name[64];
    int maxsize;
    int fps;
    int bitrate;
    int mode;
    int audio;
    int stayawake;
    int screenoff;
    int ontop;
    int record;
    wchar_t recpath[MAX_PATH];
};

/* Globals owned by dd_core.c */
extern HINSTANCE g_hinst;
extern HWND g_hwnd;
extern int g_lang;
extern wchar_t g_exeDir[MAX_PATH];
extern wchar_t g_droiddeskExe[MAX_PATH];
extern wchar_t g_adbExe[MAX_PATH];
extern volatile LONG g_refreshing;
extern volatile LONG g_checkingUpdate;
extern bool g_updateManual;
extern bool g_recordOn;
extern HWND g_toolsWnd;
extern wchar_t g_activeSerial[160];
extern struct device_info g_devices[MAX_DEVICES];
extern int g_deviceCount;
extern struct profile g_profiles[MAX_PROFILES];
extern int g_profileCount;

/* Fonts & brushes owned by dd_theme.c */
extern HFONT g_fontBody;
extern HFONT g_fontBodyBold;
extern HFONT g_fontSmall;
extern HFONT g_fontSmallBold;
extern HFONT g_fontTitle;
extern HFONT g_fontHeading;
extern HFONT g_fontSection;
extern HBRUSH g_brushWhite;
extern HBRUSH g_brushBg;

struct update_result {
    int status; /* -1 error, 1 up-to-date, 2 update available */
    wchar_t version[64];
};

struct screenshot_result {
    bool ok;
    wchar_t path[560];
};

/* Settings (%APPDATA%\DroidDesk\settings.ini) */
void settings_load(void);
bool settings_save(void);
void settings_set_last_wifi(const wchar_t *addr);
const wchar_t *settings_last_wifi(void);

/* dd_qr.c */
void qr_start(HWND notify);
void qr_stop(void);
bool qr_running(void);

/* dd_pair.c */
extern int g_wizTab; /* 0 = QR, 1 = pairing code */

/* dd_strings.c */
const wchar_t *tr(int id);

/* dd_theme.c */
void theme_init_fonts(void);
void theme_free_fonts(void);
void fill_round_rect(HDC hdc, int l, int t, int r, int b, int radius,
                     COLORREF fill, COLORREF border);
void draw_card(HDC hdc, int l, int t, int r, int b);
void draw_owner_button(const DRAWITEMSTRUCT *dis);
void set_font(HWND ctl, HFONT font);

/* dd_core.c */
void log_line(const wchar_t *fmt, ...);
void show_error(const wchar_t *text);
wchar_t *run_capture(const wchar_t *cmdline, DWORD *exitcode_out);
void trim_w(wchar_t *s);
const wchar_t *base_name_w(const wchar_t *path);
bool has_ext_ci(const wchar_t *path, const wchar_t *ext);
void create_parent_dirs_w(const wchar_t *file_path);
void timestamp_w(wchar_t *out, size_t n);
void init_paths(void);
void start_refresh(void);
void update_devices_from_output(const wchar_t *out);
bool get_selected_serial(wchar_t *out, size_t n);
void start_connect_with_serial(const wchar_t *serial);
void start_app_window(const wchar_t *serial, const wchar_t *pkg,
                      const wchar_t *title);
void start_screenshot_async(const wchar_t *serial);
void auto_reconnect_async(void);
void build_droiddesk_args(wchar_t *args, size_t cap, const wchar_t *serial);
void start_update_check(bool manual);
void profiles_load(void);
bool profiles_save(void);
void profiles_refresh_combo(void);
void profile_apply(const struct profile *p);
void profile_capture(struct profile *p);
int combo_sel(int id);

/* dd_pair.c */
void open_pair_wizard(HWND owner);

/* dd_tools.c */
void open_tools_window(HWND owner);
void tools_refresh_devices(void);
void tools_reapply_language(void);

/* dd_panel.c */
void open_control_panel(HWND owner);
void panel_auto_show(void);
void panel_refresh_devices(void);
void panel_reapply_language(void);
bool panel_is_open(void);

/* dd_appwin.c */
void open_app_window(HWND owner, const wchar_t *serial);
void appwin_reapply_language(void);

#endif /* DD_APP_H */
