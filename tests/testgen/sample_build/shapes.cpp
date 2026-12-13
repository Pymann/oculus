// testgen sample: a class whose objects only a static factory of a derived class
// makes, and a lambda in a function template (skipped).
#include <algorithm>
#include <vector>

struct Context { int bits = 8; };

class Shape {
public:
    virtual ~Shape() = default;
    int width() const { return width_; }
protected:
    explicit Shape(int width) : width_(width) {}
private:
    int width_;
};

class Box : public Shape {
public:
    static Box *make(Context &ctx) { static Box box(ctx.bits); return &box; }
private:
    explicit Box(int width) : Shape(width) {}
};

int area(const Shape &shape, int height) { return shape.width() * height; }

template <typename T> void sort_numbers(std::vector<T> &items) {
    std::stable_sort(items.begin(), items.end(), [](const T &left, const T &right) { return left < right; });
}

void sort_all(std::vector<int> &items) { sort_numbers(items); }
