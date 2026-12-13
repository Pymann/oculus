class Window {
public:
    Window(int width, int height) : width_(width) {
        if (width <= 0) {
            return;
        }
        height_ = height;
    }
    int area() const { return width_ * height_; }
private:
    int width_;
    int height_;
};
