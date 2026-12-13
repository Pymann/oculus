class Channel {
public:
    explicit Channel(int kind) : kind_(kind) {
        switch (kind) {
        case 0:
            rate_ = 9600;
            break;
        case 1:
            rate_ = 115200;
            break;
        default:
            break;
        }
    }
    int rate() const { return rate_; }
private:
    int kind_;
    int rate_;
};
