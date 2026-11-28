namespace example {

class Value {
public:
    Value() = default;
    Value(const Value &other) = default;
    Value(Value &&other) = default;
    template <typename T>
    Value &operator=(const T &other) { size_ = sizeof other; return *this; }
    Value &operator=(const Value &other) = default;
    Value &operator=(Value &&other) = default;
    ~Value() = default;
private:
    unsigned long size_ = 0U;
};

}  // namespace example
