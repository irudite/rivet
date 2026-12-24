#include "kv.h"
#include <stdint.h>

struct kv_db {
    int fd;    
    uint64_t *offset;  
    struct index *idx;
};
