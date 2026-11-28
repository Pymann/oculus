#define LEVEL 3
#define USE_CACHE 1

#if LEVEL > 2
static int verbose(void)
{
    return 1;
}
#endif
#if USE_CACHE
static int cache(void)
{
    return 1;
}
#endif
