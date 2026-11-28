#include <initializer_list>
#include <vector>

namespace example {

// Only the default and the initializer-list constructor build values.
class Values {
public:
    Values() = default;
    Values(std::initializer_list<int> items) : items_(items) {}
    Values(const Values &) = default;
    Values(Values &&) = default;
    Values &operator=(const Values &) = default;
    Values &operator=(Values &&) = default;
    ~Values() = default;
        // Other ways of building a value are named functions.
    static Values repeated(int count, int value)
    {
        Values result;
        result.items_.assign(static_cast<std::size_t>(count), value);
        return result;
    }
private:
    std::vector<int> items_;
};

}  // namespace example
