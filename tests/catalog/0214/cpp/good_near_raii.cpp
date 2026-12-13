#include <cerrno>
#include <cstdlib>

class ErrnoCleared {
public:
    ErrnoCleared() { errno = 0; }
};

bool raii_convert(const char *text, double &out)
{
    const ErrnoCleared cleared;
    out = std::strtod(text, nullptr);
    return errno == 0;
}
