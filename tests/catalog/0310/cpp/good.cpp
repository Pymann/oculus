#include <new>
#include <stdexcept>

namespace example {

int run()
{
    int result = 0;
    try {
        throw std::out_of_range("index");
    } catch (const std::out_of_range &) {
        result = 2;
    } catch (const std::bad_alloc &) {
        result = 3;
    } catch (const std::exception &) {
        result = 1;
    }
    return result;
}

}  // namespace example
