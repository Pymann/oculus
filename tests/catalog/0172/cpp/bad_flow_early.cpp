#include <cstdlib>
#include <cstring>

namespace text {

int early_parse(const char *source)
{
    char *copy = static_cast<char *>(std::malloc(std::strlen(source) + 1));
    if (copy == nullptr) {
        return -1;
    }
    std::strcpy(copy, source);
    if (copy[0] == '#') {
        return 0;
    }
    const int value = std::atoi(copy);
    std::free(copy);
    return value;
}

}  // namespace text
