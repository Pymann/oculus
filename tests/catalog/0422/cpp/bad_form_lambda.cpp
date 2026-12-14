#include <cstdlib>
#include <cstring>

std::size_t lambda_home_length()
{
    const char *home = std::getenv("HOME");
    auto length = [home]() { return std::strlen(home); };
    return length();
}
