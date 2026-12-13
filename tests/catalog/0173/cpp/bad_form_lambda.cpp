#include <cstdlib>

void lambda_skip_header(std::size_t size)
{
    char *block = static_cast<char *>(std::malloc(size + 4));
    auto drop_body = [block]() { std::free(block + 4); };
    if (block != nullptr) {
        drop_body();
    }
}
