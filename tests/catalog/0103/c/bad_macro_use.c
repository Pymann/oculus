#include <assert.h>

#define CHECK(value) do { (void)(value); } while (0)

void check(const int *value)
{
    assert(value);
    CHECK(value);
}
