#include <string>
#include <unistd.h>

std::string good_target(const char *path)
{
    char target[256];
    const ssize_t length = readlink(path, target, sizeof target - 1U);
    if (length == -1) {
        return std::string();
    }
    return std::string(target, static_cast<std::size_t>(length));   /* explicit length */
}
