#include <stdexcept>

int checked_twice(int value);

int main()
{
    try {
        return checked_twice(-1);
    } catch (const std::out_of_range &) {
        return 2;
    }
}
