#include "dump.h"

#include <mimalloc.h>
#include <mimalloc-stats.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>

#ifdef __APPLE__
  #include <mach/mach.h>
#else
  #include <stdlib.h>
  #include <string.h>
#endif

static void get_proc_mem(size_t* rss, size_t* vsize) {
    *rss = 0; *vsize = 0;
#ifdef __APPLE__
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
                  (task_info_t)&info, &count) == KERN_SUCCESS) {
        *rss   = info.resident_size;
        *vsize = info.virtual_size;
    }
#else
    FILE* f = fopen("/proc/self/status", "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        long kb;
        if (sscanf(line, "VmRSS: %ld kB", &kb) == 1) *rss   = (size_t)kb * 1024;
        if (sscanf(line, "VmSize: %ld kB", &kb) == 1) *vsize = (size_t)kb * 1024;
    }
    fclose(f);
#endif
}

#define MAX_AREAS  1024
#define MAX_BLOCKS 65536

typedef struct {
    const void* start;
    size_t reserved;
    size_t committed;
    size_t used;
    size_t block_size;
} area_info_t;

typedef struct {
    const void* addr;
    size_t size;
    int area_idx;
} block_info_t;

typedef struct {
    area_info_t areas[MAX_AREAS];
    int n_areas;
    block_info_t blocks[MAX_BLOCKS];
    int n_blocks;
} snapshot_t;

static FILE* g_out = NULL;
static int g_emitted = 0;
static snapshot_t g_snap;

static bool area_visitor(const mi_heap_t* h, const mi_heap_area_t* area,
                         void* block, size_t block_size, void* arg) {
    (void)h; (void)block; (void)block_size;
    snapshot_t* s = (snapshot_t*)arg;
    if (s->n_areas >= MAX_AREAS) return false;
    s->areas[s->n_areas++] = (area_info_t){
        .start      = area->blocks,
        .reserved   = area->reserved,
        .committed  = area->committed,
        .used       = area->used,
        .block_size = area->block_size,
    };
    return true;
}

static bool block_visitor(const mi_heap_t* h, const mi_heap_area_t* area,
                          void* block, size_t block_size, void* arg) {
    (void)h;
    snapshot_t* s = (snapshot_t*)arg;
    if (block == NULL) return true;
    if (s->n_blocks >= MAX_BLOCKS) return false;

    int area_idx = -1;
    for (int i = s->n_areas - 1; i >= 0; i--) {
        if (s->areas[i].start == area->blocks) { area_idx = i; break; }
    }
    s->blocks[s->n_blocks++] = (block_info_t){
        .addr = block, .size = block_size, .area_idx = area_idx,
    };
    return true;
}

void dump_init(const char* path) {
    g_out = fopen(path, "w");
    if (!g_out) { perror("dump_init: fopen"); return; }
    fputs("window.SNAPSHOTS = [\n", g_out);
}

void dump_snapshot(const char* label) {
    if (!g_out) return;

    g_snap.n_areas = 0;
    g_snap.n_blocks = 0;

    const mi_theap_t* h = mi_theap_get_default();
    mi_theap_visit_blocks(h, false, area_visitor,  &g_snap);
    mi_theap_visit_blocks(h, true,  block_visitor, &g_snap);

    size_t rss = 0, vsize = 0;
    get_proc_mem(&rss, &vsize);

    mi_stats_t st;
    mi_stats_init(&st);
    mi_subproc_stats_get(mi_subproc_main(), &st);
    int64_t arena_reserved  = st.reserved.current;
    int64_t arena_committed = st.committed.current;
    int64_t arena_count     = st.arena_count.total;

    if (g_emitted++) fputs(",\n", g_out);
    fprintf(g_out,
        "  {\"label\":\"%s\",\"rss\":%zu,\"vsize\":%zu,"
        "\"arena_reserved\":%" PRId64 ",\"arena_committed\":%" PRId64 ",\"arena_count\":%" PRId64 ","
        "\"areas\":[",
        label, rss, vsize, arena_reserved, arena_committed, arena_count);
    for (int i = 0; i < g_snap.n_areas; i++) {
        if (i) fputc(',', g_out);
        fprintf(g_out,
            "{\"start\":\"0x%" PRIxPTR "\",\"reserved\":%zu,\"committed\":%zu,\"used\":%zu,\"bsize\":%zu}",
            (uintptr_t)g_snap.areas[i].start,
            g_snap.areas[i].reserved,
            g_snap.areas[i].committed,
            g_snap.areas[i].used,
            g_snap.areas[i].block_size);
    }
    fputs("],\"blocks\":[", g_out);
    for (int i = 0; i < g_snap.n_blocks; i++) {
        if (i) fputc(',', g_out);
        fprintf(g_out,
            "{\"addr\":\"0x%" PRIxPTR "\",\"size\":%zu,\"area\":%d}",
            (uintptr_t)g_snap.blocks[i].addr,
            g_snap.blocks[i].size,
            g_snap.blocks[i].area_idx);
    }
    fputs("]}", g_out);
    fflush(g_out);
}

void dump_finalize(void) {
    if (!g_out) return;
    fputs("\n];\n", g_out);
    fclose(g_out);
    g_out = NULL;
}
