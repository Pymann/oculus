#include <stdexcept>

namespace example {

int parse(int value)
{
    int result = value;
    try {
        if (value < 0) {
            throw std::invalid_argument("negative");
        }
    } catch (const std::invalid_argument &problem) {
        result = (problem.what() != nullptr) ? -1 : -2;
    }
    return result;
}

}  // namespace example
