namespace example {

class Builder {
public:
    Builder() = default;
    Builder(const Builder &other) = default;
    Builder(Builder &&other) = default;
    Builder &operator=(const Builder &other) = default;
    Builder &operator=(Builder &&other) = default;
    ~Builder() = default;
    Builder &width(int value) & { width_ = value; return *this; }
    Builder width(int value) && { width_ = value; return *this; }
private:
    int width_ = 0;
};

}  // namespace example
