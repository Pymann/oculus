namespace example {

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
};
struct Derived : virtual Base { int value = 0; };

int read(Base *base)
{
    const Derived *const derived = dynamic_cast<Derived *>(base);
    return (derived != nullptr) ? derived->value : 0;
}

}  // namespace example
