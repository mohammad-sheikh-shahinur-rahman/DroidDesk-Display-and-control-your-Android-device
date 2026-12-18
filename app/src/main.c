#include "common.h"

#include <stdbool.h>
#include <stdio.h>
#ifdef HAVE_V4L2
# include <libavdevice/avdevice.h>
#endif
#include <SDL3/SDL.h>

#include "cli.h"
#include "events.h"
#include "options.h"
#include "droiddesk.h"
#ifdef HAVE_USB
# include "usb/droiddesk_otg.h"
#endif
#include "util/log.h"
#include "util/net.h"
#include "util/term.h"
#include "version.h"

#ifdef _WIN32
#include <windows.h>
#include "util/str.h"
#endif

static int
main_droiddesk(int argc, char *argv[]) {
#ifdef _WIN32
    // disable buffering, we want logs immediately
    // even line buffering (setvbuf() with mode _IOLBF) is not sufficient
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
#endif

    printf("DroidDesk " DROIDDESK_VERSION "\n");

    // Configure logs before parsing the arguments, which may log messages
    sc_log_configure();

    struct droiddesk_cli_args args = {
        .opts = droiddesk_options_default,
        .help = false,
        .version = false,
        .pause_on_exit = SC_PAUSE_ON_EXIT_UNDEFINED,
    };

#ifndef NDEBUG
    args.opts.log_level = SC_LOG_LEVEL_DEBUG;
#endif

    enum droiddesk_exit_code ret;

    bool term_title_saved = false;

    if (!droiddesk_init_from_argv(&args, argc, argv)) {
        ret = DROIDDESK_EXIT_FAILURE;
        goto end;
    }

    if (args.opts.update_terminal_title) {
        sc_term_save_title();
        sc_term_set_title("DroidDesk");
        term_title_saved = true;
    }

    if (args.help) {
        droiddesk_print_usage(argv[0]);
        ret = DROIDDESK_EXIT_SUCCESS;
        goto end;
    }

    if (args.version) {
        droiddesk_print_version();
        ret = DROIDDESK_EXIT_SUCCESS;
        goto end;
    }

#ifdef HAVE_V4L2
    if (args.opts.v4l2_device) {
        avdevice_register_all();
    }
#endif

    if (!net_init()) {
        ret = DROIDDESK_EXIT_FAILURE;
        goto end;
    }

    if (!sc_main_thread_init()) {
        ret = DROIDDESK_EXIT_FAILURE;
        goto net_cleanup;
    }

#ifdef HAVE_USB
    ret = args.opts.otg ? droiddesk_otg(&args.opts) : droiddesk(&args.opts);
#else
    ret = droiddesk(&args.opts);
#endif

    sc_main_thread_destroy();

net_cleanup:
    net_cleanup();

end:
    if (args.pause_on_exit == SC_PAUSE_ON_EXIT_TRUE ||
            (args.pause_on_exit == SC_PAUSE_ON_EXIT_IF_ERROR &&
                ret != DROIDDESK_EXIT_SUCCESS)) {
        printf("Press Enter to continue...\n");
        getchar();
    }

    if (term_title_saved) {
        sc_term_set_title(""); // fallback if restore is ignored
        sc_term_restore_title();
    }

    return ret;
}

int
main(int argc, char *argv[]) {
#ifndef _WIN32
    return main_droiddesk(argc, argv);
#else
    (void) argc;
    (void) argv;
    int wargc;
    wchar_t **wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);
    if (!wargv) {
        LOG_OOM();
        return DROIDDESK_EXIT_FAILURE;
    }

    char **argv_utf8 = malloc((wargc + 1) * sizeof(*argv_utf8));
    if (!argv_utf8) {
        LOG_OOM();
        LocalFree(wargv);
        return DROIDDESK_EXIT_FAILURE;
    }

    argv_utf8[wargc] = NULL;

    for (int i = 0; i < wargc; ++i) {
        argv_utf8[i] = sc_str_from_wchars(wargv[i]);
        if (!argv_utf8[i]) {
            LOG_OOM();
            for (int j = 0; j < i; ++j) {
                free(argv_utf8[j]);
            }
            LocalFree(wargv);
            free(argv_utf8);
            return DROIDDESK_EXIT_FAILURE;
        }
    }

    LocalFree(wargv);

    int ret = main_droiddesk(wargc, argv_utf8);

    for (int i = 0; i < wargc; ++i) {
        free(argv_utf8[i]);
    }
    free(argv_utf8);

    return ret;
#endif
}
