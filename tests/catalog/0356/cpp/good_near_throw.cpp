#include <stdexcept>

class Port {
public:
    explicit Port(int number) {
        if (number < 0) {
            throw std::invalid_argument("negative port");   // no object is created
        }
        number_ = number;
    }
    int number() const { return number_; }
private:
    int number_;
};
