class Cache {
public:
    void refresh() { clear(); }    // calls a non-const member
    void clear() { size_ = 0; }
    int size() const { return size_; }
private:
    int size_ = 0;
};
