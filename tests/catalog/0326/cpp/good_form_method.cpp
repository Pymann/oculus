class Account {
public:
    void deposit(int amount)
    {
        balance_ = balance_ + amount;   // a member, not a local
    }
    int balance() const { return balance_; }
private:
    int balance_ = 0;
};
