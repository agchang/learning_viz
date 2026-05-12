// demo1: fragmentation pins RSS in ptmalloc2's main arena
//
// Allocates many small chunks, then frees them in a pattern that
// leaves the freed regions too small (and too interleaved with live
// chunks) for malloc_trim/madvise to release. Then we free the rest,
// which makes the now-contiguous free space releasable.

#define _GNU_SOURCE
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define N  200000
#define SZ 1024

static long read_kb(const char* key) {
    FILE* f = fopen("/proc/self/status", "r");
    if (!f) return -1;
    char line[256], k[64];
    long v = -1;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%63[^:]: %ld kB", k, &v) == 2 && strcmp(k, key) == 0) {
            fclose(f); return v;
        }
    }
    fclose(f); return -1;
}

static void show(const char* label) {
    printf("  %-50s  RSS=%5ld MB   VmData=%5ld MB   VmSize=%5ld MB\n",
           label,
           read_kb("VmRSS")  / 1024,
           read_kb("VmData") / 1024,
           read_kb("VmSize") / 1024);
}

int main(void) {
    void** p = malloc(N * sizeof(void*));
    long live_bytes = 0;

    show("[start]");

    for (int i = 0; i < N; i++) {
        p[i] = malloc(SZ);
        memset(p[i], 0xab, SZ);  // touch -> commits physical pages
        live_bytes += SZ;
    }
    printf("\n  > allocated %d chunks of %d bytes (%ld MB user data)\n",
           N, SZ, live_bytes / 1024 / 1024);
    show("after 200k * 1KB allocations");

    // Free every other chunk. Holes are ~1 KB each — smaller than a
    // 4 KB OS page, so madvise can't release them; smaller than the
    // 128 KB trim threshold, so malloc_trim can't either.
    long freed = 0;
    for (int i = 0; i < N; i += 2) {
        free(p[i]);
        p[i] = NULL;
        freed += SZ;
    }
    printf("\n  > freed every-other chunk: %ld MB user data freed, %ld MB still alive\n",
           freed / 1024 / 1024, (live_bytes - freed) / 1024 / 1024);
    show("after freeing every other chunk");

    malloc_trim(0);
    show("after malloc_trim(0)");

    // Now free the rest. Coalescing merges all the freed chunks into
    // one big contiguous free region at the top of the heap.
    for (int i = 1; i < N; i += 2) {
        free(p[i]);
        p[i] = NULL;
    }
    printf("\n  > freed remaining chunks (now contiguous free space)\n");
    show("after freeing the rest");

    malloc_trim(0);
    show("after malloc_trim(0)");

    return 0;
}
