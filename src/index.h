#ifndef KV_INDEX_H
#define KV_INDEX_H

#include <stddef.h>
#include <stdint.h>
#include "kv.h"

typedef struct kv_index kv_index;
typedef struct kv_entry kv_entry;

/*
 * Creates an empty index.
 * hash: hash function to use; NULL selects the default (FNV-1a 64-bit).
 *       Tests pass a constant function to force every key into one chain.
 * On KV_OK, *out_idx must be released with kv_index_destroy.
 * On failure, *out_idx is NULL.
 *
 * Returns: KV_OK, KV_INVALID_ARGUMENT (out_idx NULL), KV_OUT_OF_MEMORY
 */
kv_status kv_index_create(uint64_t (*hash)(const void *key, size_t key_len),
                          kv_index **out_idx);

/*
 * Frees the index and every entry in it. NULL is allowed.
 */
void kv_index_destroy(kv_index *idx);

/*
 * Phase 1 of insert/replace: does every allocation up front so that
 * kv_index_publish cannot fail.
 * Copies key (and, TEMP, value) into a new unlinked entry, and grows the
 * bucket array if one more entry would exceed the load factor.
 * The index's visible contents are unchanged.
 * At most one prepared entry may be outstanding at a time.
 * Caller validates size limits; key_len must be 1..UINT32_MAX here.
 * On KV_OK, *out_entry must be passed to exactly one of
 * kv_index_publish or kv_index_abort. On failure, *out_entry is NULL.
 *
 * Returns: KV_OK, KV_INVALID_ARGUMENT, KV_OUT_OF_MEMORY
 *
 * TEMP: value/value_len are removed once values live in the log;
 * kv_index_publish then takes the value's offset and length instead.
 */
kv_status kv_index_prepare(kv_index *idx, const void *key, size_t key_len,
                           const void *value, size_t value_len,
                           kv_entry **out_entry);

/*
 * Phase 2: links a prepared entry into the index. Cannot fail.
 * If the key already exists, the old entry is unlinked and freed.
 * Takes ownership of entry.
 */
void kv_index_publish(kv_index *idx, kv_entry *entry);

/*
 * Discards a prepared entry without changing the index. NULL is allowed.
 */
void kv_index_abort(kv_entry *entry);

/*
 * Finds key.
 * On KV_OK, *out_value and *out_len describe the stored value. The pointer is
 * borrowed: it stays valid only until the next publish, remove, or destroy.
 * Copy it if you need it longer.
 * On KV_NOT_FOUND, *out_value is NULL and *out_len is 0.
 *
 * Returns: KV_OK, KV_NOT_FOUND
 *
 * TEMP: outputs become (off_t *out_off, uint32_t *out_len) once values
 * live in the log.
 */
kv_status kv_index_lookup(const kv_index *idx, const void *key, size_t key_len,
                          const uint8_t **out_value, size_t *out_len);

/*
 * Unlinks and frees the entry for key. Cannot fail otherwise.
 *
 * Returns: KV_OK, KV_NOT_FOUND
 */
kv_status kv_index_remove(kv_index *idx, const void *key, size_t key_len);

#endif
