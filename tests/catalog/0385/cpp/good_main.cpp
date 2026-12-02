#include <stdexcept>

int checked_twice(int value);
int quiet(int value);

int main()
{
    try {
        return checked_twice(-1) + quiet(-2);
    } catch (const std::logic_error &) {
        return 2;
    }
}
