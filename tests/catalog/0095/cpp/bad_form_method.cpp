class Counter {
public:
    int doubled()
    {
        return ++value_ + value_;
    }

private:
    int value_ = 0;
};

int method_use()
{
    Counter counter;
    return counter.doubled();
}
