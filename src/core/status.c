#include "core/status.h"

const char *sp_status_string(SpStatus status) {
    switch (status) {
        case SP_OK: return "Success";
        case SP_ERR_INVALID_ARG: return "Invalid argument";
        case SP_ERR_NO_MEMORY: return "Out of memory";
        case SP_ERR_IO: return "File I/O error";
        case SP_ERR_PARSE: return "CSV parse error";
        case SP_ERR_EMPTY: return "Empty dataset";
        case SP_ERR_CAPACITY_LIMIT: return "DP capacity limit exceeded";
        default: return "Unknown error";
    }
}
