#include <cstdarg>

class ListGuard {
public:
    explicit ListGuard(std::va_list &list) : list_(list) {}
    ~ListGuard() { va_end(list_); }
    ListGuard(const ListGuard &) = delete;
    ListGuard &operator=(const ListGuard &) = delete;

private:
    std::va_list &list_;
};

int raii_sum(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    ListGuard guard(args);
    int sum = 0;
    for (int index = 0; index < count; ++index) {
        sum += va_arg(args, int);
    }
    return sum;
}
