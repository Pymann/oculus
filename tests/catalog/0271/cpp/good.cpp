namespace example {

constexpr int default_factor = 2;

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    virtual int scale(int factor = default_factor) const { return factor; }
};

struct Same : Base {
    int scale(int factor = default_factor) const override { return factor * 10; }
};

struct Without : Base {
    int scale(int factor) const override { return factor * 20; }
};

}  // namespace example
