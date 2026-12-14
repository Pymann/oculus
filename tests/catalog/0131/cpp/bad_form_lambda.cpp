#include <cstddef>

std::ptrdiff_t lambda_gap()
{
    static char inbox[16];
    static char outbox[16];
    auto gap = []() { return outbox - inbox; };
    return gap();
}
