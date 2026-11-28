#include <assert.h>

static void check(int condition)
{
    assert(condition);
}

typedef void (*check_t)(int condition);

static check_t checker(void)
{
    return &check;
}
