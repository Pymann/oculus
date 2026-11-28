#include <algorithm>
#include <functional>
#include <vector>

namespace example {

// A counter whose lambdas either copy what they need or do not outlive the call.
class Counter {
public:
    // The returned lambda holds its own copy of the value.
    std::function<int()> reader() const
    {
        const int copy = value;
        return [copy] { return copy; };
    }
    // This lambda only lives during the count_if call, so [&] is safe.
    int count_above(const std::vector<int> &items) const
    {
        return static_cast<int>(std::count_if(items.begin(), items.end(),
                                              [&](int item) { return item > value; }));
    }
private:
    int value = 0;
};

}  // namespace example
