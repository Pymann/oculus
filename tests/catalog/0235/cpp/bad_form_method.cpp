class Timer {
public:
    int remaining(int now) const
    {
        int elapsed = now - start_;
        return limit_ - now;
    }
private:
    int start_ = 0;
    int limit_ = 100;
};
