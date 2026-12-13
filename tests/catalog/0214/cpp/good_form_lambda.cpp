#include <cerrno>
#include <cstdlib>
#include <vector>

double lambda_total(const std::vector<const char *> &items)
{
    double total = 0.0;
    auto add = [&total](const char *item) {
        errno = 0;
        const double value = std::strtod(item, nullptr);
        if (errno != ERANGE) {
            total += value;
        }
    };
    for (const char *item : items) {
        add(item);
    }
    return total;
}
