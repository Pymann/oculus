template <typename T>
class Box {
public:
    T get() { return value_; }
    void set(T value) { value_ = value; }
private:
    T value_{};
};

int tmpl_use()
{
    Box<int> box;
    box.set(3);
    return box.get();
}
