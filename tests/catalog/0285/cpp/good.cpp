struct Widget {
    Widget() { Widget::setup(); }
    virtual ~Widget() = default;
    virtual void setup() {}
};

struct Fixed final {
    Fixed() { setup(); }
    void setup() {}
};
