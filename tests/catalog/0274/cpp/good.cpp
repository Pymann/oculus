#include <array>
#include <cstddef>

namespace example {

// Returns a copy of its data, never a handle to it.
class Account {
public:
    Account() = default;
    Account(const Account &other) = default;
    Account(Account &&other) = default;
    Account &operator=(const Account &other) = default;
    Account &operator=(Account &&other) = default;
    ~Account() = default;
    double balance() const { return balance_; }
    void deposit(double amount) { balance_ += amount; }
private:
    double balance_ = 0.0;
};

// A non-const operator[] may return a reference to an element.
class Row {
public:
    int &operator[](std::size_t index) { return cells_[index]; }
private:
    std::array<int, 4> cells_ = {};
};

}  // namespace example
