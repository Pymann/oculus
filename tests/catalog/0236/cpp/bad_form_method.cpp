class Box {
public:
    Box(int width, int height) : width_(width), height_(height) {}
    void measure() const
    {
        int area = width_ * height_;
        area *= 2;
    }

private:
    int width_;
    int height_;
};
