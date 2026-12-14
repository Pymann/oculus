class Valve {
public:
    explicit Valve(int pressure) : pressure_(pressure) {
        if (pressure > 100) {
            limit_ = 100;
        }
    }
    int headroom() const { return limit_ - pressure_; }
private:
    int pressure_;
    int limit_;
};
