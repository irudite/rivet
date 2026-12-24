#ifndef KV_H
#define KV_H

#define KV_MAX_KEY_LEN 1024u
#define KV_MAX_VALUE_LEN (1024u * 1024u)

#include <stddef.h>

typedef struct kv_db kv_db;

typedef enum {
    KV_OK = 0,               // Operation succeeded
    KV_NOT_FOUND,            // Requested key doesn't exist
    KV_INVALID_ARGUMENT,     // Caller gave invalid argument
    KV_OUT_OF_MEMORY,        // Allocation failed
    KV_IO_ERROR,             // Storage operation failed
    KV_TOO_LARGE,            // Key or value exceeds limits
    KV_UNSUPPORTED_FORMAT,   // File header is wrong, unknown flags, or short header
    KV_CORRUPT,              // Record inside log is bad
    KV_LOCKED,               // Database requested is locked by another process
    KV_COMMIT_UNKNOWN,       // Write failed during operation, status of commit is unknown
    KV_NEEDS_REOPEN,         // Occurs after a failed write (KV_COMMIT_UNKNOWN)
} kv_status;

/*
 * Opens up database specified at path, and loads into out_db
 *
 * On success, database is loaded into out_db
 * On failure, return kv_status error status, and sets out_db to NULL
 *
 * Parameters, path and out_db, should not be NULL
 * Caller retains ownership of path
 */
kv_status kv_open(const char *path, kv_db **out_db);

/*
 * Creates an empty database, if one doesn't already exist
 *
 * On success you get a handle to an empty database, ready for kv_put. 
 * On failure, *out_db is NULL.
 */
kv_status kv_create(const char *path, kv_db **out_db);

/*
 * Releases all database resources and consumes the handle.
 * The caller must not use db afterward, even on failure.
 *
 * *db will be set to NULL
 */
kv_status kv_close(kv_db **db);

/*
 * Copy any key bytes retained in the index. Caller buffers remain caller-owned 
 * and are needed only for the call. Replacing a key changes the logical value 
 * after the persistence step succeeds.
 */
kv_status kv_put(kv_db *db, const void *key, size_t key_len, const void *value, size_t val_len);

/*
 * Return a newly allocated copy owned by the caller, released with kv_free. 
 *
 * Initialize outputs on every path. Missing keys return NOT_FOUND. 
 * An empty value returns length zero and a null pointer, with OK status.
 */
kv_status kv_get(kv_db *db, const void *key, size_t key_len, void **out_value, size_t *out_len);

/*
 * Append a tombstone for an existing key and remove it from the 
 * index after synchronization succeeds. 
 *
 * Deleting a missing key returns NOT_FOUND without writing.
 */
kv_status kv_delete(kv_db *db, const void *key, size_t key_len);

/*
 * Frees a value returned by kv_get. Passing NULL is allowed.
 */
void kv_free(void *value);

/*
 * Returns a static, human-readable name for status.
 * The string is owned by the library; do not free or modify it.
 * Unknown values return "KV_UNKNOWN_STATUS".
 */
const char *kv_status_str(kv_status status);

#endif
