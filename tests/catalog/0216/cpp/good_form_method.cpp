#include <cerrno>
#include <cstdlib>

class Counter {
public:
    bool load(const char *text)
    {
        errno = 0;
        count_ = std::strtoul(text, nullptr, 10);
        return errno != ERANGE;
    }

private:
    unsigned long count_ = 0U;
};

bool method_count(Counter &counter)
{
    return counter.load("12");
}
