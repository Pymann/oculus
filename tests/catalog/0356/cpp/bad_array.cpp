class Buffer {
public:
    Buffer() : used_(0) {}
    int first() const { return used_ > 0 ? data_[0] : 0; }
private:
    int used_;
    int data_[16];
};
