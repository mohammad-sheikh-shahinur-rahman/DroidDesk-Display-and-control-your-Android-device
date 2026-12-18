/* Streaming `adb pair --qr`: runs the process hidden, parses the ANSI
 * half-block QR rendering into a dark-module bitmap for the wizard. */
#include "dd_app.h"

#define QR_MAX 57

struct qr_build {
    int width;
    int rows;
    unsigned char rowdata[QR_MAX][QR_MAX];
};

static HANDLE g_qrProcess = NULL;
static HANDLE g_qrThread = NULL;
static HANDLE g_qrRead = NULL;
static volatile LONG g_qrStop = 0;
static volatile LONG g_qrRunning = 0;
static HWND g_qrNotify = NULL;

static void
post_status(const char *utf8) {
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    wchar_t *w = calloc((size_t) n + 1, sizeof(wchar_t));
    if (!w) {
        return;
    }
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, n);
    if (!PostMessageW(g_qrNotify, WM_APP_QR, 0, (LPARAM) w)) {
        free(w);
    }
}

static void
emit_matrix(struct qr_build *b, HWND notify) {
    if (b->width <= 0) {
        return;
    }
    int size = b->width;
    if (size > QR_MAX) {
        size = QR_MAX;
    }
    if (b->rows < size) {
        return;
    }
    struct qr_matrix *m = calloc(1, sizeof(*m));
    if (!m) {
        return;
    }
    m->size = size;
    for (int r = 0; r < size; ++r) {
        memcpy(&m->dark[r * size], &b->rowdata[r][0], (size_t) size);
    }
    if (!PostMessageW(notify, WM_APP_QR, 1, (LPARAM) m)) {
        free(m);
    }
    b->width = 0;
    b->rows = 0;
}

static void
handle_qr_line(struct qr_build *b, const char *start, const char *end,
               HWND notify) {
    /* start points just after the ESC[97;40m prefix, end at ESC[0m or NUL */
    unsigned char top[QR_MAX];
    unsigned char bot[QR_MAX];
    int cols = 0;

    const unsigned char *p = (const unsigned char *) start;
    const unsigned char *e = (const unsigned char *) end;
    while (p < e && cols < QR_MAX) {
        unsigned char c = *p;
        unsigned char t, btm;
        if (c == ' ') {
            t = 1;
            btm = 1;
            p++;
        } else if (c == 0xE2 && p + 2 < e && p[1] == 0x96
                   && (p[2] == 0x88 || p[2] == 0x80 || p[2] == 0x84)) {
            if (p[2] == 0x88) {       /* full block: light top, light bottom */
                t = 0;
                btm = 0;
            } else if (p[2] == 0x80) { /* upper half: light top, dark bottom */
                t = 0;
                btm = 1;
            } else {                   /* lower half: dark top, light bottom */
                t = 1;
                btm = 0;
            }
            p += 3;
        } else if (c == 0x1B) {
            break;
        } else {
            p++;
            continue;
        }
        top[cols] = t;
        bot[cols] = btm;
        cols++;
    }
    if (cols == 0) {
        return;
    }
    if (b->width == 0) {
        b->width = cols;
    }
    if (cols != b->width || b->rows + 2 > QR_MAX) {
        return;
    }
    memcpy(&b->rowdata[b->rows][0], top, (size_t) cols);
    b->rows++;
    memcpy(&b->rowdata[b->rows][0], bot, (size_t) cols);
    b->rows++;

    if (b->rows >= b->width) {
        emit_matrix(b, notify);
    }
}

static void
handle_line(struct qr_build *b, char *line, HWND notify) {
    size_t len = strlen(line);
    while (len && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[--len] = '\0';
    }
    char *mark = strstr(line, "\x1b[97;40m");
    if (mark) {
        char *start = mark + 8;
        char *end = strstr(start, "\x1b[0m");
        if (!end) {
            end = start + strlen(start);
        }
        handle_qr_line(b, start, end, notify);
        return;
    }

    if (!line[0] || strstr(line, "Scan QR code to pair device")
            || strstr(line, "Having trouble?")
            || strstr(line, "* daemon")) {
        return;
    }
    /* strip any stray ANSI escape sequences */
    char clean[512];
    size_t o = 0;
    for (size_t i = 0; line[i] && o + 1 < sizeof(clean); ) {
        if (line[i] == 0x1B) {
            ++i;
            if (line[i] == '[') {
                ++i;
                while (line[i] && !(line[i] >= '@' && line[i] <= '~')) {
                    ++i;
                }
                if (line[i]) {
                    ++i;
                }
            }
        } else {
            clean[o++] = line[i++];
        }
    }
    clean[o] = '\0';
    if (clean[0]) {
        post_status(clean);
    }
}

static DWORD WINAPI
qr_thread(LPVOID param) {
    (void) param;
    struct qr_build *b = calloc(1, sizeof(*b));
    char line[1024];
    size_t len = 0;
    char chunk[512];

    for (;;) {
        DWORD got = 0;
        if (!ReadFile(g_qrRead, chunk, sizeof(chunk), &got, NULL) || got == 0) {
            break;
        }
        for (DWORD i = 0; i < got; ++i) {
            char c = chunk[i];
            if (c == '\n') {
                line[len] = '\0';
                if (b) {
                    handle_line(b, line, g_qrNotify);
                }
                len = 0;
            } else if (len + 1 < sizeof(line)) {
                line[len++] = c;
            }
        }
    }
    if (len > 0 && b) {
        line[len] = '\0';
        handle_line(b, line, g_qrNotify);
    }
    if (b) {
        emit_matrix(b, g_qrNotify);
        free(b);
    }
    CloseHandle(g_qrRead);
    g_qrRead = NULL;

    if (!g_qrStop) {
        DWORD ec = 1;
        if (WaitForSingleObject(g_qrProcess, 5000) == WAIT_OBJECT_0) {
            GetExitCodeProcess(g_qrProcess, &ec);
        }
        PostMessageW(g_qrNotify, WM_APP_QR, 2, (LPARAM) ec);
    }
    return 0;
}

static BOOL
spawn_qr(HANDLE hWrite, HANDLE hNul, PROCESS_INFORMATION *pi) {
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;
    si.hStdInput = (hNul != INVALID_HANDLE_VALUE) ? hNul : hWrite;

    const wchar_t *cwd = g_exeDir[0] ? g_exeDir : NULL;
    const wchar_t *apps[4] = { g_adbExe, NULL, g_adbExe, NULL };
    const wchar_t *dirs[4] = { cwd, cwd, NULL, NULL };
    DWORD lastErr = 0;
    for (int i = 0; i < 4; ++i) {
        if (i == 1 && !g_adbExe[0]) {
            continue;
        }
        wchar_t cmd[1024];
        _snwprintf(cmd, 1023, L"\"%s\" pair --qr", g_adbExe);
        cmd[1023] = L'\0';
        ZeroMemory(pi, sizeof(*pi));
        SetLastError(0);
        if (CreateProcessW(apps[i], cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                           NULL, dirs[i], &si, pi)) {
            return TRUE;
        }
        lastErr = GetLastError();
    }
    log_line(L"[pair] could not start adb pair --qr (error %lu)",
             (unsigned long) lastErr);
    return FALSE;
}

void
qr_start(HWND notify) {
    qr_stop();
    InterlockedExchange(&g_qrStop, 0);
    g_qrNotify = notify;

    SECURITY_ATTRIBUTES sa;
    ZeroMemory(&sa, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = NULL, hWrite = NULL;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
        PostMessageW(notify, WM_APP_QR, 3, 0);
        return;
    }
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE hNul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                              OPEN_EXISTING, 0, NULL);

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    BOOL ok = spawn_qr(hWrite, hNul, &pi);
    CloseHandle(hWrite);
    if (hNul != INVALID_HANDLE_VALUE) {
        CloseHandle(hNul);
    }
    if (!ok) {
        CloseHandle(hRead);
        PostMessageW(notify, WM_APP_QR, 3, 0);
        return;
    }
    CloseHandle(pi.hThread);

    g_qrRead = hRead;
    g_qrProcess = pi.hProcess;
    g_qrThread = CreateThread(NULL, 0, qr_thread, NULL, 0, NULL);
    if (!g_qrThread) {
        TerminateProcess(g_qrProcess, 1);
        CloseHandle(g_qrProcess);
        g_qrProcess = NULL;
        CloseHandle(hRead);
        g_qrRead = NULL;
        PostMessageW(notify, WM_APP_QR, 3, 0);
        return;
    }
    InterlockedExchange(&g_qrRunning, 1);
}

void
qr_stop(void) {
    if (!InterlockedCompareExchange(&g_qrRunning, 1, 1)) {
        g_qrNotify = NULL;
        return;
    }
    InterlockedExchange(&g_qrStop, 1);
    InterlockedExchange(&g_qrRunning, 0);
    if (g_qrProcess) {
        TerminateProcess(g_qrProcess, 1);
    }
    if (g_qrThread) {
        WaitForSingleObject(g_qrThread, 3000);
        CloseHandle(g_qrThread);
        g_qrThread = NULL;
    }
    if (g_qrProcess) {
        WaitForSingleObject(g_qrProcess, 1000);
        CloseHandle(g_qrProcess);
        g_qrProcess = NULL;
    }
    g_qrNotify = NULL;
}

bool
qr_running(void) {
    return InterlockedCompareExchange(&g_qrRunning, 0, 0) != 0;
}
