namespace example {

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    void put(int value) { (void)value; }
    virtual void show() const {}
};

struct Derived : Base {
    using Base::put;
    void put(long value) { (void)value; }
    void show() const override {}
};

}  // namespace example
