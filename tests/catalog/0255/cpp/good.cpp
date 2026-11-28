#include <array>

namespace example {

int sum(const std::array<int, 4> &values);
void log_text(const char *text);

int total()
{
    const std::array<int, 4> values = { 1, 2, 3, 4 };
    log_text("literal");
    return sum(values);
}

}  // namespace example
