#include <mimalloc.h>
#include <stdio.h>
#include <string.h>

#include "dump.h"

#define N 32
static void* ptrs[N];

static void fill(void* p, size_t n, char c) {
    if (p) memset(p, c, n);
}

int main(void) {
    dump_init("data.js");

    dump_snapshot("0: empty heap");

    for (int i = 0; i < 16; i++) {
        ptrs[i] = mi_malloc(16);
        fill(ptrs[i], 16, 'a' + i);
    }
    dump_snapshot("1: 16 x 16B");

    for (int i = 0; i < 16; i += 2) {
        mi_free(ptrs[i]);
        ptrs[i] = NULL;
    }
    dump_snapshot("2: freed even-index 16B blocks (fragmentation)");

    for (int i = 16; i < 22; i++) {
        ptrs[i] = mi_malloc(256);
        fill(ptrs[i], 256, 'A' + (i - 16));
    }
    dump_snapshot("3: + 6 x 256B");

    ptrs[22] = mi_malloc(64 * 1024);
    fill(ptrs[22], 64 * 1024, 'L');
    dump_snapshot("4: + 1 x 64KB");

    for (int i = 0; i < 16; i += 2) {
        ptrs[i] = mi_malloc(16);
    }
    dump_snapshot("5: refilled 16B holes (slot reuse)");

    for (int i = 0; i < N; i++) {
        if (ptrs[i]) { mi_free(ptrs[i]); ptrs[i] = NULL; }
    }
    dump_snapshot("6: freed everything");

    dump_finalize();
    printf("wrote data.js (%d snapshots) - open viz.html in a browser\n", 7);
    return 0;
}
