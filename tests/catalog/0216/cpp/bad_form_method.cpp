#include <cerrno>
#include <cstdio>
#include <cstdlib>

class Setting {
public:
    bool load(const char *text)
    {
        errno = 0;
        value_ = std::strtod(text, nullptr);
        std::fputs("loaded\n", stderr);
        return errno != ERANGE;
    }

private:
    double value_ = 0.0;
};

bool method_load(Setting &setting)
{
    return setting.load("1.5");
}
