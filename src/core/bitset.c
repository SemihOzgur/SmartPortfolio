#include "core/bitset.h"
#include "core/memory_tracker.h"
#include <string.h>

bool sp_bitmatrix_init(SpBitMatrix *bm, size_t rows, size_t cols) {
    if (!bm || rows == 0 || cols == 0) {
        return false;
    }
    memset(bm, 0, sizeof(*bm));
    size_t row_bytes = (cols + 7u) / 8u;
    if (rows > SIZE_MAX / row_bytes) {
        return false;
    }
    size_t total = rows * row_bytes;
    uint8_t *buf = (uint8_t *)sp_calloc(total, sizeof(uint8_t));
    if (!buf) {
        return false;
    }
    bm->data = buf;
    bm->rows = rows;
    bm->cols = cols;
    bm->row_bytes = row_bytes;
    bm->total_bytes = total;
    return true;
}

void sp_bitmatrix_free(SpBitMatrix *bm) {
    if (!bm) {
        return;
    }
    sp_free(bm->data);
    memset(bm, 0, sizeof(*bm));
}

void sp_bitmatrix_set(SpBitMatrix *bm, size_t row, size_t col) {
    if (!bm || !bm->data || row >= bm->rows || col >= bm->cols) {
        return;
    }
    size_t byte_idx = row * bm->row_bytes + (col >> 3u);
    bm->data[byte_idx] |= (uint8_t)(1u << (col & 7u));
}

bool sp_bitmatrix_get(const SpBitMatrix *bm, size_t row, size_t col) {
    if (!bm || !bm->data || row >= bm->rows || col >= bm->cols) {
        return false;
    }
    size_t byte_idx = row * bm->row_bytes + (col >> 3u);
    return (bm->data[byte_idx] & (uint8_t)(1u << (col & 7u))) != 0u;
}
