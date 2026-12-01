#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct buffer {
    char *data;
};

int fill(struct buffer *target, size_t size)
{
    char *data = malloc(size);
    if (!data) {
        return -1;
    }
    target->data = data;    /* stored in an object of the caller */
    return 0;
}

char *read_all(FILE *input, size_t size)
{
    char *data = malloc(size + 1);
    if (data == NULL) {
        return NULL;
    }
    size_t got = fread(data, 1, size, input);
    if (got == 0) {
        free(data);
        return NULL;
    }
    data[got] = '\0';
    return data;
}

int copy_file(const char *from, const char *to)
{
    FILE *input = fopen(from, "rb");
    FILE *output = NULL;
    int result = -1;
    if (input == NULL) {
        goto done;
    }
    output = fopen(to, "wb");
    if (output == NULL) {
        goto done;
    }
    for (int item = getc(input); item != EOF; item = getc(input)) {
        (void)putc(item, output);
    }
    result = 0;
done:
    if (output != NULL) {
        (void)fclose(output);
    }
    if (input != NULL) {
        (void)fclose(input);
    }
    return result;
}

void fatal_copy(const char *text)
{
    char *copy = malloc(strlen(text) + 1);
    if (copy == NULL) {
        return;
    }
    (void)strcpy(copy, text);
    (void)puts(copy);
    exit(1);
}
