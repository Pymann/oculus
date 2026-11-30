class Counter {
public:
    Counter() { reset(); }
    void reset() { total_ = 0; last_ = 0; }
    int total() const { return total_ + last_; }
private:
    int total_;
    int last_;
};
