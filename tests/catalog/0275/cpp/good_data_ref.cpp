#include <utility>

class Pair {
public:
    void swap_halves() { std::swap(first_, second_); }   // passed by non-const reference
    int first() const { return first_; }
private:
    int first_ = 1;
    int second_ = 2;
};
