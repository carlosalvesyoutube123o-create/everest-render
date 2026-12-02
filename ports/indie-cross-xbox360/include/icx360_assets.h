#ifndef ICX360_ASSETS_H
#define ICX360_ASSETS_H

#include <stddef.h>
#include <stdio.h>

/*
 * Translate an OpenFL logical library + relative path into the target
 * game: filesystem layout. Returns 1 on success, 0 on invalid input
 * or insufficient output capacity.
 */
int icx360_asset_resolve(
    char *out,
    size_t out_capacity,
    const char *library,
    const char *relative_path
);

/* Resolve and open a target asset. Uses the C runtime's stdio layer. */
FILE *icx360_asset_open(
    const char *library,
    const char *relative_path,
    const char *mode
);

#endif
