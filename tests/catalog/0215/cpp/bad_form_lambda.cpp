#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <vector>

std::vector<double> lambda_all(const std::vector<const char *> &items)
{
    std::vector<double> values(items.size());
    std::transform(items.begin(), items.end(), values.begin(), [](const char *item) {
        errno = 0;
        return std::strtod(item, nullptr);
    });
    return values;
}
