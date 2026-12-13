class Thermostat {
public:
    bool heating(int now) {
        if (now < target_) {
            return true;
        }
        return false;
    }
    void set(int target) { target_ = target; }
private:
    int target_ = 20;
};
