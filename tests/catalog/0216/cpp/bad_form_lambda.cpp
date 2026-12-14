#include <cerrno>
#include <cstdio>
#include <cstdlib>

bool lambda_check(const char *text)
{
    auto parse = [](const char *value) {
        errno = 0;
        const double number = std::strtod(value, nullptr);
        std::printf("number %f\n", number);
        return errno == 0;
    };
    return parse(text);
}
