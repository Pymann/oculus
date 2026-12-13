#include <cerrno>
#include <cstdlib>
#include <vector>

bool lambda_all(const std::vector<const char *> &items, std::vector<double> &values)
{
    auto convert = [&values](const char *item) {
        errno = 0;
        const double value = std::strtod(item, nullptr);
        const int error = errno;
        values.push_back(value);
        return error == 0;
    };
    for (const char *item : items) {
        if (!convert(item)) {
            return false;
        }
    }
    return true;
}
