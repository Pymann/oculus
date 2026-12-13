#include <string>
#include <unistd.h>

std::string plain_target(const char *path)
{
    char target[256];
    if (readlink(path, target, sizeof target - 1U) == -1) {
        return std::string();
    }
    return std::string(target);
}
