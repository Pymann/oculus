namespace example {

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    virtual void draw() const = 0;
};
struct Derived : Base {
    void draw() const override {}
};
struct Last final : Base { void draw() const final {} };

}  // namespace example
