#ifndef DROIDDESK_H
#define DROIDDESK_H

#include "common.h"

#include "options.h"

enum droiddesk_exit_code {
    // Normal program termination
    DROIDDESK_EXIT_SUCCESS,

    // No connection could be established
    DROIDDESK_EXIT_FAILURE,

    // Device was disconnected while running
    DROIDDESK_EXIT_DISCONNECTED,
};

enum droiddesk_exit_code
droiddesk(struct droiddesk_options *options);

#endif
