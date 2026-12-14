#include <algorithm>

class CheckedMeter {
public:
    int mean() const
    {
        return total_ / std::max(count_, 1);
    }

private:
    int total_ = 0;
    int count_ = 0;
};

int checked_fresh_mean()
{
    CheckedMeter meter;
    return meter.mean();
}
