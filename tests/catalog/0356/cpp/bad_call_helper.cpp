class Motor {
public:
    Motor() { reset_speed(); }
    int power() const { return speed_ * torque_; }
private:
    void reset_speed() { speed_ = 0; }
    int speed_;
    int torque_;
};
