/*
 * Copyright (c) 2026 Setsuna Software L.C.
 * Created: 2026-12-02
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "xn.h"

#define CRC_POLY UINT32_C(0x04c11db7)

static uint32_t crc_table[256];

static void
usage(void)
{
    (void)fprintf(stderr, "usage: %s [file ...]\n", xn_progname());
    exit(EXIT_FAILURE);
}

/* Build the table for the normal, most-significant-bit-first CRC. */
static void
crc_init(void)
{
    for (unsigned int i = 0; i < 256; i++) {
        uint32_t crc = (uint32_t)i << 24;

        for (unsigned int bit = 0; bit < 8; bit++) {
            uint32_t carry = (crc >> 31) != 0 ? CRC_POLY : 0;

            crc = (crc << 1) ^ carry;
        }
        crc_table[i] = crc;
    }
}

static uint32_t
crc_byte(uint32_t crc, unsigned char c)
{
    return (crc << 8) ^ crc_table[(crc >> 24) ^ c];
}

static int
checksum(const char *path)
{
    unsigned char buf[32768];
    uintmax_t length = 0, remaining;
    uint32_t crc = 0;
    FILE *fp = path != NULL ? fopen(path, "rb") : stdin;
    const char *name = path != NULL ? path : "standard input";
    size_t n;
    int status = EXIT_SUCCESS;

    if (fp == NULL) {
        xn_warn("%s", name);
        return EXIT_FAILURE;
    }
    while ((n = fread(buf, 1, sizeof(buf), fp)) != 0) {
        if (n > UINTMAX_MAX - length) {
            xn_warnx("%s: input too large", name);
            status = EXIT_FAILURE;
            break;
        }
        for (size_t i = 0; i < n; i++)
            crc = crc_byte(crc, buf[i]);
        length += n;
    }
    if (ferror(fp)) {
        xn_warn("%s", name);
        status = EXIT_FAILURE;
    }
    if (path != NULL && fclose(fp) == EOF) {
        if (status == EXIT_SUCCESS)
            xn_warn("%s", name);
        status = EXIT_FAILURE;
    }
    if (status != EXIT_SUCCESS)
        return status;

    /* Append the length in the fewest octets, low byte first. */
    remaining = length;
    do {
        crc = crc_byte(crc, (unsigned char)(remaining & 0xff));
        remaining >>= 8;
    } while (remaining != 0);
    (void)printf("%" PRIu32 " %" PRIuMAX, crc ^ UINT32_MAX, length);
    if (path != NULL)
        (void)printf(" %s", path);
    (void)putchar('\n');
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    int status = EXIT_SUCCESS;

    xn_init(argv);
    if (xn_getopt(argc, argv, "") != -1)
        usage();

    crc_init();
    if (xn_optind == argc)
        status = checksum(NULL);
    for (int i = xn_optind; i < argc; i++)
        if (checksum(argv[i]) != EXIT_SUCCESS)
            status = EXIT_FAILURE;
    return xn_finish(status);
}
