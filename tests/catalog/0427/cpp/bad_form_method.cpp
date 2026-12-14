class Counter {
public:
    int hits() const
    {
        const_cast<Counter *>(this)->hits_++;
        return hits_;
    }

private:
    int hits_ = 0;
};

static const Counter method_counter;

int method_read_hits()
{
    return method_counter.hits();
}
