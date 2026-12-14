class Histogram {
public:
    Histogram(const int *values, int count) : count_(count) {
        for (int index = 0; index < count; ++index) {
            peak_ = values[index] > 0 ? values[index] : 0;
        }
    }
    int peak() const { return peak_; }
private:
    int count_;
    int peak_;
};
