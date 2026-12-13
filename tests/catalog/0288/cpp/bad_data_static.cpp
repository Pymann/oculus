class Widget {
public:
    Widget() = default;
    Widget(const Widget &other) : id_(other.id_) { ++instances_; }
    static int instances() { return instances_; }
private:
    int id_ = 0;
    static int instances_;
};

int Widget::instances_ = 0;
