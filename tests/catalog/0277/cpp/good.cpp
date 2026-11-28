namespace example {

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    virtual int value() const = 0;
};
struct Derived : Base { int value() const override { return 1; } };

}  // namespace example
