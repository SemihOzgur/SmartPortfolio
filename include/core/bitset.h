#ifndef SMARTPORTFOLIO_CORE_BITSET_H
#define SMARTPORTFOLIO_CORE_BITSET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Compact 2D bit matrix using 1 bit per cell (64x smaller than double 2D table).
 * Used by 0/1 Knapsack DP to reconstruct exact selected items while keeping
 * the value table 1D O(W).
 */
typedef struct {
    uint8_t *data;
    size_t   rows;
    size_t   cols;
    size_t   row_bytes;
    size_t   total_bytes;
} SpBitMatrix;

bool sp_bitmatrix_init(SpBitMatrix *bm, size_t rows, size_t cols);
void sp_bitmatrix_free(SpBitMatrix *bm);
void sp_bitmatrix_set(SpBitMatrix *bm, size_t row, size_t col);
bool sp_bitmatrix_get(const SpBitMatrix *bm, size_t row, size_t col);

#endif /* SMARTPORTFOLIO_CORE_BITSET_H */
