#ifndef KV_H
#define KV_H

#include <stddef.h>

#define KV_MAX_KEY_LEN 1024u
#define KV_MAX_VALUE_LEN (1024u * 1024u)

typedef struct kv_db kv_db;

/*
 * Every function reports its outcome as a kv_status.
 * On KV_IO_ERROR, errno holds the OS error from the failing call.
 */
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
 * Opens the existing database at path and rebuilds its index from the log.
 *
 * path and out_db must be non-NULL. Caller retains ownership of path.
 * On KV_OK, *out_db is a handle the caller must release with kv_close.
 * On any failure, *out_db is NULL and no resources are held.
 *
 * Returns:
 *   KV_INVALID_ARGUMENT    path or out_db is NULL
 *   KV_IO_ERROR            file missing (errno ENOENT) or a read failed
 *   KV_UNSUPPORTED_FORMAT  file header is short, has the wrong magic,
 *                          an unknown version, or unsupported flags
 *   KV_CORRUPT             a record in the log fails validation
 *   KV_OUT_OF_MEMORY       index could not be rebuilt in memory
 */
kv_status kv_open(const char *path, kv_db **out_db);

/*
 * Creates a new, empty database at path and opens it.
 *
 * path and out_db must be non-NULL. Caller retains ownership of path.
 * Never overwrites: fails if a file already exists at path.
 * On KV_OK, *out_db is a handle the caller must release with kv_close.
 * On any failure, *out_db is NULL and no resources are held.
 *
 * Returns:
 *   KV_INVALID_ARGUMENT    path or out_db is NULL
 *   KV_IO_ERROR            path already exists (errno EEXIST),
 *                          or creating/writing/syncing the file failed
 *   KV_OUT_OF_MEMORY       handle could not be allocated
 */
kv_status kv_create(const char *path, kv_db **out_db);

/*
 * Releases all database resources and consumes the handle.
 *
 * db must be non-NULL. If *db is NULL, does nothing and returns KV_OK.
 * *db is always set to NULL, even on failure; the caller must not use
 * the old handle afterward.
 *
 * Returns:
 *   KV_OK
 *   KV_INVALID_ARGUMENT    db is NULL
 *   KV_IO_ERROR            closing the file failed (resources still released)
 */
kv_status kv_close(kv_db **db);

/*
 * Stores value under key, replacing any existing value.
 *
 * key: 1..KV_MAX_KEY_LEN bytes; may contain zero bytes.
 * value: 0..KV_MAX_VALUE_LEN bytes; may be NULL only if val_len is 0.
 * Caller retains ownership of key and value; they are only read during
 * the call.
 * On any failure, the previous value for key (if any) is unchanged.
 *
 * Returns:
 *   KV_OK
 *   KV_INVALID_ARGUMENT    db or key is NULL, key_len is 0,
 *                          or value is NULL with val_len > 0
 *   KV_TOO_LARGE           key_len or val_len exceeds its limit
 *   KV_OUT_OF_MEMORY       allocation failed
 *   KV_IO_ERROR            writing to the log failed
 */
kv_status kv_put(kv_db *db, const void *key, size_t key_len,
                 const void *value, size_t val_len);

/*
 * Looks up key and returns a copy of its value.
 *
 * key: 1..KV_MAX_KEY_LEN bytes; may contain zero bytes.
 * out_value and out_len must be non-NULL.
 * On KV_OK, *out_value is a new copy owned by the caller, released with
 * kv_free. An empty value is KV_OK with *out_value NULL and *out_len 0.
 * On any failure, *out_value is NULL and *out_len is 0.
 *
 * Returns:
 *   KV_OK
 *   KV_NOT_FOUND           key is not in the database
 *   KV_INVALID_ARGUMENT    db, key, out_value, or out_len is NULL,
 *                          or key_len is 0
 *   KV_TOO_LARGE           key_len exceeds KV_MAX_KEY_LEN
 *   KV_OUT_OF_MEMORY       copy could not be allocated
 *   KV_IO_ERROR            reading the value from the log failed
 */
kv_status kv_get(kv_db *db, const void *key, size_t key_len,
                 void **out_value, size_t *out_len);

/*
 * Removes key from the database.
 *
 * key: 1..KV_MAX_KEY_LEN bytes; may contain zero bytes.
 * On KV_OK, later kv_get calls for key return KV_NOT_FOUND.
 * Deleting a missing key returns KV_NOT_FOUND and writes nothing.
 * On any other failure, key keeps its previous value.
 *
 * Returns:
 *   KV_OK
 *   KV_NOT_FOUND           key is not in the database
 *   KV_INVALID_ARGUMENT    db or key is NULL, or key_len is 0
 *   KV_TOO_LARGE           key_len exceeds KV_MAX_KEY_LEN
 *   KV_IO_ERROR            writing to the log failed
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
