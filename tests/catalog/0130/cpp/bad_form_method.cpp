class History {
public:
    void push(int value)
    {
        entries_[8] = value;   /* one past the end */
        count_ = 8;
    }

private:
    int entries_[8] = {};
    int count_ = 0;
};

void method_use()
{
    History history;
    history.push(3);
}
