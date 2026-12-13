struct Slot {
    int value;
};

class Holder {
public:
    int replace(int value)
    {
        delete slot_;
        slot_ = new Slot{value};
        return slot_->value;
    }
    ~Holder() { delete slot_; }

private:
    Slot *slot_ = nullptr;
};
