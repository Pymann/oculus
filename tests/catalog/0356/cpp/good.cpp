#include <string>

class Sensor {
public:
    explicit Sensor(int channel) : channel_(channel) {
        offset_ = (channel > 0) ? 1 : 0;
    }
    int read() const { return channel_ + offset_ + scale_; }
private:
    int channel_;
    int offset_;
    int scale_ = 1;
    std::string name_;
};
