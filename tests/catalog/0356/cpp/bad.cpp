class Sensor {
public:
    explicit Sensor(int channel) : channel_(channel) {}
    int read() const { return channel_ + offset_; }
private:
    int channel_;
    int offset_;
};
