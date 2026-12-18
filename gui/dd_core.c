/* Core helpers: paths, adb capture, devices, profiles, update check. */
#include "dd_app.h"

HINSTANCE g_hinst;
HWND g_hwnd;
int g_lang = 0;
wchar_t g_exeDir[MAX_PATH];
wchar_t g_droiddeskExe[MAX_PATH];
wchar_t g_adbExe[MAX_PATH];
volatile LONG g_refreshing = 0;
volatile LONG g_checkingUpdate = 0;
wchar_t g_activeSerial[160];
bool g_updateManual = false;
struct device_info g_devices[MAX_DEVICES];
int g_deviceCount = 0;
struct profile g_profiles[MAX_PROFILES];
int g_profileCount = 0;

/* ------------------------------------------------------------------------- */
/* Small helpers                                                             */
/* ------------------------------------------------------------------------- */

void
log_line(const wchar_t *fmt, ...) {
    wchar_t buf[2048];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(buf, 2047, fmt, ap);
    buf[2047] = L'\0';
    va_end(ap);

    HWND hlog = g_hwnd ? GetDlgItem(g_hwnd, IDC_LOG) : NULL;
    if (!hlog) {
        return;
    }
    int len = GetWindowTextLengthW(hlog);
    SendMessageW(hlog, EM_SETSEL, (WPARAM) len, (LPARAM) len);
    wchar_t line[2100];
    _snwprintf(line, 2099, L"%s\r\n", buf);
    line[2099] = L'\0';
    SendMessageW(hlog, EM_REPLACESEL, FALSE, (LPARAM) line);
    SendMessageW(hlog, EM_SCROLLCARET, 0, 0);
}

void
show_error(const wchar_t *text) {
    MessageBoxW(g_hwnd, text, L"DroidDesk", MB_OK | MB_ICONWARNING);
}

void
trim_w(wchar_t *s) {
    size_t len = wcslen(s);
    while (len > 0 && (s[len - 1] == L'\n' || s[len - 1] == L'\r'
                       || s[len - 1] == L' ' || s[len - 1] == L'\t')) {
        s[--len] = L'\0';
    }
    wchar_t *p = s;
    while (*p == L' ' || *p == L'\t') {
        ++p;
    }
    if (p != s) {
        memmove(s, p, (wcslen(p) + 1) * sizeof(wchar_t));
    }
}

const wchar_t *
base_name_w(const wchar_t *path) {
    const wchar_t *slash = wcsrchr(path, L'\\');
    const wchar_t *fslash = wcsrchr(path, L'/');
    if (fslash > slash) {
        slash = fslash;
    }
    return slash ? slash + 1 : path;
}

bool
has_ext_ci(const wchar_t *path, const wchar_t *ext) {
    const wchar_t *dot = wcsrchr(path, L'.');
    return dot && _wcsicmp(dot, ext) == 0;
}

void
create_parent_dirs_w(const wchar_t *file_path) {
    wchar_t tmp[MAX_PATH * 2];
    _snwprintf(tmp, MAX_PATH * 2 - 1, L"%s", file_path);
    tmp[MAX_PATH * 2 - 1] = L'\0';
    for (wchar_t *p = tmp; *p; ++p) {
        if ((*p == L'\\' || *p == L'/') && p != tmp
                && !(p == tmp + 2 && tmp[1] == L':')) {
            wchar_t saved = *p;
            *p = L'\0';
            CreateDirectoryW(tmp, NULL);
            *p = saved;
        }
    }
}

void
timestamp_w(wchar_t *out, size_t n) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    _snwprintf(out, n, L"%04d%02d%02d_%02d%02d%02d", st.wYear, st.wMonth,
               st.wDay, st.wHour, st.wMinute, st.wSecond);
    out[n - 1] = L'\0';
}

wchar_t *
run_capture(const wchar_t *cmdline, DWORD *exitcode_out) {
    SECURITY_ATTRIBUTES sa;
    ZeroMemory(&sa, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = NULL, hWrite = NULL;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
        return NULL;
    }
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE hNul = CreateFileW(L"NUL", GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                              OPEN_EXISTING, 0, NULL);

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;
    si.hStdInput = hNul;

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    wchar_t *cmd = _wcsdup(cmdline);
    BOOL ok = cmd && CreateProcessW(NULL, cmd, NULL, NULL, TRUE,
                                    CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    free(cmd);
    if (hNul != INVALID_HANDLE_VALUE) {
        CloseHandle(hNul);
    }
    CloseHandle(hWrite);
    if (!ok) {
        CloseHandle(hRead);
        return NULL;
    }

    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        CloseHandle(hRead);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return NULL;
    }
    for (;;) {
        if (len + 1024 + 1 > cap) {
            cap *= 2;
            char *nbuf = realloc(buf, cap);
            if (!nbuf) {
                break;
            }
            buf = nbuf;
        }
        DWORD got = 0;
        if (!ReadFile(hRead, buf + len, 1024, &got, NULL) || got == 0) {
            break;
        }
        len += got;
    }
    buf[len] = '\0';
    CloseHandle(hRead);

    DWORD exitcode = 0;
    WaitForSingleObject(pi.hProcess, 60000);
    GetExitCodeProcess(pi.hProcess, &exitcode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (exitcode_out) {
        *exitcode_out = exitcode;
    }

    UINT cp = CP_UTF8;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buf, (int) len,
                            NULL, 0) <= 0) {
        cp = CP_ACP;
    }
    int wlen = MultiByteToWideChar(cp, 0, buf, (int) len, NULL, 0);
    wchar_t *wout = calloc((size_t) (wlen > 0 ? wlen : 0) + 2,
                           sizeof(wchar_t));
    if (wout) {
        if (wlen > 0) {
            MultiByteToWideChar(cp, 0, buf, (int) len, wout, wlen);
        }
        wout[wlen > 0 ? wlen : 0] = L'\0';
    }
    free(buf);
    return wout;
}

/* ------------------------------------------------------------------------- */
/* Paths                                                                     */
/* ------------------------------------------------------------------------- */

void
init_paths(void) {
    GetModuleFileNameW(NULL, g_droiddeskExe, MAX_PATH);
    wchar_t *slash = wcsrchr(g_droiddeskExe, L'\\');
    if (slash) {
        *slash = L'\0';
        wcscpy(g_exeDir, g_droiddeskExe);
        _snwprintf(g_adbExe, MAX_PATH - 1, L"%s\\adb.exe", g_exeDir);
        _snwprintf(g_droiddeskExe, MAX_PATH - 1, L"%s\\droiddesk.exe",
                   g_exeDir);
        g_droiddeskExe[MAX_PATH - 1] = L'\0';
        g_adbExe[MAX_PATH - 1] = L'\0';
    } else {
        wcscpy(g_exeDir, L".");
        wcscpy(g_droiddeskExe, L"droiddesk.exe");
        wcscpy(g_adbExe, L"adb.exe");
    }
}

/* ------------------------------------------------------------------------- */
/* Device refresh                                                            */
/* ------------------------------------------------------------------------- */

static DWORD WINAPI
refresh_thread(LPVOID param) {
    (void) param;
    wchar_t cmd[1024];
    _snwprintf(cmd, 1023, L"\"%s\" devices -l", g_adbExe);
    cmd[1023] = L'\0';
    DWORD ec = 0;
    wchar_t *out = run_capture(cmd, &ec);
    PostMessageW(g_hwnd, WM_APP_DEVICES, 0, (LPARAM) out);
    InterlockedExchange(&g_refreshing, 0);
    return 0;
}

void
start_refresh(void) {
    if (InterlockedCompareExchange(&g_refreshing, 1, 0) != 0) {
        return;
    }
    HANDLE th = CreateThread(NULL, 0, refresh_thread, NULL, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        InterlockedExchange(&g_refreshing, 0);
    }
}

static bool
devices_equal(const struct device_info *a, int ac, const struct device_info *b,
              int bc) {
    if (ac != bc) {
        return false;
    }
    for (int i = 0; i < ac; ++i) {
        if (wcscmp(a[i].serial, b[i].serial) != 0
                || wcscmp(a[i].model, b[i].model) != 0
                || wcscmp(a[i].state, b[i].state) != 0) {
            return false;
        }
    }
    return true;
}

void
update_devices_from_output(const wchar_t *out) {
    struct device_info next[MAX_DEVICES];
    int nextCount = 0;
    ZeroMemory(next, sizeof(next));

    if (out) {
        wchar_t copy[8192];
        _snwprintf(copy, 8191, L"%s", out);
        copy[8191] = L'\0';
        wchar_t *save = NULL;
        for (wchar_t *line = dd_strtok(copy, L"\r\n", &save); line;
             line = dd_strtok(NULL, L"\r\n", &save)) {
            trim_w(line);
            if (!line[0] || wcsstr(line, L"List of devices") == line
                    || wcsstr(line, L"* daemon") == line) {
                continue;
            }
            if (nextCount >= MAX_DEVICES) {
                break;
            }
            struct device_info *d = &next[nextCount];
            wchar_t *ctx = NULL;
            wchar_t *serial = dd_strtok(line, L"\t ", &ctx);
            wchar_t *state = dd_strtok(NULL, L"\t ", &ctx);
            if (!serial || !state) {
                continue;
            }
            _snwprintf(d->serial, 159, L"%s", serial);
            _snwprintf(d->state, 63, L"%s", state);
            wchar_t *tok;
            while ((tok = dd_strtok(NULL, L"\t ", &ctx))) {
                if (wcsncmp(tok, L"model:", 6) == 0) {
                    _snwprintf(d->model, 159, L"%s", tok + 6);
                }
            }
            if (!d->model[0]) {
                _snwprintf(d->model, 159, L"-");
            }
            nextCount++;
        }
    }

    /* If nothing changed, keep the existing list untouched: this avoids
     * flicker and preserves the user's selection on every refresh tick. */
    if (devices_equal(g_devices, g_deviceCount, next, nextCount)) {
        tools_refresh_devices();
        panel_refresh_devices();
        return;
    }

    wchar_t prevSel[160] = L"";
    HWND hlist = g_hwnd ? GetDlgItem(g_hwnd, IDC_LIST) : NULL;
    if (hlist) {
        get_selected_serial(prevSel, 160);
    }

    memcpy(g_devices, next, sizeof(next));
    g_deviceCount = nextCount;

    if (hlist) {
        SendMessageW(hlist, WM_SETREDRAW, FALSE, 0);
        SendMessageW(hlist, LVM_DELETEALLITEMS, 0, 0);
        for (int i = 0; i < g_deviceCount; ++i) {
            LVITEMW item;
            ZeroMemory(&item, sizeof(item));
            item.mask = LVIF_TEXT;
            item.iItem = i;
            item.pszText = g_devices[i].serial;
            SendMessageW(hlist, LVM_INSERTITEMW, 0, (LPARAM) &item);
            item.iSubItem = 1;
            item.pszText = g_devices[i].model;
            SendMessageW(hlist, LVM_SETITEMW, 0, (LPARAM) &item);
            item.iSubItem = 2;
            item.pszText = g_devices[i].state;
            SendMessageW(hlist, LVM_SETITEMW, 0, (LPARAM) &item);
        }

        int selIndex = -1;
        if (prevSel[0]) {
            for (int i = 0; i < g_deviceCount; ++i) {
                if (wcscmp(g_devices[i].serial, prevSel) == 0) {
                    selIndex = i;
                    break;
                }
            }
        }
        if (selIndex < 0 && g_deviceCount > 0) {
            /* Prefer the first ready device, otherwise fall back to row 0. */
            for (int i = 0; i < g_deviceCount; ++i) {
                if (wcscmp(g_devices[i].state, L"device") == 0) {
                    selIndex = i;
                    break;
                }
            }
            if (selIndex < 0) {
                selIndex = 0;
            }
        }
        if (selIndex >= 0) {
            LVITEMW it;
            ZeroMemory(&it, sizeof(it));
            it.mask = LVIF_STATE;
            it.state = LVIS_SELECTED | LVIS_FOCUSED;
            it.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
            SendMessageW(hlist, LVM_SETITEMSTATE, (WPARAM) selIndex,
                         (LPARAM) &it);
            SendMessageW(hlist, LVM_ENSUREVISIBLE, (WPARAM) selIndex, FALSE);
        }
        SendMessageW(hlist, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hlist, NULL, TRUE);
    }

    if (g_hwnd) {
        InvalidateRect(g_hwnd, NULL, FALSE);
    }
    tools_refresh_devices();
    panel_refresh_devices();
}

bool
get_selected_serial(wchar_t *out, size_t n) {
    HWND hlist = GetDlgItem(g_hwnd, IDC_LIST);
    int sel = (int) SendMessageW(hlist, LVM_GETNEXTITEM, (WPARAM) -1,
                                 LVNI_SELECTED);
    if (sel < 0 || sel >= g_deviceCount) {
        out[0] = L'\0';
        return false;
    }
    _snwprintf(out, n - 1, L"%s", g_devices[sel].serial);
    out[n - 1] = L'\0';
    return true;
}

/* ------------------------------------------------------------------------- */
/* Options -> droiddesk.exe command line                                     */
/* ------------------------------------------------------------------------- */

int
combo_sel(int id) {
    HWND h = GetDlgItem(g_hwnd, id);
    return h ? (int) SendMessageW(h, CB_GETCURSEL, 0, 0) : -1;
}

static void
combo_set(int id, int sel) {
    SendMessageW(GetDlgItem(g_hwnd, id), CB_SETCURSEL, (WPARAM) sel, 0);
}

static bool
checked(int id) {
    HWND h = GetDlgItem(g_hwnd, id);
    return h && SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static const wchar_t *g_maxsizes[] = { L"", L"1920", L"1600", L"1280",
                                       L"1024", L"800" };
static const wchar_t *g_fps[] = { L"60", L"120", L"90", L"45", L"30" };
static const wchar_t *g_bitrates[] = { L"8M", L"4M", L"2M", L"16M", L"1M",
                                       L"32M" };

static void
append_w(wchar_t *buf, size_t cap, const wchar_t *fmt, ...) {
    size_t len = wcslen(buf);
    if (len + 1 >= cap) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(buf + len, cap - len - 1, fmt, ap);
    buf[cap - 1] = L'\0';
    va_end(ap);
}

static void
build_args_ex(wchar_t *args, size_t cap, const wchar_t *serial,
              int mode_override, const wchar_t *start_app,
              const wchar_t *title) {
    args[0] = L'\0';
    append_w(args, cap, L"\"%s\"", g_droiddeskExe);
    if (serial && serial[0]) {
        append_w(args, cap, L" -s \"%s\"", serial);
    }
    if (title && title[0]) {
        append_w(args, cap, L" --window-title=\"%s\"", title);
    }

    int mode = mode_override >= 0 ? mode_override : combo_sel(IDC_MODE);
    bool camera = (mode == 2 || mode == 3);

    int maxsize = combo_sel(IDC_MAXSIZE);
    if (maxsize > 0
            && maxsize < (int) (sizeof(g_maxsizes) / sizeof(g_maxsizes[0]))) {
        append_w(args, cap, L" --max-size=%s", g_maxsizes[maxsize]);
    }
    int fps = combo_sel(IDC_FPS);
    if (fps >= 0 && fps < (int) (sizeof(g_fps) / sizeof(g_fps[0]))) {
        if (camera) {
            /* --max-fps only applies to display capture; cameras use
             * --camera-fps. */
            append_w(args, cap, L" --camera-fps=%s", g_fps[fps]);
        } else {
            append_w(args, cap, L" --max-fps=%s", g_fps[fps]);
        }
    }
    int br = combo_sel(IDC_BITRATE);
    if (br >= 0 && br < (int) (sizeof(g_bitrates) / sizeof(g_bitrates[0]))) {
        append_w(args, cap, L" --video-bit-rate=%s", g_bitrates[br]);
    }
    if (!checked(IDC_AUDIO)) {
        append_w(args, cap, L" --no-audio");
    }
    if (checked(IDC_STAYAWAKE)) {
        append_w(args, cap, L" --stay-awake");
    }
    if (checked(IDC_SCREENOFF)) {
        append_w(args, cap, L" --turn-screen-off");
    }
    if (checked(IDC_ONTOP)) {
        append_w(args, cap, L" --always-on-top");
    }
    if (mode == 1) {
        append_w(args, cap, L" --new-display");
        if (start_app && start_app[0]) {
            append_w(args, cap, L" --start-app=\"%s\"", start_app);
        }
    } else if (mode == 2) {
        append_w(args, cap, L" --video-source=camera --camera-facing=front");
    } else if (mode == 3) {
        append_w(args, cap, L" --video-source=camera --camera-facing=back");
    }
    if (checked(IDC_RECORD)) {
        wchar_t path[MAX_PATH] = L"";
        GetDlgItemTextW(g_hwnd, IDC_RECPATH, path, MAX_PATH);
        trim_w(path);
        if (!path[0]) {
            wchar_t ts[32];
            timestamp_w(ts, 32);
            wchar_t profile[MAX_PATH];
            DWORD n = GetEnvironmentVariableW(L"USERPROFILE", profile,
                                              MAX_PATH);
            if (n == 0 || n >= MAX_PATH) {
                wcscpy(profile, L".");
            }
            _snwprintf(path, MAX_PATH - 1,
                       L"%s\\Videos\\DroidDesk\\rec_%s.mp4", profile, ts);
            path[MAX_PATH - 1] = L'\0';
            SetDlgItemTextW(g_hwnd, IDC_RECPATH, path);
            log_line(L"%s %s", tr(S_MSG_RECORD_DEFAULT), path);
        }
        create_parent_dirs_w(path);
        append_w(args, cap, L" --record=\"%s\"", path);
    }
}

void
build_droiddesk_args(wchar_t *args, size_t cap, const wchar_t *serial) {
    build_args_ex(args, cap, serial, -1, NULL, NULL);
}

struct session_param {
    HWND notify;
    HANDLE hRead;
    HANDLE hProc;
};

static void
post_mirror_line(HWND notify, const char *line) {
    if (!line || !line[0]) {
        return;
    }
    int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line, -1,
                                   NULL, 0);
    UINT cp = CP_UTF8;
    if (wlen <= 0) {
        cp = CP_ACP;
        wlen = MultiByteToWideChar(cp, 0, line, -1, NULL, 0);
    }
    if (wlen <= 0) {
        return;
    }
    wchar_t *w = calloc((size_t) wlen + 1, sizeof(wchar_t));
    if (!w) {
        return;
    }
    MultiByteToWideChar(cp, 0, line, -1, w, wlen);
    size_t need = (size_t) wlen + 32;
    wchar_t *out = malloc(need * sizeof(wchar_t));
    if (out) {
        _snwprintf(out, need - 1, L"[mirror] %s", w);
        out[need - 1] = L'\0';
        if (!PostMessageW(notify, WM_APP_LOG, 0, (LPARAM) out)) {
            free(out);
        }
    }
    free(w);
}

static DWORD WINAPI
session_log_thread(LPVOID lp) {
    struct session_param *p = lp;
    char buf[2048];
    char line[2048];
    size_t lineLen = 0;
    DWORD got = 0;
    while (ReadFile(p->hRead, buf, sizeof(buf), &got, NULL) && got > 0) {
        for (DWORD i = 0; i < got; ++i) {
            char c = buf[i];
            if (c == '\r') {
                continue;
            }
            if (c == '\n' || lineLen >= sizeof(line) - 1) {
                line[lineLen] = '\0';
                post_mirror_line(p->notify, line);
                lineLen = 0;
            } else {
                line[lineLen++] = c;
            }
        }
    }
    if (lineLen > 0) {
        line[lineLen] = '\0';
        post_mirror_line(p->notify, line);
    }
    DWORD ec = 0;
    WaitForSingleObject(p->hProc, 5000);
    GetExitCodeProcess(p->hProc, &ec);
    wchar_t msg[128];
    _snwprintf(msg, 127, L"[mirror] session ended (exit %lu)",
               (unsigned long) ec);
    msg[127] = L'\0';
    wchar_t *out = _wcsdup(msg);
    if (out && !PostMessageW(p->notify, WM_APP_LOG, 0, (LPARAM) out)) {
        free(out);
    }
    CloseHandle(p->hRead);
    CloseHandle(p->hProc);
    free(p);
    return 0;
}

static void
launch_session(const wchar_t *args) {
    SECURITY_ATTRIBUTES sa;
    ZeroMemory(&sa, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = NULL, hWrite = NULL;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
        log_line(L"[error] %s", tr(S_MSG_CONNECT_FAILED));
        show_error(tr(S_MSG_CONNECT_FAILED));
        return;
    }
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    /* Do NOT pass STARTF_USESHOWWINDOW/SW_HIDE here: Windows would apply
     * SW_HIDE to the child's first ShowWindow() call, which is the SDL
     * mirror window, leaving the phone screen invisible. CREATE_NO_WINDOW
     * below already hides the console. */
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;

    /* Give the child an inheritable NUL handle for stdin instead of NULL. */
    HANDLE hNul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                              OPEN_EXISTING, 0, NULL);
    if (hNul != INVALID_HANDLE_VALUE) {
        si.hStdInput = hNul;
    } else {
        hNul = NULL;
    }

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    wchar_t *cmd = _wcsdup(args);
    BOOL ok = cmd && CreateProcessW(g_droiddeskExe, cmd, NULL, NULL, TRUE,
                                    CREATE_NO_WINDOW, NULL, g_exeDir, &si,
                                    &pi);
    free(cmd);
    CloseHandle(hWrite);
    if (hNul) {
        CloseHandle(hNul);
    }
    if (!ok) {
        CloseHandle(hRead);
        log_line(L"[error] %s", tr(S_MSG_CONNECT_FAILED));
        show_error(tr(S_MSG_CONNECT_FAILED));
        return;
    }

    log_line(L"> %s", args);
    panel_auto_show();

    struct session_param *sp = calloc(1, sizeof(*sp));
    if (sp) {
        sp->notify = g_hwnd;
        sp->hRead = hRead;
        sp->hProc = pi.hProcess;
        HANDLE th = CreateThread(NULL, 0, session_log_thread, sp, 0, NULL);
        if (th) {
            CloseHandle(th);
            CloseHandle(pi.hThread);
            return;
        }
        free(sp);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(hRead);
}

void
start_connect_with_serial(const wchar_t *serial) {
    if (serial && serial[0]) {
        wcsncpy(g_activeSerial, serial, 159);
        g_activeSerial[159] = L'\0';
    }
    wchar_t args[4096];
    build_droiddesk_args(args, 4096, serial);
    launch_session(args);
}

void
start_app_window(const wchar_t *serial, const wchar_t *pkg,
                  const wchar_t *title) {
    if (!pkg || !pkg[0]) {
        return;
    }
    if (serial && serial[0]) {
        wcsncpy(g_activeSerial, serial, 159);
        g_activeSerial[159] = L'\0';
    }
    wchar_t args[4096];
    build_args_ex(args, 4096, serial, 1, pkg, title);
    launch_session(args);
}

/* ------------------------------------------------------------------------- */
/* Screenshot (raw binary pipe, no cmd.exe redirection)                      */
/* ------------------------------------------------------------------------- */

struct shot_param {
    HWND notify;
    wchar_t serial[160];
    wchar_t path[520];
};

static DWORD WINAPI
screenshot_thread(LPVOID lp) {
    struct shot_param *p = lp;
    struct screenshot_result *res = calloc(1, sizeof(*res));
    if (!res) {
        free(p);
        return 0;
    }
    res->ok = false;
    wcscpy(res->path, p->path);

    SECURITY_ATTRIBUTES sa;
    ZeroMemory(&sa, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE hRead = NULL, hWrite = NULL;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
        if (!PostMessageW(p->notify, WM_APP_SCREENSHOT, 0, (LPARAM) res)) {
            free(res);
        }
        free(p);
        return 0;
    }
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    /* Keep stderr separate from stdout: adb may print daemon-startup notices
     * on stderr, and mixing them into the PNG stream would corrupt the image.
     * stdin is pointed at NUL so adb never waits for console input. */
    HANDLE hNul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                              OPEN_EXISTING, 0, NULL);

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hNul != INVALID_HANDLE_VALUE ? hNul : hWrite;
    si.hStdInput = hNul != INVALID_HANDLE_VALUE ? hNul : NULL;

    wchar_t cmd[1024];
    _snwprintf(cmd, 1023, L"\"%s\" -s \"%s\" exec-out screencap -p",
               g_adbExe, p->serial);
    cmd[1023] = L'\0';

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    wchar_t *cmdcopy = _wcsdup(cmd);
    BOOL ok = cmdcopy && CreateProcessW(NULL, cmdcopy, NULL, NULL, TRUE,
                                        CREATE_NO_WINDOW, NULL, NULL, &si,
                                        &pi);
    free(cmdcopy);
    CloseHandle(hWrite);
    if (hNul != INVALID_HANDLE_VALUE) {
        CloseHandle(hNul);
    }
    if (!ok) {
        CloseHandle(hRead);
        if (!PostMessageW(p->notify, WM_APP_SCREENSHOT, 0, (LPARAM) res)) {
            free(res);
        }
        free(p);
        return 0;
    }

    FILE *f = _wfopen(p->path, L"wb");
    DWORD total = 0;
    unsigned char head[8] = { 0 };
    if (f) {
        char buf[65536];
        DWORD got = 0;
        while (ReadFile(hRead, buf, sizeof(buf), &got, NULL) && got > 0) {
            if (total < 8) {
                DWORD copy = got;
                if (copy > 8 - total) {
                    copy = 8 - total;
                }
                memcpy(head + total, buf, copy);
            }
            fwrite(buf, 1, got, f);
            total += got;
        }
        fclose(f);
    }
    CloseHandle(hRead);

    DWORD ec = 1;
    if (WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0) {
        GetExitCodeProcess(pi.hProcess, &ec);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    bool is_png = total > 8 && head[0] == 0x89 && head[1] == 0x50
                  && head[2] == 0x4E && head[3] == 0x47;
    res->ok = (ec == 0 && is_png);
    if (!res->ok) {
        DeleteFileW(p->path);
        res->path[0] = L'\0';
    }
    if (!PostMessageW(p->notify, WM_APP_SCREENSHOT, 0, (LPARAM) res)) {
        free(res);
    }
    free(p);
    return 0;
}

void
start_screenshot_async(const wchar_t *serial) {
    wchar_t profile[MAX_PATH];
    if (GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH) == 0) {
        wcscpy(profile, L".");
    }
    wchar_t ts[32];
    timestamp_w(ts, 32);
    wchar_t path[MAX_PATH * 2];
    _snwprintf(path, MAX_PATH * 2 - 1,
               L"%s\\Pictures\\DroidDesk\\screenshot_%s.png", profile, ts);
    path[MAX_PATH * 2 - 1] = L'\0';
    create_parent_dirs_w(path);

    struct shot_param *p = calloc(1, sizeof(*p));
    if (!p) {
        return;
    }
    p->notify = g_hwnd;
    _snwprintf(p->serial, 159, L"%s", serial);
    p->serial[159] = L'\0';
    _snwprintf(p->path, 519, L"%s", path);
    p->path[519] = L'\0';
    HANDLE th = CreateThread(NULL, 0, screenshot_thread, p, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(p);
    }
}

/* ------------------------------------------------------------------------- */
/* Settings (%APPDATA%\DroidDesk\settings.ini)                                */
/* ------------------------------------------------------------------------- */

static wchar_t g_lastWifi[160] = L"";

static void
settings_path(wchar_t *out, size_t n) {
    const wchar_t *appdata = _wgetenv(L"APPDATA");
    if (!appdata) {
        appdata = g_exeDir;
    }
    _snwprintf(out, n - 1, L"%s\\DroidDesk\\settings.ini", appdata);
    out[n - 1] = L'\0';
    create_parent_dirs_w(out);
}

void
settings_load(void) {
    g_lastWifi[0] = L'\0';
    wchar_t path[MAX_PATH];
    settings_path(path, MAX_PATH);
    FILE *f = _wfopen(path, L"rb");
    if (!f) {
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r'
                     || line[l - 1] == ' ')) {
            line[--l] = '\0';
        }
        if (strncmp(line, "last_wifi=", 10) == 0) {
            MultiByteToWideChar(CP_UTF8, 0, line + 10, -1, g_lastWifi, 160);
        }
    }
    fclose(f);
}

bool
settings_save(void) {
    wchar_t path[MAX_PATH];
    settings_path(path, MAX_PATH);
    FILE *f = _wfopen(path, L"wb");
    if (!f) {
        return false;
    }
    char u8[640] = "";
    WideCharToMultiByte(CP_UTF8, 0, g_lastWifi, -1, u8, sizeof(u8), NULL,
                        NULL);
    fprintf(f, "last_wifi=%s\n", u8);
    fclose(f);
    return true;
}

void
settings_set_last_wifi(const wchar_t *addr) {
    if (!addr || !addr[0]) {
        return;
    }
    _snwprintf(g_lastWifi, 159, L"%s", addr);
    g_lastWifi[159] = L'\0';
    settings_save();
}

const wchar_t *
settings_last_wifi(void) {
    return g_lastWifi;
}

/* ------------------------------------------------------------------------- */
/* Auto-reconnect (last Wi-Fi endpoint + mDNS _adb-tls-connect discovery)    */
/* ------------------------------------------------------------------------- */

static volatile LONG g_autoReconnect = 0;

static bool
is_connected_serial(const wchar_t *addr) {
    for (int i = 0; i < g_deviceCount; ++i) {
        if (_wcsicmp(g_devices[i].serial, addr) == 0) {
            return true;
        }
    }
    return false;
}

static void
post_async_msg(const wchar_t *text) {
    wchar_t *copy = _wcsdup(text);
    if (copy && !PostMessageW(g_hwnd, WM_APP_LOG, 0, (LPARAM) copy)) {
        free(copy);
    }
}

struct auto_param {
    HWND notify;
    wchar_t lastWifi[160];
};

static DWORD WINAPI
auto_reconnect_thread(LPVOID lp) {
    struct auto_param *ap = lp;
    wchar_t cmd[1024];

    /* 1. Known last Wi-Fi endpoint, only when no device is connected. */
    if (ap->lastWifi[0] && g_deviceCount == 0
            && !is_connected_serial(ap->lastWifi)) {
        _snwprintf(cmd, 1023, L"\"%s\" connect \"%s\"", g_adbExe,
                   ap->lastWifi);
        cmd[1023] = L'\0';
        DWORD ec = 0;
        wchar_t *out = run_capture(cmd, &ec);
        if (out && wcsstr(out, L"connected to")
                && !wcsstr(out, L"already connected")) {
            wchar_t msg[512];
            _snwprintf(msg, 511, tr(S_MSG_AUTO_CONNECTED), ap->lastWifi);
            msg[511] = L'\0';
            post_async_msg(msg);
        }
        free(out);
    }

    /* 2. mDNS-discovered wireless debugging endpoints. */
    _snwprintf(cmd, 1023, L"\"%s\" mdns services", g_adbExe);
    cmd[1023] = L'\0';
    wchar_t *svc = run_capture(cmd, NULL);
    if (svc) {
        wchar_t copy[8192];
        _snwprintf(copy, 8191, L"%s", svc);
        copy[8191] = L'\0';
        free(svc);
        wchar_t *save = NULL;
        for (wchar_t *line = dd_strtok(copy, L"\r\n", &save); line;
             line = dd_strtok(NULL, L"\r\n", &save)) {
            trim_w(line);
            wchar_t *ctx = NULL;
            wchar_t *name = dd_strtok(line, L"\t ", &ctx);
            wchar_t *type = dd_strtok(NULL, L"\t ", &ctx);
            wchar_t *addr = dd_strtok(NULL, L"\t ", &ctx);
            if (!name || !type || !addr
                    || !wcsstr(type, L"_adb-tls-connect._tcp")
                    || !wcschr(addr, L':')) {
                continue;
            }
            if (is_connected_serial(addr)) {
                continue;
            }
            wchar_t addrCopy[160];
            _snwprintf(addrCopy, 159, L"%s", addr);
            addrCopy[159] = L'\0';
            _snwprintf(cmd, 1023, L"\"%s\" connect \"%s\"", g_adbExe,
                       addrCopy);
            cmd[1023] = L'\0';
            DWORD ec = 0;
            wchar_t *out = run_capture(cmd, &ec);
            if (out && wcsstr(out, L"connected to")
                    && !wcsstr(out, L"already connected")) {
                wchar_t msg[512];
                _snwprintf(msg, 511, tr(S_MSG_AUTO_CONNECTED), addrCopy);
                msg[511] = L'\0';
                post_async_msg(msg);
            }
            free(out);
        }
    }

    InterlockedExchange(&g_autoReconnect, 0);
    start_refresh();
    free(ap);
    return 0;
}

void
auto_reconnect_async(void) {
    if (InterlockedCompareExchange(&g_autoReconnect, 1, 0) != 0) {
        return;
    }
    struct auto_param *ap = calloc(1, sizeof(*ap));
    if (!ap) {
        InterlockedExchange(&g_autoReconnect, 0);
        return;
    }
    ap->notify = g_hwnd;
    wcscpy(ap->lastWifi, g_lastWifi);
    HANDLE th = CreateThread(NULL, 0, auto_reconnect_thread, ap, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(ap);
        InterlockedExchange(&g_autoReconnect, 0);
    }
}

/* ------------------------------------------------------------------------- */
/* Profiles (%APPDATA%\DroidDesk\profiles.ini)                               */
/* ------------------------------------------------------------------------- */

static void
profiles_path(wchar_t *out, size_t n) {
    const wchar_t *appdata = _wgetenv(L"APPDATA");
    if (!appdata) {
        appdata = g_exeDir;
    }
    _snwprintf(out, n - 1, L"%s\\DroidDesk\\profiles.ini", appdata);
    out[n - 1] = L'\0';
    create_parent_dirs_w(out);
}

void
profiles_refresh_combo(void) {
    HWND h = GetDlgItem(g_hwnd, IDC_PROFILE);
    if (!h) {
        return;
    }
    SendMessageW(h, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_profileCount; ++i) {
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM) g_profiles[i].name);
    }
    if (g_profileCount > 0) {
        SendMessageW(h, CB_SETCURSEL, 0, 0);
    }
}

void
profiles_load(void) {
    g_profileCount = 0;
    wchar_t path[MAX_PATH];
    profiles_path(path, MAX_PATH);
    FILE *f = _wfopen(path, L"rb");
    if (!f) {
        return;
    }
    char line[2048];
    struct profile *cur = NULL;
    while (fgets(line, sizeof(line), f)) {
        size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r'
                     || line[l - 1] == ' ')) {
            line[--l] = '\0';
        }
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end) {
                *end = '\0';
            }
            if (g_profileCount >= MAX_PROFILES) {
                cur = NULL;
                continue;
            }
            cur = &g_profiles[g_profileCount++];
            ZeroMemory(cur, sizeof(*cur));
            MultiByteToWideChar(CP_UTF8, 0, line + 1, -1, cur->name, 64);
            continue;
        }
        if (!cur) {
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        const char *key = line;
        const char *val = eq + 1;
        if (strcmp(key, "maxsize") == 0) cur->maxsize = atoi(val);
        else if (strcmp(key, "fps") == 0) cur->fps = atoi(val);
        else if (strcmp(key, "bitrate") == 0) cur->bitrate = atoi(val);
        else if (strcmp(key, "mode") == 0) cur->mode = atoi(val);
        else if (strcmp(key, "audio") == 0) cur->audio = atoi(val);
        else if (strcmp(key, "stayawake") == 0) cur->stayawake = atoi(val);
        else if (strcmp(key, "screenoff") == 0) cur->screenoff = atoi(val);
        else if (strcmp(key, "ontop") == 0) cur->ontop = atoi(val);
        else if (strcmp(key, "record") == 0) cur->record = atoi(val);
        else if (strcmp(key, "recpath") == 0) {
            MultiByteToWideChar(CP_UTF8, 0, val, -1, cur->recpath, MAX_PATH);
        }
    }
    fclose(f);
    profiles_refresh_combo();
}

bool
profiles_save(void) {
    wchar_t path[MAX_PATH];
    profiles_path(path, MAX_PATH);
    FILE *f = _wfopen(path, L"wb");
    if (!f) {
        return false;
    }
    for (int i = 0; i < g_profileCount; ++i) {
        struct profile *p = &g_profiles[i];
        char name_u8[256] = "";
        WideCharToMultiByte(CP_UTF8, 0, p->name, -1, name_u8, sizeof(name_u8),
                            NULL, NULL);
        char rp_u8[MAX_PATH * 3] = "";
        WideCharToMultiByte(CP_UTF8, 0, p->recpath, -1, rp_u8, sizeof(rp_u8),
                            NULL, NULL);
        fprintf(f, "[%s]\nmaxsize=%d\nfps=%d\nbitrate=%d\nmode=%d\naudio=%d\n"
                   "stayawake=%d\nscreenoff=%d\nontop=%d\nrecord=%d\n"
                   "recpath=%s\n\n",
                name_u8, p->maxsize, p->fps, p->bitrate, p->mode, p->audio,
                p->stayawake, p->screenoff, p->ontop, p->record, rp_u8);
    }
    fclose(f);
    return true;
}

void
profile_apply(const struct profile *p) {
    combo_set(IDC_MAXSIZE, p->maxsize);
    combo_set(IDC_FPS, p->fps);
    combo_set(IDC_BITRATE, p->bitrate);
    combo_set(IDC_MODE, p->mode);
    SendMessageW(GetDlgItem(g_hwnd, IDC_AUDIO), BM_SETCHECK,
                 p->audio ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(g_hwnd, IDC_STAYAWAKE), BM_SETCHECK,
                 p->stayawake ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(g_hwnd, IDC_SCREENOFF), BM_SETCHECK,
                 p->screenoff ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(g_hwnd, IDC_ONTOP), BM_SETCHECK,
                 p->ontop ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(g_hwnd, IDC_RECORD), BM_SETCHECK,
                 p->record ? BST_CHECKED : BST_UNCHECKED, 0);
    SetDlgItemTextW(g_hwnd, IDC_RECPATH, p->recpath);
}

void
profile_capture(struct profile *p) {
    p->maxsize = combo_sel(IDC_MAXSIZE);
    if (p->maxsize < 0) p->maxsize = 0;
    p->fps = combo_sel(IDC_FPS);
    if (p->fps < 0) p->fps = 0;
    p->bitrate = combo_sel(IDC_BITRATE);
    if (p->bitrate < 0) p->bitrate = 0;
    p->mode = combo_sel(IDC_MODE);
    if (p->mode < 0) p->mode = 0;
    p->audio = checked(IDC_AUDIO) ? 1 : 0;
    p->stayawake = checked(IDC_STAYAWAKE) ? 1 : 0;
    p->screenoff = checked(IDC_SCREENOFF) ? 1 : 0;
    p->ontop = checked(IDC_ONTOP) ? 1 : 0;
    p->record = checked(IDC_RECORD) ? 1 : 0;
    GetDlgItemTextW(g_hwnd, IDC_RECPATH, p->recpath, MAX_PATH);
}

/* ------------------------------------------------------------------------- */
/* Update check (GitHub releases API over WinHTTP)                           */
/* ------------------------------------------------------------------------- */

static DWORD WINAPI
update_thread(LPVOID param) {
    (void) param;
    struct update_result *res = calloc(1, sizeof(*res));
    if (!res) {
        InterlockedExchange(&g_checkingUpdate, 0);
        return 0;
    }
    res->status = -1;

    HINTERNET hSession = WinHttpOpen(L"DroidDesk-Updater",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (hSession) {
        HINTERNET hConnect = WinHttpConnect(hSession, L"api.github.com",
                                            INTERNET_DEFAULT_HTTPS_PORT, 0);
        wchar_t path[512];
        _snwprintf(path, 511, L"/repos/%s/releases/latest", DROIDDESK_REPO);
        path[511] = L'\0';
        if (hConnect) {
            HINTERNET hRequest = WinHttpOpenRequest(
                hConnect, L"GET", path, NULL, WINHTTP_NO_REFERER,
                WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
            if (hRequest) {
                WinHttpAddRequestHeaders(
                    hRequest,
                    L"Accept: application/vnd.github+json\r\n"
                    L"User-Agent: DroidDesk\r\n",
                    (DWORD) -1,
                    WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
                WinHttpSetTimeouts(hRequest, 8000, 8000, 8000, 8000);
                if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS,
                                       0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
                        && WinHttpReceiveResponse(hRequest, NULL)) {
                    DWORD status = 0, sz = sizeof(status);
                    WinHttpQueryHeaders(
                        hRequest,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz,
                        WINHTTP_NO_HEADER_INDEX);
                    if (status == 200) {
                        char *body = malloc(65536);
                        size_t len = 0;
                        if (body) {
                            for (;;) {
                                DWORD avail = 0;
                                if (!WinHttpQueryDataAvailable(hRequest,
                                                               &avail)
                                        || avail == 0
                                        || len + avail >= 65000) {
                                    break;
                                }
                                DWORD got = 0;
                                DWORD want = avail < 4096 ? avail : 4096;
                                if (!WinHttpReadData(hRequest, body + len,
                                                     want, &got)
                                        || got == 0) {
                                    break;
                                }
                                len += got;
                            }
                            body[len] = '\0';
                            char *p = strstr(body, "\"tag_name\"");
                            if (p) {
                                p = strchr(p + 10, '"');
                                if (p) {
                                    char *e = strchr(p + 1, '"');
                                    if (e) {
                                        *e = '\0';
                                        char *tag = p + 1;
                                        if (*tag == 'v' || *tag == 'V') {
                                            ++tag;
                                        }
                                        MultiByteToWideChar(CP_UTF8, 0, tag,
                                                            -1, res->version,
                                                            64);
                                    }
                                }
                            }
                            free(body);
                        }
                        if (res->version[0]) {
                            int cur[4] = { 0 }, latest[4] = { 0 };
                            swscanf(DROIDDESK_GUI_VERSION, L"%d.%d.%d.%d",
                                    &cur[0], &cur[1], &cur[2], &cur[3]);
                            swscanf(res->version, L"%d.%d.%d.%d",
                                    &latest[0], &latest[1], &latest[2],
                                    &latest[3]);
                            int cmp = 0;
                            for (int i = 0; i < 4; ++i) {
                                if (latest[i] != cur[i]) {
                                    cmp = latest[i] > cur[i] ? 1 : -1;
                                    break;
                                }
                            }
                            res->status = cmp > 0 ? 2 : 1;
                        }
                    }
                }
                WinHttpCloseHandle(hRequest);
            }
            WinHttpCloseHandle(hConnect);
        }
        WinHttpCloseHandle(hSession);
    }

    InterlockedExchange(&g_checkingUpdate, 0);
    if (!PostMessageW(g_hwnd, WM_APP_UPDATE, 0, (LPARAM) res)) {
        free(res);
    }
    return 0;
}

void
start_update_check(bool manual) {
    if (InterlockedCompareExchange(&g_checkingUpdate, 1, 0) != 0) {
        if (manual) {
            log_line(L"%s", tr(S_MSG_UPDATE_CHECKING));
        }
        return;
    }
    g_updateManual = manual;
    if (manual) {
        log_line(L"%s", tr(S_MSG_UPDATE_CHECKING));
    }
    HANDLE th = CreateThread(NULL, 0, update_thread, NULL, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        InterlockedExchange(&g_checkingUpdate, 0);
    }
}
