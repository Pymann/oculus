#include <cstdlib>
#include <string>

bool same_dirs()
{
    const char *value = std::getenv("HOME");
    if (value == nullptr) {
        return false;
    }
    const std::string home(value);
    value = std::getenv("TMPDIR");
    return (value != nullptr) && (home == value);
}
