static inline void swap(int *left, int *right)
{
    int keep = *left;
    *left = *right;
    *right = keep;
}

#define LIMIT 10

static int limit(void)
{
    return LIMIT;
}
