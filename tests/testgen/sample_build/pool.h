/* A pool with a factory and a release function (C), and a store whose
 * constructor needs a pool (C++), for the testgen fixture and factory checks. */
#ifndef POOL_H
#define POOL_H

#include <stddef.h>

typedef struct pool {
    int *slots;
    size_t capacity;
    size_t used;
} pool;

/* A reader over a text and its length: its factory gets a sample text. */
typedef struct reader {
    const char *text;
    size_t len;
    size_t at;
} reader;

/* A store opened by name with a value size: neither is the sample text. */
typedef struct store_db {
    long val_size;
    int opened;
} store_db;

#ifdef __cplusplus
extern "C" {
#endif

pool *pool_new(size_t capacity);
void pool_free(pool *p);
/* Adds `value`; -1 when the pool is full. */
int pool_add(pool *p, int value);
/* Ends the process with exit code 3 for a negative code. */
int pool_check(int code);
reader *reader_new(const char *text, size_t len);
void reader_free(reader *r);
/* The next character, -1 at the end. */
int reader_next(reader *r);
store_db *store_db_open(const char *name, long val_size);
void store_db_close(store_db *db);
long store_db_value_size(store_db *db);
/* a handle without a type of its own: a getter finds the key its setter
 * stored first (the seed call of the harness) */
void *dict_new(long capacity);
void dict_free(void *handle);
int dict_put(void *handle, const char *key, const void *val, long val_size);
int dict_get(void *handle, const char *key);

#ifdef __cplusplus
}
#endif

#endif
