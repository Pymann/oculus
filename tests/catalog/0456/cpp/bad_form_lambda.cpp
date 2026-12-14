#include <string>
#include <unistd.h>

std::string lambda_target(const char *path)
{
    char target[128];
    auto as_text = [&target]() { return std::string(target); };
    if (readlink(path, target, sizeof target - 1U) == -1) {
        return std::string();
    }
    return as_text();
}
