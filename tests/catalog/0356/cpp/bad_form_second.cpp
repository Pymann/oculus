class Account {
public:
    Account() : balance_(0), limit_(0) {}
    explicit Account(int balance) : balance_(balance) {}
    int available() const { return balance_ + limit_; }
private:
    int balance_;
    int limit_;
};
