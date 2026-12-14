class Clock {
public:
    Clock() = default;
    long ticks() const { return ticks_; }
private:
    long ticks_;
};
