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
    xn_init(argv);
    if (xn_getopt(argc, argv, "") != -1 || argc - xn_optind != 2) {
        (void)fprintf(stderr, "usage: %s file1 file2\n", xn_progname());
        return EXIT_FAILURE;
    }
    if (link(argv[xn_optind], argv[xn_optind + 1]) < 0)
        xn_err(EXIT_FAILURE, "%s -> %s", argv[xn_optind], argv[xn_optind + 1]);
    return EXIT_SUCCESS;
}
