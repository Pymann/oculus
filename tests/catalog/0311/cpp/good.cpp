namespace example {

void flush() noexcept;

void flush() noexcept {}

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    virtual void run() {}
};
struct Derived : Base { void run() noexcept override {} };

}  // namespace example
