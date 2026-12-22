#ifndef SMARTPORTFOLIO_CORE_STATUS_H
#define SMARTPORTFOLIO_CORE_STATUS_H

typedef enum {
    SP_OK = 0,
    SP_ERR_INVALID_ARG = -1,
    SP_ERR_NO_MEMORY = -2,
    SP_ERR_IO = -3,
    SP_ERR_PARSE = -4,
    SP_ERR_EMPTY = -5,
    SP_ERR_CAPACITY_LIMIT = -6
} SpStatus;

const char *sp_status_string(SpStatus status);

#endif /* SMARTPORTFOLIO_CORE_STATUS_H */
