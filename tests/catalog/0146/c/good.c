#define PICK(a, b) (a)

#ifdef FAST
#define SECOND 2
#else
#define SECOND 3
#endif

static int value(void)
{
    return PICK(1, SECOND);
}
