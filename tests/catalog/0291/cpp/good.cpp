namespace example {

class Wrapper {
public:
    template <typename T>
    explicit Wrapper(const T &value) : size_(sizeof value) {}
    Wrapper(const Wrapper &other) = default;
    Wrapper(Wrapper &&other) = default;
    Wrapper &operator=(const Wrapper &other) = default;
    Wrapper &operator=(Wrapper &&other) = default;
    ~Wrapper() = default;
private:
    unsigned long size_;
};

}  // namespace example
