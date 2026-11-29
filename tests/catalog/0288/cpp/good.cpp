#include <memory>

struct Item {
    Item() = default;
    Item(const Item &other) : value(other.value), data(std::make_unique<int>(*other.data)) {
        value += 0;
    }
    int value = 0;
    std::unique_ptr<int> data = std::make_unique<int>(0);
};
