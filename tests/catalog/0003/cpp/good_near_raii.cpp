#include <cstddef>
#include <memory>

int raii_fill(std::size_t size)
{
    std::unique_ptr<int[]> many(new int[size]);
    std::unique_ptr<int> one(new int(3));
    for (std::size_t index = 0; index < size; ++index) {
        many[index] = *one;
    }
    return size > 0 ? many[0] : 0;
}
