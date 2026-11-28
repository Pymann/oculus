struct Widget {
    Widget() { setup(); }
    virtual ~Widget() = default;
    virtual void setup() {}
};
