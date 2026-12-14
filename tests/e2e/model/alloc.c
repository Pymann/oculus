/* A project allocator the path engine knows from `library_model` of oculus.json. */
#include <stddef.h>

void *app_alloc(size_t size);
void app_free(void *block);
void app_fill(char *block, int count);

/* the result may be null */
void no_test(void) {
    char *block = app_alloc(8);
    block[0] = 'a';
    app_free(block);
}

/* used after the project's free */
char after_free(void) {
    char *block = app_alloc(8);
    if (block == NULL) {
        return 0;
    }
    app_free(block);
    return block[0];
}

/* never released */
int leak(int count) {
    char *block = app_alloc(8);
    if (block == NULL) {
        return -1;
    }
    block[0] = 'a';
    return count;
}

/* a null pointer goes to a function that writes through it */
void fill_null(int count) {
    char *block = NULL;
    if (count > 4) {
        block = app_alloc(8);
        if (block == NULL) {
            return;
        }
    }
    app_fill(block, count);
    app_free(block);
}

/* tested, used, released: nothing to report */
int good(void) {
    char *block = app_alloc(8);
    if (block == NULL) {
        return -1;
    }
    app_fill(block, 8);
    app_free(block);
    return 0;
}

struct shape {
    int kind;
    int base;
};

/* a pointer into the block goes to the caller: nothing to report */
int open_shape(int **out) {
    struct shape *made = app_alloc(sizeof(struct shape));
    if (made == NULL) {
        return -1;
    }
    made->kind = 1;
    *out = &made->base;
    return 0;
}

static void *checked_alloc(int *status, size_t size) {
    void *block = app_alloc(size);
    if (block == NULL) {
        *status = 1;
    }
    return block;
}

/* the status says whether the wrapper gave a block: nothing to report */
int by_status(struct shape **slot) {
    int status = 0;
    struct shape *made = checked_alloc(&status, sizeof(struct shape));
    if (status == 0) {
        made->kind = 2;
        *slot = made;
    }
    return status;
}
