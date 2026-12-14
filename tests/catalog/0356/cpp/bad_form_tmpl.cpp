template <typename T>
class Slot {
public:
    explicit Slot(T value) : value_(value) {}
    bool used() const { return used_; }
private:
    T value_;
    bool used_;
};

bool tmpl_used()
{
    return Slot<int>(3).used();
}
