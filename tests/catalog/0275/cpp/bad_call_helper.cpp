class Rectangle {
public:
    int width() const { return width_; }
    int height() const { return height_; }
    int area() { return width() * height(); }
    void resize(int width, int height) { width_ = width; height_ = height; }
private:
    int width_ = 1;
    int height_ = 1;
};
