class Counter {
public:
    int value() { return count_; }
    void increment() { ++count_; }
private:
    int count_ = 0;
};
