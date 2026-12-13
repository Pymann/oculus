#include <string>

class User {
public:
    std::string greeting() { return "Hello, " + name_; }
    void rename(const std::string &name) { name_ = name; }
private:
    std::string name_;
};
