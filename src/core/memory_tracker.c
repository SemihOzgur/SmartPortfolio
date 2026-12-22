#include "core/memory_tracker.h"
#include <stdlib.h>
#include <string.h>

/*
 * Each tracked allocation prepends a 16-byte aligned header storing the exact
 * requested payload size, ensuring exact auxiliary memory accounting without
 * external profiler overhead.
 */
typedef struct {
    size_t   size;
    uint64_t magic;
} SpAllocHeader;

#define SP_ALLOC_MAGIC 0x53504D454D484452ULL /* "SPMEMHDR" */

static _Thread_local SpMemStats g_mem_stats = {0};

void sp_mem_reset_run(void) {
    memset(&g_mem_stats, 0, sizeof(g_mem_stats));
}

SpMemStats sp_mem_get_stats(void) {
    return g_mem_stats;
}

static void record_alloc(size_t size) {
    g_mem_stats.current_bytes += size;
    g_mem_stats.total_allocated_bytes += size;
    g_mem_stats.alloc_count += 1;
    if (g_mem_stats.current_bytes > g_mem_stats.peak_bytes) {
        g_mem_stats.peak_bytes = g_mem_stats.current_bytes;
    }
}

static void record_free(size_t size) {
    if (g_mem_stats.current_bytes >= size) {
        g_mem_stats.current_bytes -= size;
    } else {
        g_mem_stats.current_bytes = 0;
    }
    g_mem_stats.free_count += 1;
}

void *sp_malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    SpAllocHeader *hdr = (SpAllocHeader *)malloc(sizeof(SpAllocHeader) + size);
    if (!hdr) {
        return NULL;
    }
    hdr->size = size;
    hdr->magic = SP_ALLOC_MAGIC;
    record_alloc(size);
    return (void *)(hdr + 1);
}

void *sp_calloc(size_t count, size_t size) {
    if (count == 0 || size == 0) {
        return NULL;
    }
    if (count > SIZE_MAX / size) {
        return NULL;
    }
    size_t total = count * size;
    SpAllocHeader *hdr = (SpAllocHeader *)calloc(1, sizeof(SpAllocHeader) + total);
    if (!hdr) {
        return NULL;
    }
    hdr->size = total;
    hdr->magic = SP_ALLOC_MAGIC;
    record_alloc(total);
    return (void *)(hdr + 1);
}

void *sp_realloc(void *ptr, size_t new_size) {
    if (!ptr) {
        return sp_malloc(new_size);
    }
    if (new_size == 0) {
        sp_free(ptr);
        return NULL;
    }
    SpAllocHeader *old_hdr = ((SpAllocHeader *)ptr) - 1;
    size_t old_size = (old_hdr->magic == SP_ALLOC_MAGIC) ? old_hdr->size : 0;

    SpAllocHeader *new_hdr = (SpAllocHeader *)realloc(old_hdr, sizeof(SpAllocHeader) + new_size);
    if (!new_hdr) {
        return NULL;
    }
    new_hdr->size = new_size;
    new_hdr->magic = SP_ALLOC_MAGIC;

    if (new_size >= old_size) {
        size_t delta = new_size - old_size;
        g_mem_stats.current_bytes += delta;
        g_mem_stats.total_allocated_bytes += delta;
        if (g_mem_stats.current_bytes > g_mem_stats.peak_bytes) {
            g_mem_stats.peak_bytes = g_mem_stats.current_bytes;
        }
    } else {
        size_t delta = old_size - new_size;
        if (g_mem_stats.current_bytes >= delta) {
            g_mem_stats.current_bytes -= delta;
        } else {
            g_mem_stats.current_bytes = 0;
        }
    }
    return (void *)(new_hdr + 1);
}

void sp_free(void *ptr) {
    if (!ptr) {
        return;
    }
    SpAllocHeader *hdr = ((SpAllocHeader *)ptr) - 1;
    if (hdr->magic == SP_ALLOC_MAGIC) {
        size_t sz = hdr->size;
        hdr->magic = 0;
        record_free(sz);
        free(hdr);
    } else {
        free(ptr);
    }
}
