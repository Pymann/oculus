#include <cstdlib>
#include <cstring>
#include <memory>

namespace {

struct FreeDeleter {
    void operator()(void *pointer) const { std::free(pointer); }
};

}  // namespace

std::size_t raii_length(const char *text)
{
    std::unique_ptr<char, FreeDeleter> copy(static_cast<char *>(std::malloc(std::strlen(text) + 1)));
    if (!copy) {
        return 0;
    }
    std::strcpy(copy.get(), text);
    return std::strlen(copy.get());
}
