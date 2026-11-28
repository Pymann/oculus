#define SMALL_LIMIT 10
#define LARGE_LIMIT 100

static int range(void)
{
    const int small = SMALL_LIMIT;
    const int large = LARGE_LIMIT;
    return large - small;
}
