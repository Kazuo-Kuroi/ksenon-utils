/*
 * Copyright (c) 2026 Setsuna Software L.C.
 * Created: 2026-12-02
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "xn.h"

int
main(int argc, char **argv)
{
    const char *name;

    xn_init(argv);
    if (xn_getopt(argc, argv, "") != -1 || xn_optind != argc) {
        (void)fprintf(stderr, "usage: %s\n", xn_progname());
        return EXIT_FAILURE;
    }
    name = getlogin();
    if (name == NULL)
        xn_err(EXIT_FAILURE, "cannot determine login name");
    (void)puts(name);
    return xn_finish(EXIT_SUCCESS);
}
