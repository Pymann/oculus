class Window {
public:
    Window() : Window(1, 1) {}
    Window(int width, int height) : width_(width), height_(height) {}
    int area() const { return width_ * height_; }
private:
    int width_;
    int height_;
};
