class Queue {
public:
    bool overflowed() const
    {
        if (size_ < 0U) {
            return true;
        }
        return false;
    }

private:
    unsigned size_ = 0U;
};

bool method_overflowed()
{
    return Queue().overflowed();
}
