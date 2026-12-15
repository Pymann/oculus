#include "pool.h"

#include <stdlib.h>
#include <string.h>

pool *pool_new(size_t capacity)
{
    pool *p = (pool *)malloc(sizeof(pool));
    if (p == NULL) {
        return NULL;
    }
    p->slots = (int *)calloc(capacity > 0 ? capacity : 1, sizeof(int));
    p->capacity = capacity;
    p->used = 0;
    return p;
}

void pool_free(pool *p)
{
    if (p != NULL) {
        free(p->slots);
        free(p);
    }
}

int pool_add(pool *p, int value)
{
    if (p == NULL) {
        return -1;
    }
    if (p->used >= p->capacity) {
        return -1;
    }
    p->slots[p->used] = value;
    p->used++;
    return (int)p->used;
}

int pool_check(int code)
{
    if (code < 0) {
        exit(3);
    }
    return code;
}

reader *reader_new(const char *text, size_t len)
{
    reader *r = (reader *)malloc(sizeof(reader));
    if (r == NULL) {
        return NULL;
    }
    r->text = text;
    r->len = len;
    r->at = 0;
    return r;
}

void reader_free(reader *r)
{
    free(r);
}

int reader_next(reader *r)
{
    if (r == NULL || r->text == NULL || r->at >= r->len) {
        return -1;
    }
    return (unsigned char)r->text[r->at++];
}

store_db *store_db_open(const char *name, long val_size)
{
    store_db *db = (store_db *)malloc(sizeof(store_db));
    if (db == NULL) {
        return NULL;
    }
    db->val_size = name != NULL ? val_size : 0;
    db->opened = 1;
    return db;
}

void store_db_close(store_db *db)
{
    free(db);
}

long store_db_value_size(store_db *db)
{
    return db != NULL ? db->val_size : -1;
}

typedef struct {
    char keys[4][16];
    long used;
} dict;

void *dict_new(long capacity)
{
    dict *made = (dict *)calloc(1, sizeof(dict));
    (void)capacity;
    return made;
}

void dict_free(void *handle)
{
    free(handle);
}

int dict_put(void *handle, const char *key, const void *val, long val_size)
{
    dict *own = (dict *)handle;
    if (own == NULL || key == NULL || val == NULL || val_size < 1 || own->used >= 4 || strlen(key) >= 16) {
        return -1;
    }
    strcpy(own->keys[own->used], key);
    own->used += 1;
    return 0;
}

int dict_get(void *handle, const char *key)
{
    const dict *own = (const dict *)handle;
    long idx;
    if (own == NULL || key == NULL) {
        return -1;
    }
    for (idx = 0; idx < own->used; idx++) {
        if (strcmp(own->keys[idx], key) == 0) {
            return 1000 + (int)idx;
        }
    }
    return 0;
}
