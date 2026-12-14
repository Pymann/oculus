#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int *find(int *items, int count, int key)
{
    for (int index = 0; index < count; ++index) {
        if (items[index] == key) {
            return &items[index];
        }
    }
    return NULL;
}

/* the helper returns null when nothing matches */
void clear_found(int *items, int count, int key)
{
    int *found = find(items, count, key);
    *found = 0;
}

static size_t length_of(const char *text)
{
    return strlen(text);
}

/* the wrapper reads through its argument on every path */
size_t home_length(void)
{
    const char *home = getenv("HOME");
    return length_of(home);
}

static void destroy(int *block)
{
    free(block);
}

/* the helper released the block */
int after_destroy(int *block)
{
    destroy(block);
    return block[0];
}

static void *checked_malloc(size_t size)
{
    void *block = malloc(size);
    if (block == NULL) {
        abort();
    }
    return block;
}

/* the wrapper hands out memory that is never released; it is never null */
size_t leak_from_wrapper(const char *text)
{
    char *copy = checked_malloc(strlen(text) + 1U);
    (void)strcpy(copy, text);
    return strlen(copy);
}

/* nothing to report below */
static void fail(const char *what)
{
    (void)fprintf(stderr, "%s\n", what);
    exit(EXIT_FAILURE);
}

static void require(const void *pointer)
{
    if (pointer == NULL) {
        fail("out of memory");
    }
}

double first_value(size_t count)
{
    double *values = calloc(count, sizeof *values);
    double first;
    require(values);
    first = values[0];
    free(values);
    return first;
}

int stops_on_null(const int *input)
{
    if (input == NULL) {
        fail("no input");
    }
    return input[0];
}

static int *slot;

static void keep(int *block)
{
    slot = block;
}

int kept_elsewhere(void)
{
    int *block = malloc(sizeof *block);
    if (block == NULL) {
        return -1;
    }
    keep(block);
    return 0;
}
