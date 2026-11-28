namespace example {

struct Base {
    Base() = default;
    Base(const Base &) = delete;
    Base(Base &&) = delete;
    Base &operator=(const Base &) = delete;
    Base &operator=(Base &&) = delete;
    virtual ~Base() = default;
    virtual int id() const = 0;
};
struct Left : virtual Base { };
struct Right : virtual Base { };
struct Final : Left, Right { int id() const override { return 3; } };

}  // namespace example
