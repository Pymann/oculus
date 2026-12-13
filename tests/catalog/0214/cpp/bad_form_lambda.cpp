#include <cerrno>
#include <cstdlib>
#include <vector>

double lambda_total(const std::vector<const char *> &items)
{
    double total = 0.0;
    auto add = [&total](const char *item) {
        const double value = std::strtod(item, nullptr);
        if (errno != ERANGE) {
            total += value;
        }
    };
    errno = 0;
    for (const char *item : items) {
        add(item);
    }
    return total;
}
