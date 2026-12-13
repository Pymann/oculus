class Counter {
public:
    void add(int amount)
    {
        int step = amount > 0 ? amount : 0;
        count_ += step;
    }

private:
    int count_ = 0;
};
