/* Fields of a local record are followed like variables of their own, as long
   as the record is only used field by field. */
#include <stdlib.h>
#include <string.h>

struct pair {
    const char *key;
    const char *value;
    long count;
};

size_t field_may_be_null(const char *key)
{
    struct pair entry;
    entry.key = key;
    entry.value = getenv(key);
    return strlen(entry.value);
}

long field_zero_from_list(const long *values, int length)
{
    struct pair sums = { 0, 0, 0 };
    long total = 0;
    int index;
    for (index = 0; index < length; ++index) {
        total += values[index];
        sums.count++;
    }
    return total / sums.count;
}

long field_never_set(const char *key)
{
    struct pair entry;
    entry.key = key;
    return entry.count + (long)strlen(entry.key);
}

/* clean from here on */

void fill_pair(struct pair *out);

long record_passed_on(void)
{
    struct pair entry;
    fill_pair(&entry);
    return 100 / entry.count + (long)strlen(entry.value);
}

size_t field_tested(const char *key)
{
    struct pair entry;
    entry.key = key;
    entry.value = getenv(key);
    if (entry.value == NULL) {
        return 0U;
    }
    return strlen(entry.value);
}

long field_from_list(long total)
{
    struct pair sums = { 0, 0, 4 };
    return total / sums.count;
}
