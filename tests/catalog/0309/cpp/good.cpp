#include <stdexcept>

namespace example {

int run()
{
    int result = 0;
    try {
        throw std::out_of_range("index");
    } catch (const std::exception &error) {
        result = (error.what() != nullptr) ? 1 : 2;
    } catch (int code) {
        result = code;
    }
    return result;
}

}  // namespace example
