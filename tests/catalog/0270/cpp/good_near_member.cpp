#include <string>

class Account {
public:
    const std::string &owner() const { return owner_; }
    void rename(const std::string &owner) { owner_ = owner; }

private:
    std::string owner_;
};
