#include <cstddef>
#include <new>

// Code lives in a named namespace.
namespace app {
int scale(int value)
{
    return value * 2;
}
}

// C linkage declarations and operator new may stay global.
extern "C" int c_entry(int value);

void *operator new(std::size_t size);

// main is global and catches everything.
int main()
{
    int result = 1;
    try {
        result = app::scale(0);
    } catch (...) {
        result = 1;
    }
    return result;
}
