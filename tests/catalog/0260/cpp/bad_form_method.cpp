class Tank {
public:
    int free_space() const
    {
        int used = level_ * 2;
        return capacity_ - used;
    }
private:
    int level_ = 0;
    int capacity_ = 100;
};
