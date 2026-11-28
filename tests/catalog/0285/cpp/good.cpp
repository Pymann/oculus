namespace example {

struct Widget {
    Widget() { Widget::setup(); }
    Widget(const Widget &) = delete;
    Widget(Widget &&) = delete;
    Widget &operator=(const Widget &) = delete;
    Widget &operator=(Widget &&) = delete;
    virtual ~Widget() = default;
    virtual void setup() {}
};

struct Fixed final {
    Fixed() { setup(); }
    void setup() {}
};

}  // namespace example
