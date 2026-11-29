namespace east {
struct Node {
    int value;
};
}

namespace west {
struct Node {
    int weight;
};
}

struct Outer {
    struct Item {
        int code;
    };
};

struct Other {
    struct Item {
        int code;
    };
};

struct Point;

struct Point {
    Point() : x(0) {}
    int x;
};

template <class T> struct Holder {
    T item;
};

Holder<int> int_holder;
Holder<long> long_holder;

int sum(east::Node a, west::Node b, Outer::Item c, Other::Item d, Point p)
{
    return a.value + b.weight + c.code + d.code + p.x;
}
