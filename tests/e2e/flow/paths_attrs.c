/* What the attributes of a declaration tell the path engine. */
#include <stddef.h>

struct node {
    int value;
};

void use_node(struct node *item) __attribute__((nonnull));
struct node *find_node(int key);
struct node *sure_node(int key) __attribute__((returns_nonnull));
void *pool_get(size_t size) __attribute__((malloc));
void pool_put(void *block);

/* a null pointer goes to a parameter declared nonnull */
void pass_null(int key) {
    struct node *item = NULL;
    if (key > 0) {
        item = find_node(key);
    }
    use_node(item);
}

/* the result of a function declared returns_nonnull needs no test */
int read_sure(int key) {
    struct node *item = sure_node(key);
    return item->value;
}

/* the result of a function declared malloc is null on failure ... */
void write_block(void) {
    char *block = pool_get(16);
    block[0] = 'a';
    pool_put(block);
}

/* ... and is memory the function has to release or hand on */
int lose_block(int count) {
    char *block = pool_get(16);
    if (block == NULL) {
        return -1;
    }
    block[0] = 'a';
    return count;
}

/* tested and released: nothing to report */
int good_block(void) {
    char *block = pool_get(16);
    if (block == NULL) {
        return -1;
    }
    block[0] = 'a';
    pool_put(block);
    return 0;
}
