class Counter {
public:
    int value() const { return count_; }
    void increment() { ++count_; }
    virtual int peek() { return count_; }
    virtual ~Counter() = default;
    int *raw() { return &count_; }
private:
    int count_ = 0;
};
