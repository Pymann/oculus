class Limiter {
public:
    bool allow(int now) {
        if (now - last_ >= 10) {
            last_ = now;           // modifies a member on one path
            return true;
        }
        return false;
    }
private:
    int last_ = 0;
};
