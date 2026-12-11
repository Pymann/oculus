// Sample for `oculus testgen` (doc/testgen.md): templates and standard library
// types.
#ifndef STATS_HPP
#define STATS_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace stats {

template <typename T>
T bound(T value, T low, T high)
{
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
}

template <typename T>
class Accumulator {
public:
    explicit Accumulator(T start) : total_(start) {}
    void add(T more)
    {
        if (more > 0) {
            total_ += more;
            count_++;
        }
    }
    T total() const { return total_; }
    int count() const { return count_; }

private:
    T total_;
    int count_ = 0;
};

int bounded_sum(int left, int right);
int sum(const std::vector<int> &items);
void drop_negative(std::vector<int> &items);
std::size_t word_count(const std::string &text);
std::string label(const std::string &unit);
void trim_right(std::string &text);

} // namespace stats

#endif
