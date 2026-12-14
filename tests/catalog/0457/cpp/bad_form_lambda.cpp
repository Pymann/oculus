#include <cstdio>
#include <cstdlib>

int lambda_set_count(int count)
{
    auto publish = [count]() {
        char entry[32];
        (void)std::snprintf(entry, sizeof entry, "WORKERS=%d", count);
        return putenv(entry);
    };
    return publish();
}
