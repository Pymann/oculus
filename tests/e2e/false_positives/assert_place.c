/* OC-0369: an argument that a wrapping macro passes on is reported where that
 * macro was given it (line 9), a constant written in a macro body at its
 * definition (line 7), a plain assert(0) where it stands (line 11). */
#include <assert.h>
#define MY_FALSE 0
#define MY_ASSERT(condition) assert(condition)
#define UNREACHABLE() assert(0)
void check(int value) {
    MY_ASSERT(MY_FALSE);
    MY_ASSERT(value > 0);
    assert(0);
    UNREACHABLE();
}
