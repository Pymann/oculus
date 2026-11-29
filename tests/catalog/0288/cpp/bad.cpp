static int copies = 0;

struct Item {
    Item() = default;
    Item(const Item &other) : value(other.value) { ++copies; }
    int value = 0;
};
