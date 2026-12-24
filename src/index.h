#ifndef INDEX_H
#define INDEX_H

#include <stddef.h>
#include <stdint.h>

typedef struct kv_index {
    struct entry **buckets; // heap array, reallocated when exceeding capacity
    size_t bucket_count;
    size_t entry_count;
} index;

typedef struct entry {
    struct entry *next;
    uint64_t hash;
    uint32_t key_len;
    uint32_t val_len;
    uint8_t *value;         // TEMP: replaced by value_off once the log exists
    uint8_t key[];
} entry;

#endif
