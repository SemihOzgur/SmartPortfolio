#ifndef SMARTPORTFOLIO_CORE_MEMORY_TRACKER_H
#define SMARTPORTFOLIO_CORE_MEMORY_TRACKER_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t   current_bytes;
    size_t   peak_bytes;
    size_t   total_allocated_bytes;
    uint64_t alloc_count;
    uint64_t free_count;
} SpMemStats;

/* Reset per-run auxiliary allocation counters before running an algorithm. */
void sp_mem_reset_run(void);

/* Snapshot current run statistics. */
SpMemStats sp_mem_get_stats(void);

/* Tracked allocation wrappers used by all algorithm implementations. */
void *sp_malloc(size_t size);
void *sp_calloc(size_t count, size_t size);
void *sp_realloc(void *ptr, size_t new_size);
void  sp_free(void *ptr);

#endif /* SMARTPORTFOLIO_CORE_MEMORY_TRACKER_H */
