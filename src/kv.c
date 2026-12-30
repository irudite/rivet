#include "kv.h"
#include "index.h"
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>

struct kv_db {
    int fd;
    off_t offset;
    kv_index *idx;
};

const char *kv_status_str(kv_status status) {
    switch (status) {
        case KV_OK:
            return "KV_OK";
        case KV_NOT_FOUND:
            return "KV_NOT_FOUND";
        case KV_INVALID_ARGUMENT:
            return "KV_INVALID_ARGUMENT";
        case KV_OUT_OF_MEMORY:
            return "KV_OUT_OF_MEMORY";
        case KV_IO_ERROR:
            return "KV_IO_ERROR";
        case KV_TOO_LARGE:
            return "KV_TOO_LARGE";
        case KV_UNSUPPORTED_FORMAT:
            return "KV_UNSUPPORTED_FORMAT";
        case KV_CORRUPT:
            return "KV_CORRUPT";
        case KV_LOCKED:
            return "KV_LOCKED";
        case KV_COMMIT_UNKNOWN:
            return "KV_COMMIT_UNKNOWN";
        case KV_NEEDS_REOPEN:
            return "KV_NEEDS_REOPEN";
    }

    return "KV_UNKNOWN_STATUS";
}

kv_status kv_open(const char *path, kv_db **out_db) {
    if (out_db != NULL) {
        *out_db = NULL;
    }

    if (path == NULL || out_db == NULL) {
        return KV_INVALID_ARGUMENT;
    }

    return KV_IO_ERROR;
    // LATER (Sat): open file, check header, replay log into a new index
}

kv_status kv_create(const char *path, kv_db **out_db) {
    if (out_db != NULL) {
        *out_db = NULL;
    }

    if (path == NULL || out_db == NULL) {
        return KV_INVALID_ARGUMENT;
    }

    return KV_IO_ERROR;
    // LATER (Sat): O_CREAT|O_EXCL, write header, fsync file + parent dir
}

kv_status kv_close(kv_db **db) {
    if (db == NULL) {
        return KV_INVALID_ARGUMENT;
    }
    if (*db == NULL) {
        // database already doesn't exist
        return KV_OK;
    }

    free(*db);
    *db = NULL;
    // TODO: destroy the index, free the handle, set *db = NULL
    return KV_OK;
    // LATER (Sat): close(fd); on failure still free everything,
    //              set *db = NULL, return KV_IO_ERROR
}

kv_status kv_put(kv_db *db, const void *key, size_t key_len,
                 const void *value, size_t val_len) {
    if (db == NULL || key == NULL) {
        return KV_INVALID_ARGUMENT;
    }

    if (key_len == 0) {
        return KV_INVALID_ARGUMENT;
    }
    if (value == NULL && val_len > 0) {
        return KV_INVALID_ARGUMENT;
    }
    if (key_len > KV_MAX_KEY_LEN || val_len > KV_MAX_VALUE_LEN) {
        return KV_TOO_LARGE;
    }

    return KV_OK;
    // LATER (Thu): kv_index_prepare -> kv_index_publish
}

kv_status kv_get(kv_db *db, const void *key, size_t key_len,
                 void **out_value, size_t *out_len) {
    if (out_value != NULL) {
        *out_value = NULL;
    }

    if (out_len != NULL) {
        *out_len = 0;
    }

    if (db == NULL || key == NULL || out_len == NULL || out_value == NULL) {
        return KV_INVALID_ARGUMENT;
    }

    if (key_len == 0) {
        return KV_INVALID_ARGUMENT;
    }

    if (key_len > KV_MAX_KEY_LEN) {
        return KV_TOO_LARGE;
    }

    return KV_NOT_FOUND;
    // LATER (Thu): kv_index_lookup, then malloc + memcpy a copy for the caller
    //              (empty value: KV_OK with NULL and 0, no malloc)
}

kv_status kv_delete(kv_db *db, const void *key, size_t key_len) {
    if (db == NULL || key == NULL) {
        return KV_INVALID_ARGUMENT;
    }
    if (key_len == 0) {
        return KV_INVALID_ARGUMENT;
    }

    if (key_len > KV_MAX_KEY_LEN) {
        return KV_TOO_LARGE;
    }

    return KV_NOT_FOUND;
    // LATER (Thu): kv_index_remove
}

void kv_free(void *value) {
    free(value);
}
