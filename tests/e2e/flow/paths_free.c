/* OC-0173 on the path engine: a pointer that is freed while a path reaches the
   call on which it is the address of an object, or after it was moved. */
#include <stdlib.h>
#include <string.h>

void literal_on_branch(const char *name)
{
    char *label;
    if (name != NULL) {
        label = malloc(strlen(name) + 1U);
        if (label == NULL) {
            return;
        }
        (void)strcpy(label, name);
    } else {
        label = "guest";
    }
    free(label);
}

void moved_cursor(size_t count)
{
    char *cursor = malloc(count + 1U);
    if (cursor == NULL) {
        return;
    }
    do {
        *cursor = '\0';
        cursor++;
    } while (count-- > 0U);
    free(cursor);
}

static char *fixed_text(void)
{
    static char text[16];
    return text;
}

void helper_result(void)
{
    char *text = fixed_text();
    free(text);
}

/* clean from here on */

void compared_first(size_t size)
{
    char small[32];
    char *buffer = (size <= sizeof small) ? small : malloc(size);
    if (buffer != NULL) {
        (void)memset(buffer, 0, size);
    }
    if (buffer != small) {
        free(buffer);
    }
}

void step_back(void *block)
{
    long *start = (long *)block;
    start--;
    free(start);
}

void same_flag(size_t size, int on_heap)
{
    char local[64];
    char *target = local;
    if (on_heap) {
        target = malloc(size);
        if (target == NULL) {
            return;
        }
    }
    if (on_heap) {
        free(target);
    }
}
