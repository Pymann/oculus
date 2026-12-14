class MethodMeter {
public:
    void add(int value)
    {
        total_ += value;
        ++count_;
    }

    int mean() const
    {
        return total_ / count_;
    }

private:
    int total_ = 0;
    int count_ = 0;
};

int method_fresh_mean()
{
    MethodMeter meter;
    return meter.mean();
}
