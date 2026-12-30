#include "kv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

/* Stand-in handle until kv_create works (Sat). Only valid for calls the
 * stubs reject or finish without dereferencing db. */
static max_align_t dummy;
static kv_db *const fake_db = (kv_db *) &dummy;

/* Static so the 1 MiB buffer is not on the stack. */
static unsigned char big[KV_MAX_VALUE_LEN + 1];

#define CHECK(cond)                                         \
    do {                                                    \
        if (!(cond)) {                                      \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n",    \
                    __FILE__, __LINE__, #cond);             \
            failures++;                                     \
        }                                                   \
    } while (0)

static void test_status_str(void) {
    CHECK(strcmp(kv_status_str(KV_OK), "KV_OK") == 0);
    CHECK(strcmp(kv_status_str(KV_CORRUPT), "KV_CORRUPT") == 0);
    CHECK(strcmp(kv_status_str(KV_NEEDS_REOPEN), "KV_NEEDS_REOPEN") == 0);
    CHECK(strcmp(kv_status_str((kv_status) 999), "KV_UNKNOWN_STATUS") == 0);
}

static void test_open_args(void) {
    kv_db *db = fake_db;
    CHECK(kv_open(NULL, &db) == KV_INVALID_ARGUMENT);
    CHECK(db == NULL);

    CHECK(kv_open("/test/path", NULL) == KV_INVALID_ARGUMENT);
}

static void test_create_args(void) {
    kv_db *db = fake_db;
    CHECK(kv_create(NULL, &db) == KV_INVALID_ARGUMENT);
    CHECK(db == NULL);

    CHECK(kv_create("/test/path", NULL) == KV_INVALID_ARGUMENT);
}

static void test_close_args(void) {
    CHECK(kv_close(NULL) == KV_INVALID_ARGUMENT);

    kv_db *db = NULL;
    CHECK(kv_close(&db) == KV_OK);
    CHECK(db == NULL);
}

static void test_put_args(void) {
    CHECK(kv_put(NULL, "k", 1, "v", 1) == KV_INVALID_ARGUMENT);
    CHECK(kv_put(fake_db, NULL, 1, "v", 1) == KV_INVALID_ARGUMENT);
    CHECK(kv_put(fake_db, "k", 0, "v", 1) == KV_INVALID_ARGUMENT);
    CHECK(kv_put(fake_db, "k", 1, NULL, 1) == KV_INVALID_ARGUMENT);

    CHECK(kv_put(fake_db, big, KV_MAX_KEY_LEN + 1, "v", 1) == KV_TOO_LARGE);
    CHECK(kv_put(fake_db, "k", 1, big, KV_MAX_VALUE_LEN + 1) == KV_TOO_LARGE);
}

/* Valid edge inputs must get past validation. These reach the stub's
 * return, so they need a real handle once kv_put uses db (Sat). */
static void test_put_accepts_limits(void) {
    CHECK(kv_put(fake_db, "k", 1, NULL, 0) == KV_OK);
    CHECK(kv_put(fake_db, big, KV_MAX_KEY_LEN, "v", 1) == KV_OK);
    CHECK(kv_put(fake_db, "k", 1, big, KV_MAX_VALUE_LEN) == KV_OK);
    CHECK(kv_put(fake_db, "a\0b", 3, "x\0y", 3) == KV_OK);
}

static void test_get_args(void) {
    void *val = fake_db;
    size_t len = 99;

    CHECK(kv_get(NULL, "k", 1, &val, &len) == KV_INVALID_ARGUMENT);
    CHECK(val == NULL && len == 0);

    val = fake_db; len = 99;
    CHECK(kv_get(fake_db, NULL, 1, &val, &len) == KV_INVALID_ARGUMENT);
    CHECK(val == NULL && len == 0);

    val = fake_db; len = 99;
    CHECK(kv_get(fake_db, "k", 0, &val, &len) == KV_INVALID_ARGUMENT);
    CHECK(val == NULL && len == 0);

    val = fake_db; len = 99;
    CHECK(kv_get(fake_db, big, KV_MAX_KEY_LEN + 1, &val, &len) == KV_TOO_LARGE);
    CHECK(val == NULL && len == 0);
}

/* Whichever output pointer is valid must still be cleared. */
static void test_get_partial_outputs(void) {
    void *val = fake_db;
    size_t len = 99;

    CHECK(kv_get(fake_db, "k", 1, &val, NULL) == KV_INVALID_ARGUMENT);
    CHECK(val == NULL);

    CHECK(kv_get(fake_db, "k", 1, NULL, &len) == KV_INVALID_ARGUMENT);
    CHECK(len == 0);
}

static void test_delete_args(void) {
    CHECK(kv_delete(NULL, "k", 1) == KV_INVALID_ARGUMENT);
    CHECK(kv_delete(fake_db, NULL, 1) == KV_INVALID_ARGUMENT);
    CHECK(kv_delete(fake_db, "k", 0) == KV_INVALID_ARGUMENT);
    CHECK(kv_delete(fake_db, big, KV_MAX_KEY_LEN + 1) == KV_TOO_LARGE);
}

static void test_free_null(void) {
    kv_free(NULL);
}

int main(void) {
    test_status_str();
    test_open_args();
    test_create_args();
    test_close_args();
    test_put_args();
    test_put_accepts_limits();
    test_get_args();
    test_get_partial_outputs();
    test_delete_args();
    test_free_null();

    if (failures > 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("all tests passed\n");
    return EXIT_SUCCESS;
}
