#include "index.h"

#include <stddef.h>
#include <stdint.h>

struct kv_index {
    struct kv_entry **buckets; // heap array, reallocated when exceeding capacity
    size_t bucket_count;
    size_t entry_count;
    uint64_t (*hash)(const void *key, size_t key_len);
};

struct kv_entry {
    struct kv_entry *next;
    uint64_t hash;
    uint32_t key_len;
    uint32_t val_len;
    uint8_t *value;         // TEMP: replaced by value_off once the log exists
    uint8_t key[];
};
