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
struct Middle : Base { int value() const override = 0; };
struct Leaf : Middle { int value() const override { return 1; } };

}  // namespace example
