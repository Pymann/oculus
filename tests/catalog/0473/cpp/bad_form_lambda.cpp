#include <cstdlib>
#include <cstring>

char *lambda_duplicate(const char *text)
{
    auto copy_of = [](const char *source) {
        char *copy = static_cast<char *>(std::malloc(std::strlen(source)));
        if (copy != nullptr) {
            std::strcpy(copy, source);
        }
        return copy;
    };
    return copy_of(text);
}
