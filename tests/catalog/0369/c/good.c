#include <assert.h>

_Static_assert(sizeof(int) >= 4, "int has at least 32 bits");

_Noreturn void fail(void);

static void unreachable_case(int state)
{
    assert(state > 0);
    if (state <= 0) {
        fail();
    }
}
