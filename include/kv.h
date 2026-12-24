#ifndef KV_H
#define KV_H

typedef struct kv_db kv_db;

typedef enum {
    KV_OK = 0,               // Operation succeeded
    KV_NOT_FOUND,            // Requested key doesn't exist
    KV_INVALID_ARGUMENT,     // Caller gave invalid argument
    KV_OUT_OF_MEMORY,        // Allocation failed
    KV_IO_ERROR              // Storage operation failed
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
 * Releases all database resources and consumes the handle.
 * The caller must not use db afterward, even on failure.
 *
 * db must be non-NULL.
 */
kv_status kv_close(kv_db **out_db);

#endif
