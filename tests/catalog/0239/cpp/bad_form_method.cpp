#include <cstdlib>
#include <cstring>

class Scratch {
public:
    void clear(std::size_t size)
    {
        char *area = static_cast<char *>(std::malloc(size));
        std::memset(area, 0, size);
        std::free(area);
    }
};

void method_clear(Scratch &scratch)
{
    scratch.clear(64U);
}
