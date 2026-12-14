class Table {
public:
    int *begin() { return cells_; }
    const int *begin() const { return cells_; }
private:
    int cells_[4] = {};
};
