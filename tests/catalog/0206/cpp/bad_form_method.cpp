#include <cstdio>
#include <cstring>

class ErrorLog {
public:
    void pair(int first, int second)
    {
        const char *left = std::strerror(first);
        const char *right = std::strerror(second);
        std::printf("%s / %s\n", left, right);
    }
};

void method_log(ErrorLog &log)
{
    log.pair(1, 2);
}
