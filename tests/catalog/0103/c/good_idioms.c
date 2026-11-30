#include <assert.h>
#include <stdbool.h>

typedef int BOOL;

#define CHECK(value) do { (void)(value); } while (0)

static BOOL ready(void)
{
    return 1;
}

int step(const int *value)
{
    assert(value);
    CHECK(value);
    while (true) {
        if (ready()) {
            return *value;
        }
    }
}
