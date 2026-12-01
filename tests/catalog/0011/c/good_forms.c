#define TRACE(value) (value)

void count(int *items, int limit)
{
    int *cursor = items;
    for (; *cursor != 0; ++cursor) {
    }
    TRACE(limit);   /* a configuration macro: dead only in this build */
    items[0] = limit;
}
