/*
 * Copyright (c) 2026 Setsuna Software L.C.
 * Created: 2026-12-02
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "xn.h"

static void
usage(void)
{
    (void)fprintf(stderr, "usage: %s [-p] pathname ...\n", xn_progname());
    exit(EXIT_FAILURE);
}

/* Portable filename characters have the same membership in every locale. */
static const char *
portable_error(const char *path)
{
    const char charset[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-";
    size_t component = 0;

    if (strlen(path) >= _POSIX_PATH_MAX)
        return "pathname exceeds the portable limit";
    for (; *path != '\0'; path++) {
        if (*path == '/') {
            component = 0;
            continue;
        }
        if (++component > _POSIX_NAME_MAX)
            return "component exceeds the portable limit";
        if (strchr(charset, *path) == NULL)
            return "component contains a non-portable character";
    }
    return NULL;
}

/*
 * Let the kernel check the whole path's length, existing prefixes, and
 * search permissions. Check each component against its containing
 * directory's name limit as well, including the suffix after ENOENT.
 */
static const char *
native_error(char *path)
{
    struct stat st;
    char *part = path;
    long maxname;

    if (*path == '\0')
        return "empty pathname";
    if (lstat(path, &st) < 0 && errno != ENOENT)
        return strerror(errno);

    errno = 0;
    maxname = pathconf(*path == '/' ? "/" : ".", _PC_NAME_MAX);
    if (maxname < 0 && errno != 0)
        return strerror(errno);

    while (*(part += strspn(part, "/")) != '\0') {
        size_t len = strcspn(part, "/");
        char *end = part + len;
        char *next = end + strspn(end, "/");
        long limit;
        int error;

        if (maxname >= 0 && len > (unsigned long)maxname)
            return "component exceeds the filesystem name limit";
        if (*next == '\0')
            break;
        *end = '\0';
        errno = 0;
        limit = pathconf(path, _PC_NAME_MAX);
        error = errno;
        *end = '/';
        if (limit >= 0 || error == 0)
            maxname = limit;
        else if (error != ENOENT)
            return strerror(error);
        part = next;
    }
    return NULL;
}

int
main(int argc, char **argv)
{
    int ch, portable = 0, status = EXIT_SUCCESS;

    xn_init(argv);
    while ((ch = xn_getopt(argc, argv, "p")) != -1) {
        if (ch != 'p')
            usage();
        portable = 1;
    }
    if (xn_optind == argc)
        usage();
    for (int i = xn_optind; i < argc; i++) {
        const char *error = portable ? portable_error(argv[i]) :
            native_error(argv[i]);

        if (error != NULL) {
            xn_warnx("%s: %s", argv[i], error);
            status = EXIT_FAILURE;
        }
    }
    return status;
}
