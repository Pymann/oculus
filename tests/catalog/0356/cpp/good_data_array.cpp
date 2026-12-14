class Ring {
public:
    Ring() : head_(0), data_{} {}
    int front() const { return data_[head_]; }
private:
    int head_;
    int data_[8];
};
