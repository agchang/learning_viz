// demo2: tail latency under churn with mixed allocation sizes
//
// Runs a fixed number of malloc operations on a rolling pool, with
// sizes drawn from a mix that exercises ptmalloc2's fastbin, small
// bin, and large bin paths. Records per-malloc latency and prints
// the percentile distribution.
//
// Build twice and run with LD_PRELOAD=libmimalloc.so for comparison.

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#define TRIALS 1000000
#define WARMUP 200000
#define POOL   50000

static int cmp_u64(const void* a, const void* b) {
    uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static inline uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

int main(void) {
    // Sizes spread across ptmalloc2's bin classes:
    //   32, 80  : fastbin range
    //   256, 768: small bin range
    //   4 KB    : at smallbin/largebin border
    //   16 KB,  : large bin
    //   65 KB   : just below mmap threshold (still arena-managed)
    static const size_t sizes[] = {32, 80, 256, 768, 4096, 16384, 65536};
    const int nsz = (int)(sizeof sizes / sizeof sizes[0]);

    void**    pool = calloc(POOL,   sizeof(void*));
    uint64_t* lat  = malloc(TRIALS * sizeof(uint64_t));

    // LCG, so we don't malloc inside the timed loop (rand() can).
    uint64_t rng = 0xdeadbeefcafef00dULL;
    #define NEXT() (rng = rng * 6364136223846793005ULL + 1442695040888963407ULL)

    for (int i = 0; i < WARMUP; i++) {
        NEXT();
        int idx    = (int)((rng >> 32) % POOL);
        size_t sz  = sizes[(rng >> 16) % nsz];
        if (pool[idx]) free(pool[idx]);
        pool[idx] = malloc(sz);
    }

    for (int i = 0; i < TRIALS; i++) {
        NEXT();
        int idx   = (int)((rng >> 32) % POOL);
        size_t sz = sizes[(rng >> 16) % nsz];
        if (pool[idx]) free(pool[idx]);

        uint64_t t0 = now_ns();
        pool[idx]   = malloc(sz);
        lat[i]      = now_ns() - t0;
    }

    qsort(lat, TRIALS, sizeof(uint64_t), cmp_u64);

    const char* name = getenv("ALLOCATOR_NAME");
    if (!name) name = "default";

    printf("\n=== %s  (TRIALS=%d, POOL=%d, sizes=mix 32B..64KB) ===\n",
           name, TRIALS, POOL);
    size_t T = TRIALS;
    printf("  min     %8lu ns\n", lat[0]);
    printf("  p50     %8lu ns\n", lat[T/2]);
    printf("  p90     %8lu ns\n", lat[(T*90)/100]);
    printf("  p99     %8lu ns\n", lat[(T*99)/100]);
    printf("  p99.9   %8lu ns\n", lat[(T*999)/1000]);
    printf("  p99.99  %8lu ns\n", lat[(T*9999)/10000]);
    printf("  max     %8lu ns\n", lat[T-1]);

    // Cleanup so we don't get noise on shutdown
    for (int i = 0; i < POOL; i++) if (pool[i]) free(pool[i]);
    free(pool);
    free(lat);
    return 0;
}
