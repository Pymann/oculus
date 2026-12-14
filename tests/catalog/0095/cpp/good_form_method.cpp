class Tally {
public:
    int doubled()
    {
        ++value_;
        return value_ + value_;
    }

    bool bounded()
    {
        return (++value_ > 0) && (value_ < limit_);
    }

private:
    int value_ = 0;
    int limit_ = 10;
};

int tally_use()
{
    Tally tally;
    return tally.doubled() + (tally.bounded() ? 1 : 0);
}
