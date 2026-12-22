#ifndef SMARTPORTFOLIO_ALGORITHMS_ALGO_CATALOG_H
#define SMARTPORTFOLIO_ALGORITHMS_ALGO_CATALOG_H

#include <stddef.h>

typedef enum {
    ALGO_ID_KNAPSACK_DP = 0,
    ALGO_ID_FRACTIONAL_COST,
    ALGO_ID_FRACTIONAL_RISK,
    ALGO_ID_GREEDY_01,
    ALGO_ID_KADANE,
    ALGO_ID_DIVIDE_CONQUER,
    ALGO_ID_MERGE_SORT,
    ALGO_ID_QUICK_SORT,
    ALGO_ID_COUNT
} AlgoId;

typedef struct {
    AlgoId      id;
    const char *name;
    const char *module_name;
    const char *paradigm;
    const char *time_complexity;
    const char *space_complexity;
    const char *optimality;
    const char *explanation;
    const char *step_example;
    const char *pseudocode;
    const char *advantages;
    const char *disadvantages;
    const char *when_to_use;
} AlgoGuideEntry;

const AlgoGuideEntry *sp_algo_catalog_get(AlgoId id);
size_t                sp_algo_catalog_count(void);

#endif /* SMARTPORTFOLIO_ALGORITHMS_ALGO_CATALOG_H */
