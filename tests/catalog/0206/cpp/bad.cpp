#include <cstdlib>
#include <cstring>

bool same_dirs()
{
    const char *home = std::getenv("HOME");
    const char *temp = std::getenv("TMPDIR");
    if ((home == nullptr) || (temp == nullptr)) {
        return false;
    }
    return std::strcmp(home, temp) == 0;
}
